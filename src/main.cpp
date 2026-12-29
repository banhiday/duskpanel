// Dusk Panel controls the laptop backlight and Hyprsunset.
#include <QLockFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QFileInfo>
#include <QStandardPaths>

#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    if (qEnvironmentVariable("QT_QPA_PLATFORM") == "offscreen")
        qputenv("QT_QUICK_BACKEND", "software");
    QGuiApplication app(argc, argv);
    app.setApplicationName("duskpanel");
    app.setApplicationVersion("0.2.0");
    const bool demo = qEnvironmentVariableIsSet("OMARCHY_LOOK_SCREENSHOT") || QGuiApplication::platformName() == "offscreen";
    const auto config = demo ? QString() : QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/profiles.json";
    const bool login = app.arguments().contains("--login") && !demo;
    const int arg = app.arguments().indexOf("--profile");
    const int preset = arg > 0 ? app.arguments().value(arg + 1).toInt() : 0;
    if (login) {
        Preferences settings(config);
        if (!settings.enabled() && !(settings.restore() && Preferences::valid(settings.last()))) return 0;
    }
    const auto socket = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/duskpanel.sock";
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/duskpanel.lock");
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!demo) {
        if (!lock.tryLock()) {
            if (login) return 0;
            QLocalSocket client;
            client.connectToServer(socket);
            if (!client.waitForConnected(800)) return 1;
            client.write(QByteArray::number(preset));
            client.waitForBytesWritten(800);
            return 0;
        }
        QLocalServer::removeServer(socket);
        if (!server.listen(socket)) return 1;
    }

    // Matches the window to duskpanel.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon. The compiled-in copy covers
    // a run from build/, and needs qt6-svg's icon engine.
    app.setDesktopFileName("duskpanel");
    app.setWindowIcon(QIcon::fromTheme("duskpanel", QIcon(":/duskpanel.svg")));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    const auto language = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/language";
    Translator translator(app.arguments().contains("--hu") ? ":/hu" :
                          !demo && QFileInfo::exists(language) ? language : QString());
    app.installTranslator(&translator);

    Theme theme;
    Backend backend(demo,1000,config,login);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.setInitialProperties({{"visible", !login}});
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *mainWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    auto activate = [&](int number) {
        mainWindow->show();
        mainWindow->requestActivate();
        QProcess::startDetached("omarchy-launch-or-focus", {"^duskpanel$", "--", "true"});
        if (number >= 1 && number <= 4) backend.quick(number-1);
        else backend.refresh();
    };
    QObject::connect(&server,&QLocalServer::newConnection,&app,[&] {
        while (auto *peer = server.nextPendingConnection()) {
            QObject::connect(peer,&QLocalSocket::disconnected,peer,&QObject::deleteLater);
            QObject::connect(peer,&QLocalSocket::readyRead,peer,[&,peer] {
                activate(peer->read(8).toInt());
                peer->disconnectFromServer();
            });
        }
    });
    QObject::connect(&backend,&Backend::sync,&app,[&] {
        if (!mainWindow->isVisible() && !backend.prefs()->enabled() && !backend.busy())
            QTimer::singleShot(100,&app,[&] {
                if (!mainWindow->isVisible() && !backend.busy() && !backend.prefs()->enabled()) app.quit();
            });
    },Qt::QueuedConnection);
    if (preset >= 1 && preset <= 4) QTimer::singleShot(0,&app,[&] { backend.quick(preset-1); });

    // `omarchy agent look app` runs the app offscreen with these set, to see
    // the window without a display: size it to OMARCHY_LOOK_SIZE when given,
    // press the keys in OMARCHY_LOOK_KEYS through the window's Shortcuts,
    // save it once it has settled, and quit.
    if (const QString shot = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !shot.isEmpty()) {
        const QStringList size = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split('x');
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()); window && size.size() == 2)
            window->resize(size[0].toInt(), size[1].toInt());
        const QStringList keys = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < keys.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&engine, key = QKeySequence(keys[i])] {
                for (QObject *shortcut : engine.rootObjects().constFirst()->findChildren<QObject *>()) {
                    if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                        && shortcut->property("enabled").toBool()
                        && QKeySequence(shortcut->property("sequence").toString()) == key) {
                        QMetaObject::invokeMethod(shortcut, "activated");
                        break;
                    }
                }
            });
        }
        const int delay = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS") ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS") : 1500;
        QTimer::singleShot(800 + keys.size() * 300 + delay, &app, [&engine, shot] {
            if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
