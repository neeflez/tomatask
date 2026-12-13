#include "hooks.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

QString Hooks::directory() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/tomatask/hooks";
}

bool Hooks::run(const QString &event, const QVariantMap &task, const QString &dir) {
    const QDir hooks(dir.isEmpty() ? directory() : dir);
    // A hook is the file named after the event, with or without an extension
    // (focus-done, focus-done.sh, focus-done.bat).
    const QFileInfoList found = hooks.entryInfoList({event, event + ".*"}, QDir::Files, QDir::Name);
    if (found.isEmpty())
        return false;
    const QFileInfo hook = found.first();

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("TOMATASK_EVENT", event);
    env.insert("TOMATASK_TASK_ID", task.value("id").toString());
    env.insert("TOMATASK_TASK_TITLE", task.value("title").toString());
    env.insert("TOMATASK_TASK_DATE", task.value("date").toString());

    QProcess process;
    process.setProcessEnvironment(env);
    process.setWorkingDirectory(hooks.absolutePath());
#ifdef Q_OS_WIN
    const QString suffix = hook.suffix().toLower();
    if (suffix == "ps1") {
        process.setProgram("powershell");
        process.setArguments({"-NoProfile", "-ExecutionPolicy", "Bypass", "-File", hook.absoluteFilePath()});
    } else {
        process.setProgram("cmd");
        process.setArguments({"/c", hook.absoluteFilePath()});
    }
#else
    if (!hook.isExecutable())
        return false;
    process.setProgram(hook.absoluteFilePath());
#endif
    return process.startDetached();
}
