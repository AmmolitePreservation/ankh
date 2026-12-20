#pragma once

#include <QString>
#include <QtGlobal>

// The game processes a profile started, by process ID.
bool isProcessRunning(qint64 processID);
// Brings the process's visible main window to the front; false when it has none.
bool bringProcessToFront(qint64 processID);
// Ends the process at once, as Task Manager's End task does; false when Windows refuses.
bool endProcess(qint64 processID);
// How many running processes were started from this program file, whoever started them.
int countProcessesOf(const QString& programPath);
