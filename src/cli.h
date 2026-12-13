#pragma once

#include <QStringList>

// Commands that need no window, for the Omarchy bar, a terminal or an agent:
// tomatask add, list, done and status. Returns the exit code, or -1 when the
// arguments ask for the window instead.
int runCli(const QStringList &arguments);

// Reads "today", "tomorrow", their Polish forms, "none" or yyyy-MM-dd.
// Returns a null string for anything else.
QString parseDay(const QString &word);
