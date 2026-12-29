#include "preferences.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>

Preferences::Preferences(QString file) : path(file) {
    if (path.isEmpty() || !QFileInfo::exists(path)) return;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        auto doc = QJsonDocument::fromJson(f.read(65536));
        if (doc.isObject()) { data = doc.object(); return; }
    }
    bad = unreadable = true;
}

bool Preferences::commit(QJsonObject next) {
    const auto bytes = QJsonDocument(next).toJson();
    bad = unreadable || bytes.size() > 65536;
    if (!bad && !path.isEmpty()) {
        QSaveFile f(path);
        f.setDirectWriteFallback(false);
        bad = !QDir().mkpath(QFileInfo(path).absolutePath()) || !f.open(QIODevice::WriteOnly) ||
              f.write(bytes) != bytes.size() || !f.commit();
    }
    if (!bad) data = next;
    emit changed();
    return !bad;
}

bool Preferences::validOutput(const QString &s) {
    static const QRegularExpression allowed("^[a-zA-Z0-9][a-zA-Z0-9._-]{0,63}$");
    return s.isEmpty() || allowed.match(s).hasMatch();
}

bool Preferences::valid(const QVariantList &v) {
    return v.size() == 3 && v[0].toInt() >= 1 && v[0].toInt() <= 100 &&
           v[1].toInt() >= 0 && v[1].toInt() <= 65 && v[2].toInt() >= 2500 && v[2].toInt() <= 6500;
}

QStringList Preferences::names() const {
    return data["profiles"].toObject().keys();
}

QVariantList Preferences::values(int index) const {
    const QList<QVariantList> base{{55,0,6500},{45,28,4700},{40,48,4000},{65,0,6500}};
    if (index < 0) return {};
    if (index < 4) return base.at(index);
    return data["profiles"].toObject().value(names().value(index-4)).toVariant().toList();
}

bool Preferences::store(QString name, int brightness, int dim, int kelvin) {
    name = name.trimmed();
    auto profiles = data["profiles"].toObject();
    if (name.isEmpty() || name.size() > 32 || name.contains('<') || name.contains('>') ||
        !valid({brightness,dim,kelvin}) || (!profiles.contains(name) && profiles.size() >= 32)) return false;
    profiles[name] = QJsonArray{brightness,dim,kelvin};
    auto next = data;
    next["profiles"] = profiles;
    return commit(next);
}

bool Preferences::remove(int index) {
    const QString name = names().value(index-4);
    if (name.isEmpty()) return false;
    auto next = data;
    auto profiles = data["profiles"].toObject();
    profiles.remove(name);
    next["profiles"] = profiles;
    for (auto key : {"dayName","nightName"}) {
        if (data[key].toString() == name) next.remove(key);
    }
    return commit(next);
}

bool Preferences::remember(QString output, QVariantList v) {
    if (!valid(v) || !validOutput(output)) return false;
    auto next = data;
    next["last"] = QJsonArray::fromVariantList(v);
    next["lastOutput"] = output;
    if (!next.contains("restore")) next["restore"] = true;
    return commit(next);
}

bool Preferences::configure(bool restore, bool automatic, QString morning, QString evening,
                            int day, int night, QString output) {
    if (!QTime::fromString(morning,"HH:mm").isValid() || !QTime::fromString(evening,"HH:mm").isValid() ||
        morning == evening || !valid(values(day)) || !valid(values(night)) || !validOutput(output)) return false;
    auto next = data;
    next["restore"] = restore;
    next["automatic"] = automatic;
    next["morning"] = morning;
    next["evening"] = evening;
    next["day"] = day < 4 ? day : 0;
    next["night"] = night < 4 ? night : 2;
    next["dayName"] = names().value(day-4);
    next["nightName"] = names().value(night-4);
    next["output"] = output;
    if (!commit(next)) return false;
    emit reschedule();
    return true;
}

QVariantList Preferences::scheduled(QTime time) const {
    const auto a = QTime::fromString(data["morning"].toString(),"HH:mm");
    const auto b = QTime::fromString(data["evening"].toString(),"HH:mm");
    if (!a.isValid() || !b.isValid() || a == b) return {};
    bool day = a < b ? time >= a && time < b : time >= a || time < b;
    auto key = day ? "day" : "night";
    const auto name = data[day ? "dayName" : "nightName"].toString();
    return values(name.isEmpty() ? data[key].toInt() : names().indexOf(name) < 0 ? -1 : 4+names().indexOf(name));
}
