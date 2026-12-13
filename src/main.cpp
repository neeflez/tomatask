// planer — a month calendar, a task list and a pomodoro timer in one window.

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_WIN
#include <cstdio>
#define NOMINMAX
#include <windows.h>
#endif

#include "cli.h"
#include "pomodoro.h"
#include "taskstore.h"
#include "theme.h"
#include "translator.h"

static const char *Version = "0.1.0";

static QString socketName() {
    QString user = qEnvironmentVariable("USER");
    if (user.isEmpty())
        user = qEnvironmentVariable("USERNAME");
    return QString("planer-%1").arg(user);
}

static QString settingsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/planer/planer.conf";
}

// The language comes from, in order: Planer's own setting, the one picked in
// Omarchy, and the system's.
static void setUpLanguage(Translator &translator) {
    QSettings settings(settingsPath(), QSettings::IniFormat);
    translator.setOverride(settings.value("general/language").toString());
}

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    const QString command = arguments.value(1);

    if (command == "--version" || command == "version") {
        printf("planer %s\n", Version);
        return 0;
    }

    // Commands without a window must never wait for a display.
    if (!command.isEmpty() && command != "open" && command != "smoke") {
#ifdef Q_OS_WIN
        // A Windows GUI program has no console; borrow the terminal it was
        // started from, so planer list prints where it was typed.
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
        }
#endif
        QCoreApplication app(argc, argv);
        app.setApplicationName("planer");
        Translator translator({}, ":/i18n", nullptr, Translator::systemLanguage());
        setUpLanguage(translator);
        app.installTranslator(&translator);
        return runCli(arguments);
    }

    // `planer smoke` loads the whole window offscreen and exits: the release
    // builds run it to prove that every QML module made it into the package.
    const bool smoke = command == "smoke";
    if (smoke)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("planer");
    app.setApplicationVersion(Version);

    // Matches the window to planer.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("planer");
    app.setWindowIcon(QIcon::fromTheme("planer", QIcon(":/icons/planer.svg")));

    // One window only: two would run two timers. A second launch, from the
    // launcher or the bar, brings the open window forward instead.
    QLocalServer server;
    if (!smoke) {
        QLocalSocket probe;
        probe.connectToServer(socketName());
        if (probe.waitForConnected(300)) {
            probe.write("show\n");
            probe.waitForBytesWritten(300);
            return 0;
        }
        QLocalServer::removeServer(socketName());
        server.listen(socketName());
    }

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the language changes.
    Translator translator({}, ":/i18n", nullptr, Translator::systemLanguage());
    setUpLanguage(translator);
    app.installTranslator(&translator);
    QObject::connect(&translator, &Translator::changed, [&translator] {
        QSettings settings(settingsPath(), QSettings::IniFormat);
        settings.setValue("general/language", translator.override());
    });

    const QString scratch = smoke ? QDir::tempPath() + "/planer-smoke-" + QString::number(app.applicationPid()) : QString();
    Theme theme;
    TaskStore store(smoke ? scratch + "/tasks.json" : QString());
    Pomodoro pomodoro(smoke ? scratch + "/planer.conf" : QString(), smoke ? QString() : Pomodoro::defaultStatePath(), !smoke);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &store);
    engine.rootContext()->setContextProperty("timer", &pomodoro);
    engine.rootContext()->setContextProperty("appVersion", QString(Version));
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    if (smoke) {
        QTimer::singleShot(1500, &app, [&] {
            QDir(scratch).removeRecursively();
            printf("planer %s: window loaded\n", Version);
            app.exit(0);
        });
        return app.exec();
    }

    QObject::connect(&server, &QLocalServer::newConnection, &app, [&] {
        while (QLocalSocket *client = server.nextPendingConnection())
            client->deleteLater();
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first())) {
            window->show();
            window->raise();
            window->requestActivate();
        }
        // Wayland lets no app take focus on its own; Hyprland can give it.
        if (!qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE"))
            QProcess::startDetached("hyprctl", {"dispatch", "focuswindow", "class:^(planer)$"});
    });

    // The bar file must not claim a timer once the window is gone.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [] { QFile::remove(Pomodoro::defaultStatePath()); });

    return app.exec();
}
