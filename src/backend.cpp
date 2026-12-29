#include "backend.h"
#include <QProcess>
#include <QThread>
#include <QDBusConnection>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtConcurrentRun>

namespace {
QString command(const QString &tool, const QStringList &args) {
    QProcess p;
    p.start(tool, args);
    if (!p.waitForStarted(800) || !p.waitForFinished(tool.endsWith("-ddc") ? 10000 : 1600)) {
        p.kill();
        p.waitForFinished(200);
        return {};
    }
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode()) return {};
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}

QString color(QStringList args) {
    args.prepend("hyprsunset");
    return command("hyprctl", args);
}

QStringList connected() {
    QStringList outputs;
    const auto list = QJsonDocument::fromJson(command("hyprctl", {"-j","monitors"}).toUtf8()).array();
    for (const auto &entry : list) {
        const auto name = entry.toObject()["name"].toString();
        if (name.isEmpty() || !Preferences::validOutput(name)) continue;
        if (name.startsWith("eDP-") || name.startsWith("DSI-") || name.startsWith("LVDS-"))
            outputs.prepend("");
        else outputs << name;
    }
    outputs.removeDuplicates();
    if (outputs.isEmpty()) outputs << "";
    return outputs;
}

int ddc(QString name, QString value = {}) {
    QStringList args{name};
    if (!value.isEmpty()) args << value + "%";
    bool ok = false;
    int percent = command("omarchy-brightness-display-ddc",args).toInt(&ok);
    return ok && percent >= 0 && percent <= 100 ? percent : -1;
}

int readDisplay(PanelState &d, const QString &output = {}) {
    d.output = output;
    if (!output.isEmpty()) {
        d.raw = ddc(output);
        if (d.raw < 1) return 6;
        d.maximum = 100;
        d.device = output;
    } else {
        const auto parts = command("brightnessctl", {"-c","backlight","-m"}).split(',');
        if (parts.size() != 5 || parts[0].isEmpty()) return 1;
        d.device = parts[0];
        d.raw = parts[2].toInt();
        d.maximum = parts[4].toInt();
        if (d.raw <= 0 || d.raw > d.maximum) return 1;
    }
    const auto k = color({"temperature"});
    if (k.isEmpty()) {
        // A stopped daemon is normal on a fresh Omarchy session.
        if (command("pgrep", {"-x","hyprsunset"}).isEmpty()) return 0;
        return 2;
    }
    d.kelvin = k.toInt();
    d.gamma = qRound(color({"gamma"}).toDouble());
    if (d.kelvin < 1000 || d.kelvin > 20000 || d.gamma < 1 || d.gamma > 200) return 2;
    // Omarchy uses identity at 6500 K. A new identity session reports 6000.
    if (d.kelvin == 6000 && color({"profile"}).contains("Identity: true")) d.kelvin = 6500;
    return 0;
}

bool ensureColor() {
    if (color({"gamma"}).toDouble() > 0) return true;
    command("systemd-run", {"--user","--collect","--unit=duskpanel-hyprsunset",
                            "--property=PartOf=graphical-session.target","hyprsunset","--identity"});
    for (int i = 0; i < 10; ++i) {
        QThread::msleep(100);
        if (color({"gamma"}).toDouble() > 0) return true;
    }
    return false;
}

bool apply(const PanelState &d, const PanelState &from, bool restoring = false) {
    auto panel = [&] {
        if (d.raw == from.raw) return true;
        if (!d.output.isEmpty()) {
            if (!connected().contains(d.output) || ddc(d.output,QString::number(d.raw)) != d.raw) return false;
            QThread::msleep(150);
            const auto actual = ddc(d.output);
            return actual > 0 && qAbs(actual - d.raw) <= 1;
        }
        const auto parts = command("brightnessctl", {"-d",d.device,"-m","set",QString::number(d.raw)}).split(',');
        return parts.size() == 5 && parts[2].toInt() == d.raw;
    };
    auto tint = [&] {
        if (d.gamma == from.gamma && d.kelvin == from.kelvin) return true;
        if (!ensureColor()) return false;
        if (d.kelvin != from.kelvin) {
            if (color({"temperature",QString::number(d.kelvin)}) != "ok") return false;
            if (d.kelvin == 6500 && color({"identity"}) != "ok") return false;
        }
        if (color({"gamma",QString::number(d.gamma)}) != "ok") return false;
        return qRound(color({"gamma"}).toDouble()) == d.gamma &&
               (d.kelvin == from.kelvin || color({"temperature"}).toInt() == d.kelvin);
    };
    // Reduce light first so switching from software dimming never flashes full brightness.
    bool first = d.raw < from.raw ? panel() : tint();
    bool second = (first || restoring) && (d.raw < from.raw ? tint() : panel());
    bool ok = first && second;
    if (ok && d.kelvin != from.kelvin)
        QProcess::startDetached("omarchy-shell", {"-q","nightlight","refresh"});
    return ok;
}
}

Backend::Backend(bool demo, int interval, QString config, bool startup) : settings(config), simulated(demo) {
    clockTimer.setSingleShot(true);
    connect(&clockTimer,&QTimer::timeout,this,&Backend::automatic);
    connect(&settings,&Preferences::reschedule,this,&Backend::arm);
    if (!demo && !config.isEmpty()) {
        QDBusConnection::systemBus().connect("org.freedesktop.login1","/org/freedesktop/login1",
            "org.freedesktop.login1.Manager","PrepareForSleep",this,SLOT(resume(bool)));
        arm();
    }
    tick.setInterval(interval);
    connect(&tick, &QTimer::timeout, this, [this] {
        if (remaining <= 1) revert();
        else { --remaining; emit changed(); }
    });
    connect(&task, &QFutureWatcher<Result>::finished, this, &Backend::finish);
    if (demo) { current = {40,100,6500,100,"demo"}; monitors << "" << "DP-1"; }
    else if (startup) login();
    else refresh();
}

