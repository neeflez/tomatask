#pragma once

#include <QString>
#include <QVariantMap>

// User hooks: executable files named after an event in the hooks folder
// (~/.config/tomatask/hooks/ on Linux) run when that event happens, so
// anyone can bolt behaviour on without touching the code: log finished
// sessions, sync to another app, pause music, anything.
//
// Events: task-added, task-done, focus-done, break-done.
// The task, when there is one, arrives as environment variables:
// TOMATASK_EVENT, TOMATASK_TASK_ID, TOMATASK_TASK_TITLE, TOMATASK_TASK_DATE.
namespace Hooks {
QString directory();
// Starts the hook for the event, if there is one, without waiting for it.
// Returns whether a hook was started.
bool run(const QString &event, const QVariantMap &task = {}, const QString &directory = {});
}
