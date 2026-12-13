#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "cli.h"
#include "hooks.h"
#include "pomodoro.h"
#include "taskstore.h"
#include "theme.h"
#include "translator.h"

class TomataskTests : public QObject {
    Q_OBJECT

private slots:
    void addsAndListsByDay()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        const QString a = store.add("  Write   chapter ", "2026-12-13");
        store.add("Gym", "2026-12-14");
        QVERIFY(!a.isEmpty());
        QCOMPARE(store.tasksFor("2026-12-13").size(), 1);
        QCOMPARE(store.tasksFor("2026-12-13").first().toMap().value("title").toString(), QString("Write chapter"));
        QVERIFY(store.add("   ", "2026-12-13").isEmpty());
        QVERIFY(store.add("Bad day", "13.12.2026").isEmpty());
    }

    void keepsOpenTasksFirst()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        const QString first = store.add("First", "2026-12-13");
        store.add("Second", "2026-12-13");
        store.toggle(first);
        const auto tasks = store.tasksFor("2026-12-13");
        QCOMPARE(tasks.at(0).toMap().value("title").toString(), QString("Second"));
        QCOMPARE(tasks.at(1).toMap().value("done").toBool(), true);
    }

    void savesAndReloads()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("tasks.json");
        {
            TaskStore store(path);
            const QString id = store.add("Persist me", "2026-12-13");
            store.addPomodoro(id);
        }
        TaskStore again(path);
        const auto task = again.tasksFor("2026-12-13").first().toMap();
        QCOMPARE(task.value("title").toString(), QString("Persist me"));
        QCOMPARE(task.value("pomodoros").toInt(), 1);
    }

    void undoesAndRedoes()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        const QString id = store.add("Task", "2026-12-13");
        store.remove(id);
        QCOMPARE(store.tasksFor("2026-12-13").size(), 0);
        store.undo();
        QCOMPARE(store.tasksFor("2026-12-13").size(), 1);
        store.redo();
        QCOMPARE(store.tasksFor("2026-12-13").size(), 0);
    }

    void listsOverdueOpenTasks()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        store.add("Late", "2026-12-10");
        const QString done = store.add("Late but done", "2026-12-11");
        store.setDone(done, true);
        store.add("Today", "2026-12-13");
        store.add("Someday", "");
        const auto late = store.overdue("2026-12-13");
        QCOMPARE(late.size(), 1);
        QCOMPARE(late.first().toMap().value("title").toString(), QString("Late"));
    }

    void summarisesTheMonth()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        store.add("A", "2026-12-13");
        store.setDone(store.add("B", "2026-12-13"), true);
        store.add("Next month edge", "2027-01-02");
        const auto summary = store.monthSummary(2026, 12);
        QCOMPARE(summary.value("2026-12-13").toMap().value("open").toInt(), 1);
        QCOMPARE(summary.value("2026-12-13").toMap().value("done").toInt(), 1);
        QVERIFY(summary.contains("2027-01-02"));
    }

    void refusesToOverwriteADamagedFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("tasks.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ not json");
        file.close();
        TaskStore store(path);
        QVERIFY(!store.error().isEmpty());
        store.add("Would overwrite", "2026-12-13");
        QFile check(path);
        QVERIFY(check.open(QIODevice::ReadOnly));
        QCOMPARE(check.readAll(), QByteArray("{ not json"));
    }

    void picksUpChangesFromOutside()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("tasks.json");
        TaskStore window(path);
        window.add("From window", "2026-12-13");
        {
            TaskStore terminal(path);
            terminal.add("From terminal", "2026-12-13");
        }
        QTRY_COMPARE(window.tasksFor("2026-12-13").size(), 2);
    }

    void pomodoroCyclesThroughBreaks()
    {
        QTemporaryDir dir;
        Pomodoro timer(dir.filePath("tomatask.conf"), {}, false);
        timer.setLongEvery(2);
        timer.setTaskId("abc");
        QSignalSpy credited(&timer, &Pomodoro::focusCompleted);
        QCOMPARE(timer.phase(), QString("focus"));
        timer.complete();
        QCOMPARE(timer.phase(), QString("short"));
        QCOMPARE(credited.size(), 1);
        QCOMPARE(credited.first().first().toString(), QString("abc"));
        timer.complete();
        QCOMPARE(timer.phase(), QString("focus"));
        timer.complete();
        QCOMPARE(timer.phase(), QString("long"));
        QCOMPARE(timer.doneToday(), 2);
    }

    void pomodoroSkipDoesNotCount()
    {
        QTemporaryDir dir;
        Pomodoro timer(dir.filePath("tomatask.conf"), {}, false);
        QSignalSpy credited(&timer, &Pomodoro::focusCompleted);
        timer.skip();
        QCOMPARE(timer.phase(), QString("short"));
        QCOMPARE(credited.size(), 0);
        QCOMPARE(timer.doneToday(), 0);
    }

    void pomodoroPausesAndResets()
    {
        QTemporaryDir dir;
        Pomodoro timer(dir.filePath("tomatask.conf"), {}, false);
        timer.setFocusMinutes(10);
        QCOMPARE(timer.remaining(), 600);
        timer.start();
        QVERIFY(timer.running());
        timer.pause();
        QVERIFY(!timer.running());
        QVERIFY(timer.remaining() <= 600 && timer.remaining() >= 599);
        timer.reset();
        QCOMPARE(timer.remaining(), 600);
        QVERIFY(!timer.started());
    }

    void pomodoroWritesStateForTheBar()
    {
        QTemporaryDir dir;
        const QString state = dir.filePath("run/pomodoro.json");
        Pomodoro timer(dir.filePath("tomatask.conf"), state, false);
        timer.setTaskTitle("Chapter");
        timer.start();
        QFile file(state);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
        QCOMPARE(object.value("running").toBool(), true);
        QCOMPARE(object.value("task").toString(), QString("Chapter"));
        QVERIFY(object.value("endsAt").toInteger() > 0);
    }

    void runsHookWithTheTask()
    {
        QTemporaryDir dir;
        const QString out = dir.filePath("out.txt");
        write(dir.filePath("task-done"), ("#!/bin/sh\necho \"$TOMATASK_EVENT|$TOMATASK_TASK_TITLE|$TOMATASK_TASK_DATE\" > '" + out + "'\n").toUtf8());
        QFile::setPermissions(dir.filePath("task-done"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QVERIFY(Hooks::run("task-done", {{"id", "a1"}, {"title", "Write"}, {"date", "2026-12-13"}}, dir.path()));
        QTRY_VERIFY(QFileInfo(out).size() > 0);
        QFile file(out);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll().trimmed(), QByteArray("task-done|Write|2026-12-13"));
    }

    void skipsMissingOrNonExecutableHooks()
    {
        QTemporaryDir dir;
        QVERIFY(!Hooks::run("focus-done", {}, dir.path()));
        write(dir.filePath("focus-done"), "#!/bin/sh\n");
        QVERIFY(!Hooks::run("focus-done", {}, dir.path()));
    }

    void storeAnnouncesAddedAndDoneTasks()
    {
        QTemporaryDir dir;
        TaskStore store(dir.filePath("tasks.json"));
        QSignalSpy added(&store, &TaskStore::taskAdded);
        QSignalSpy done(&store, &TaskStore::taskDone);
        const QString id = store.add("Task", "2026-12-13");
        store.toggle(id);
        store.toggle(id);
        QCOMPARE(added.size(), 1);
        QCOMPARE(added.first().first().toMap().value("title").toString(), QString("Task"));
        QCOMPARE(done.size(), 1);
    }

    void parsesDays()
    {
        const QDate today = QDate::currentDate();
        QCOMPARE(parseDay("today"), today.toString(Qt::ISODate));
        QCOMPARE(parseDay("jutro"), today.addDays(1).toString(Qt::ISODate));
        QCOMPARE(parseDay("2026-12-24"), QString("2026-12-24"));
        QCOMPARE(parseDay("none"), QString(""));
        QVERIFY(parseDay("wtorek").isNull());
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeCanIgnoreOmarchy()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "mode = \"light\"\naccent = \"#112233\"\n");
        Theme theme(dir.path());
        theme.useSettings(dir.filePath("tomatask.conf"));
        QVERIFY(theme.omarchy());
        QCOMPARE(theme.accent(), QString("#112233"));
        QVERIFY(theme.light());

        theme.setFollowOmarchy(false);
        theme.setCustomAccent("#e5484d");
        QCOMPARE(theme.accent(), QString("#E5484D"));
        QVERIFY(!theme.light());

        Theme again(dir.path());
        again.useSettings(dir.filePath("tomatask.conf"));
        QVERIFY(!again.followOmarchy());
        QCOMPARE(again.accent(), QString("#E5484D"));
    }

    void themeWithoutOmarchyUsesOwnChoice()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        theme.useSettings(dir.filePath("tomatask.conf"));
        QVERIFY(!theme.omarchy());
        theme.setCustomLight(true);
        QVERIFY(theme.light());
    }

    void pomodoroRemembersBarVisibility()
    {
        QTemporaryDir dir;
        {
            Pomodoro timer(dir.filePath("tomatask.conf"), {}, false);
            QVERIFY(timer.showInBar());
            timer.setShowInBar(false);
        }
        Pomodoro again(dir.filePath("tomatask.conf"), {}, false);
        QVERIFY(!again.showInBar());
    }

    void translatorUsesFallbackWithoutOmarchyLanguage()
    {
        QTemporaryDir dir;
        write(dir.path() + "/pl.json", R"({"Today": "Dziś"})");
        Translator translator(dir.path() + "/language", dir.path(), nullptr, "pl");
        QCOMPARE(translator.language(), QString("pl"));
        QCOMPARE(translator.translate("Main", "Today"), QString("Dziś"));
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "en\n");
        write(dir.path() + "/pl.json", R"({"Today": "Dziś"})");
        Translator translator(dir.path() + "/language", dir.path(), nullptr, "pl");
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Today").isNull());
    }

    void polishCatalogHasPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pl\n");
        QFile catalog(QString(SRCDIR) + "/../src/i18n/pl.json");
        QVERIFY(catalog.open(QIODevice::ReadOnly));
        write(dir.path() + "/pl.json", catalog.readAll());
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("cli", "%n open task(s) for today", nullptr, 1), QString("%n zadanie na dziś"));
        QCOMPARE(translator.translate("cli", "%n open task(s) for today", nullptr, 3), QString("%n zadania na dziś"));
        QCOMPARE(translator.translate("cli", "%n open task(s) for today", nullptr, 12), QString("%n zadań na dziś"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(TomataskTests)
#include "tomatask_tests.moc"
