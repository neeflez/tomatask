#include "cli.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

#include "hooks.h"
#include "pomodoro.h"
#include "taskstore.h"

namespace {
QString tr(const char *text, const char *disambiguation = nullptr, int n = -1) {
    return QCoreApplication::translate("cli", text, disambiguation, n);
}

void out(const QString &text) { QTextStream(stdout) << text << Qt::endl; }
void err(const QString &text) { QTextStream(stderr) << text << Qt::endl; }

// Nerd Font glyphs from the Basic Multilingual Plane only: the bar cannot
// draw the higher-plane ones.
const QString IconTasks = QString(QChar(0xf046));  // nf-fa-check_square_o
const QString IconFocus = QString(QChar(0xf140));  // nf-fa-bullseye
const QString IconBreak = QString(QChar(0xf0f4));  // nf-fa-coffee
const QString IconPause = QString(QChar(0xf04c));  // nf-fa-pause

QString clock(int seconds) {
    return QString("%1:%2").arg(seconds / 60, 2, 10, QChar('0')).arg(seconds % 60, 2, 10, QChar('0'));
}

QString valueOf(QStringList &args, const QString &flag) {
    const int i = args.indexOf(flag);
    if (i < 0 || i + 1 >= args.size())
        return {};
    const QString value = args.at(i + 1);
    args.remove(i, 2);
    return value;
}

int usage() {
    out(tr("Usage:\n"
           "  tomatask                      open the window\n"
           "  tomatask add <text> [--date <day>]\n"
           "  tomatask list [--date <day> | --all] [--json]\n"
           "  tomatask done <id>\n"
           "  tomatask status               one line of JSON for the Omarchy bar\n"
           "  tomatask smoke [--screenshot <png>] [--tasks <json>] [--lang <code>]\n"
           "\n"
           "<day> is today, tomorrow, none or yyyy-MM-dd (default: today)."));
    return 0;
}

int status() {
    // Turned off in the settings: print nothing, and the Omarchy bar hides
    // the widget, so nobody has to edit the bar layout.
    const QSettings settings(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/tomatask/tomatask.conf",
                             QSettings::IniFormat);
    if (!settings.value("bar/show", true).toBool())
        return 0;

    TaskStore store;
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    int open = 0;
    for (const auto &task : store.tasksFor(today))
        open += !task.toMap().value("done").toBool();
    open += store.overdue(today).size();

    QJsonObject state;
    QFile file(Pomodoro::defaultStatePath());
    if (file.open(QIODevice::ReadOnly))
        state = QJsonDocument::fromJson(file.readAll()).object();
    // A state file left behind by a closed or crashed window says nothing.
    const qint64 pid = state.value("pid").toInteger();
    if (pid <= 0 || !QFileInfo::exists(QString("/proc/%1").arg(pid)))
        state = {};

    const QString phase = state.value("phase").toString();
    const bool running = state.value("running").toBool();
    int remaining = state.value("remaining").toInt();
    if (running)
        remaining = qMax<qint64>(0, (state.value("endsAt").toInteger() - QDateTime::currentMSecsSinceEpoch() + 999) / 1000);
    const bool started = running || (!state.isEmpty() && remaining != state.value("total").toInt());

    QString tooltip = open == 0 ? tr("Nothing left for today")
                                : tr("%n open task(s) for today", nullptr, open);
    QJsonObject line;
    if (started) {
        const QString icon = !running ? IconPause : phase == "focus" ? IconFocus : IconBreak;
        line["text"] = icon + " " + clock(remaining);
        const QString what = phase == "focus" ? tr("Focus") : phase == "short" ? tr("Short break") : tr("Long break");
        const QString task = state.value("task").toString();
        tooltip = what + (running ? "" : " " + tr("(paused)")) + (task.isEmpty() ? "" : ": " + task) + "\n" + tooltip;
        if (running && phase == "focus")
            line["class"] = "active";
    } else {
        line["text"] = open > 0 ? IconTasks + " " + QString::number(open) : IconTasks;
    }
    line["tooltip"] = tooltip + "\n" + tr("Click: open Tomatask");
    out(QString::fromUtf8(QJsonDocument(line).toJson(QJsonDocument::Compact)));
    return 0;
}
}

QString parseDay(const QString &word) {
    const QString w = word.trimmed().toLower();
    const QDate today = QDate::currentDate();
    if (w.isEmpty() || w == "today" || w == "dzis" || w == QString::fromUtf8("dziś"))
        return today.toString(Qt::ISODate);
    if (w == "tomorrow" || w == "jutro")
        return today.addDays(1).toString(Qt::ISODate);
    if (w == "none" || w == "brak")
        return QString("");
    return TaskStore::isDate(w) ? w : QString();
}

int runCli(const QStringList &arguments) {
    QStringList args = arguments.mid(1);
    if (args.isEmpty() || args.first() == "open")
        return -1;
    const QString command = args.takeFirst();
    const bool json = args.removeAll("--json") > 0;

    if (command == "help" || command == "--help" || command == "-h")
        return usage();
    if (command == "status")
        return status();

    const bool all = args.removeAll("--all") > 0;
    if (command == "add" || command == "list") {
        const QString day = parseDay(valueOf(args, "--date"));
        if (day.isNull()) {
            err(tr("Unknown day; use today, tomorrow, none or yyyy-MM-dd."));
            return 1;
        }
        TaskStore store;
        if (!store.error().isEmpty()) {
            err(store.error());
            return 1;
        }
        QObject::connect(&store, &TaskStore::taskAdded, [](const QVariantMap &task) { Hooks::run("task-added", task); });
        if (command == "add") {
            const QString id = store.add(args.join(' '), day);
            if (id.isEmpty() || !store.error().isEmpty()) {
                err(store.error().isEmpty() ? tr("Nothing to add.") : store.error());
                return 1;
            }
            if (json)
                out(QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(store.task(id))).toJson(QJsonDocument::Compact)));
            else
                out(tr("Added %1").arg(id));
            return 0;
        }
        QVariantList tasks;
        if (all) {
            for (const auto &value : store.tasks())
                tasks.append(value.toObject().toVariantMap());
        } else {
            tasks = store.tasksFor(day);
        }
        if (json) {
            out(QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(tasks)).toJson(QJsonDocument::Compact)));
        } else {
            for (const auto &value : tasks) {
                const QVariantMap task = value.toMap();
                out(QString("%1 [%2] %3").arg(task.value("id").toString(), task.value("done").toBool() ? "x" : " ",
                                             task.value("title").toString()));
            }
        }
        return 0;
    }

    if (command == "done") {
        TaskStore store;
        if (args.isEmpty() || store.task(args.first()).isEmpty()) {
            err(tr("No task with that id."));
            return 1;
        }
        QObject::connect(&store, &TaskStore::taskDone, [](const QVariantMap &task) { Hooks::run("task-done", task); });
        store.setDone(args.first(), true);
        if (!store.error().isEmpty()) {
            err(store.error());
            return 1;
        }
        return 0;
    }

    err(tr("Unknown command: %1").arg(command));
    usage();
    return 1;
}
