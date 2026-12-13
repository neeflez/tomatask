// tomatask — a month calendar, a task list and a pomodoro timer in one window.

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
#include "hooks.h"
#include "pomodoro.h"
#include "taskstore.h"
#include "theme.h"
#include "translator.h"

static const char *Version = "0.2.0";

static QString socketName() {
    QString user = qEnvironmentVariable("USER");
    if (user.isEmpty())
        user = qEnvironmentVariable("USERNAME");
    return QString("tomatask-%1").arg(user);
}

static QString settingsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/tomatask/tomatask.conf";
}

// The language comes from, in order: Tomatask's own setting, the one picked in
// Omarchy, and the system's.
static void setUpLanguage(Translator &translator) {
    QSettings settings(settingsPath(), QSettings::IniFormat);
    translator.setOverride(settings.value("ui/language").toString());
}

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    const QString command = arguments.value(1);

    if (command == "--version" || command == "version") {
        printf("tomatask %s\n", Version);
        return 0;
    }

    // Commands without a window must never wait for a display.
    if (!command.isEmpty() && command != "open" && command != "smoke") {
#ifdef Q_OS_WIN
        // A Windows GUI program has no console; borrow the terminal it was
        // started from, so tomatask list prints where it was typed.
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
        }
#endif
        QCoreApplication app(argc, argv);
        app.setApplicationName("tomatask");
        Translator translator({}, ":/i18n", nullptr, Translator::systemLanguage());
        setUpLanguage(translator);
        app.installTranslator(&translator);
        return runCli(arguments);
    }

    // `tomatask smoke` loads the whole window offscreen and exits: the release
    // builds run it to prove that every QML module made it into the package,
    // and an agent changing the UI uses it to see the result:
    //   tomatask smoke --screenshot out.png [--tasks tasks.json] [--lang en]
    const bool smoke = command == "smoke";
    auto option = [&arguments](const QString &name) {
        const int i = arguments.indexOf(name);
        return i > 0 && i + 1 < arguments.size() ? arguments.at(i + 1) : QString();
    };
    const QString screenshot = smoke ? option("--screenshot") : QString();
    if (smoke)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("tomatask");
    app.setApplicationVersion(Version);

    // Matches the window to tomatask.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("tomatask");
    app.setWindowIcon(QIcon::fromTheme("tomatask", QIcon(":/icons/tomatask.svg")));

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
    if (smoke && !option("--lang").isEmpty())
        translator.setOverride(option("--lang"));
    app.installTranslator(&translator);
    if (!smoke) QObject::connect(&translator, &Translator::changed, [&translator] {
        QSettings settings(settingsPath(), QSettings::IniFormat);
        settings.setValue("ui/language", translator.override());
    });

    const QString scratch = smoke ? QDir::tempPath() + "/tomatask-smoke-" + QString::number(app.applicationPid()) : QString();
    if (smoke) {
        QDir().mkpath(scratch);
        if (!option("--tasks").isEmpty())
            QFile::copy(option("--tasks"), scratch + "/tasks.json");
    }
    Theme theme;
    theme.useSettings(smoke ? scratch + "/tomatask.conf" : settingsPath());
    TaskStore store(smoke ? scratch + "/tasks.json" : QString());
    Pomodoro pomodoro(smoke ? scratch + "/tomatask.conf" : QString(), smoke ? QString() : Pomodoro::defaultStatePath(), !smoke);

    // User hooks; never in a smoke run, which must not touch anything real.
    if (!smoke) {
        QObject::connect(&store, &TaskStore::taskAdded, [](const QVariantMap &task) { Hooks::run("task-added", task); });
        QObject::connect(&store, &TaskStore::taskDone, [](const QVariantMap &task) { Hooks::run("task-done", task); });
        QObject::connect(&pomodoro, &Pomodoro::focusCompleted, [&store](const QString &id) { Hooks::run("focus-done", store.task(id)); });
        QObject::connect(&pomodoro, &Pomodoro::breakCompleted, [] { Hooks::run("break-done"); });
    }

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
            if (!screenshot.isEmpty()) {
                auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
                if (!window->grabWindow().save(screenshot)) {
                    fprintf(stderr, "Cannot write %s\n", qPrintable(screenshot));
                    app.exit(1);
                    return;
                }
            }
            QDir(scratch).removeRecursively();
            printf("tomatask %s: window loaded\n", Version);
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
            QProcess::startDetached("hyprctl", {"dispatch", "focuswindow", "class:^(tomatask)$"});
    });

    // The bar file must not claim a timer once the window is gone.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [] { QFile::remove(Pomodoro::defaultStatePath()); });

    return app.exec();
}