Backend::~Backend() {
    if (working) {
        task.waitForFinished();
        const auto result = task.result();
        if (result.preview && !applying && !simulated) apply(result.previous,result.value,true);
    }
    if (remaining && !simulated) apply(saved, current,true);
}

void Backend::run(std::function<Result()> action) {
    working = true;
    emit changed();
    task.setFuture(QtConcurrent::run(std::move(action)));
}

void Backend::finish() {
    const auto result = task.result();
    working = false;
    failure = result.error;
    current = result.value;
    if (!result.outputs.isEmpty()) {
        monitors = result.outputs;
        selected = current.output;
    }
    if (result.preview && !applying) {
        saved = result.previous;
        remaining = 15;
        tick.start();
    }
    const bool wasAutomatic = applying || !pending.isEmpty();
    applying = false;
    emit changed();
    emit sync();
    if (failure && wasAutomatic && !simulated)
        QProcess::startDetached("notify-send", {"Dusk Panel",tr("Could not apply the saved display settings.")});
    if (!pending.isEmpty()) {
        const auto v = pending;
        pending.clear();
        if (!failure && Preferences::valid(v)) {
            applying = true;
            preview(v[0].toInt(),v[1].toInt(),v[2].toInt());
            return;
        }
    }
    if (requested >= 0) {
        int i = requested;
        requested = -1;
        if (!failure && !remaining) emit quickReady(i);
    }
    if (delayed && !remaining && !working) automatic();
}

void Backend::refresh() {
    if (working || remaining || simulated) return;
    run([target=selected, strict=!pending.isEmpty()] {
        Result r;
        r.outputs = connected();
        if (strict && !r.outputs.contains(target)) {
            r.error = 6;
            return r;
        }
        r.error = readDisplay(r.value,r.outputs.contains(target) ? target : r.outputs.first());
        return r;
    });
}

void Backend::preview(int panel, int dim, int kelvin) {
    if (working || remaining || !current.maximum || panel < 1 || panel > 100 ||
        dim < 0 || dim > 65 || kelvin < 2500 || kelvin > 6500) return;
    run([before=current, demo=simulated, panel, dim, kelvin] {
        PanelState old = before;
        if (!demo) {
            old = {};
            if (int e = readDisplay(old,before.output)) return Result{old,{},e};
            if (old.raw != before.raw || old.gamma != before.gamma || old.kelvin != before.kelvin ||
                old.device != before.device || old.maximum != before.maximum) return Result{old,{},3};
        }
        PanelState next = old;
        if (panel != old.percent()) next.raw = qMax(1, qRound(old.maximum * (panel / 100.0)));
        next.gamma = 100 - dim;
        next.kelvin = kelvin;
        if (!demo && !apply(next,old)) {
            const bool restored = apply(old,next,true);
            return Result{old,{},restored ? 4 : 5};
        }
        return Result{next,old,0,true};
    });
}

void Backend::keep() {
    if (!remaining) return;
    tick.stop();
    remaining = 0;
    settings.remember(selected,{current.percent(),100-current.gamma,current.kelvin});
    delayed = false;
    emit changed();
}

void Backend::revert() {
    if (!remaining) return;
    tick.stop();
    remaining = 0;
    run([old=saved, next=current, demo=simulated] {
        return Result{old,{},demo || apply(old,next,true) ? 0 : 5};
    });
}

void Backend::selectOutput(QString name) {
    if (working || remaining || !monitors.contains(name)) return;
    selected = name;
    if (simulated) { current.output = selected; emit changed(); emit sync(); }
    else refresh();
}

void Backend::quick(int index) {
    if (index < 0 || index > 3 || remaining || applying || !pending.isEmpty()) return;
    if (simulated) { emit quickReady(index); return; }
    requested = index;
    if (!working) refresh();
}

void Backend::login() {
    if (settings.enabled()) automatic();
    else if (settings.restore()) loadTarget(settings.last());
}

void Backend::loadTarget(QVariantList v) {
    if (!Preferences::valid(v) || !Preferences::validOutput(settings.target())) return;
    selected = settings.target();
    pending = v;
    refresh();
}

void Backend::arm() {
    clockTimer.stop();
    if (!settings.enabled()) return;
    const auto now = QDateTime::currentDateTime();
    auto next = now.addDays(2);
    for (auto k : {"morning","evening"}) {
        const auto time = QTime::fromString(settings.options().value(k).toString(),"HH:mm");
        if (!time.isValid()) return;
        QDateTime when(now.date(),time);
        if (when <= now) when = when.addDays(1);
        next = qMin(next,when);
    }
    clockTimer.setTimerType(Qt::PreciseTimer);
    clockTimer.start(int(qMax<qint64>(50,now.msecsTo(next))));
}

void Backend::automatic() {
    arm();
    delayed = working || remaining;
    if (!delayed && settings.enabled()) loadTarget(settings.scheduled(QTime::currentTime()));
}

void Backend::resume(bool asleep) {
    if (asleep) clockTimer.stop();
    else if (settings.enabled()) QTimer::singleShot(2000,this,&Backend::automatic);
}
