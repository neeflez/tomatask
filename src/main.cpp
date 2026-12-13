// planer — a month calendar, a task list and a pomodoro timer in one window.

#include <QGuiApplication>
#include <QFile>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QUrl>

#include "cli.h"
#include "pomodoro.h"
#include "taskstore.h"
#include "theme.h"
#include "translator.h"

// Omarchy has no language picked on this machine, and the system locale is
// English, so the app speaks its owner's language until one is picked.
static const char *FallbackLanguage = "pl";

static QString socketName() { return QString("planer-%1").arg(qEnvironmentVariable("USER")); }

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);

    // Commands without a window must never wait for a display.
    if (arguments.size() > 1 && arguments.at(1) != "open") {
        QCoreApplication app(argc, argv);
        app.setApplicationName("planer");
        Translator translator({}, ":/i18n", nullptr, FallbackLanguage);
        app.installTranslator(&translator);
        return runCli(arguments);
    }

    QGuiApplication app(argc, argv);
    app.setApplicationName("planer");
    app.setApplicationVersion("0.1.0");

    // Matches the window to planer.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("planer");
    app.setWindowIcon(QIcon::fromTheme("planer"));

    // One window only: two would run two timers. A second launch, from the
    // launcher or the bar, brings the open window forward instead.
    {
        QLocalSocket probe;
        probe.connectToServer(socketName());
        if (probe.waitForConnected(300)) {
            probe.write("show\n");
            probe.waitForBytesWritten(300);
            return 0;
        }
    }
    QLocalServer::removeServer(socketName());
    QLocalServer server;
    server.listen(socketName());

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator({}, ":/i18n", nullptr, FallbackLanguage);
    app.installTranslator(&translator);

    Theme theme;
    TaskStore store;
    Pomodoro pomodoro({}, Pomodoro::defaultStatePath());

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &store);
    engine.rootContext()->setContextProperty("timer", &pomodoro);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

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
