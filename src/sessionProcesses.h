#pragma once

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>
#include <QtGlobal>

// The game processes a profile started, by process ID.
bool isProcessRunning(qint64 processID);
// Brings the process's visible main window to the front; false when it has none.
bool bringProcessToFront(qint64 processID);
// Ends the process at once, as Task Manager's End task does; false when Windows refuses.
bool endProcess(qint64 processID);
// The running processes started from this program file, whoever started them.
QList<qint64> processesOf(const QString& programPath);
// Asks each of the process's top-level windows to close, as its close button does; false when it has none.
bool requestProcessClose(qint64 processID);
// The values of these variables in the process's environment as it is now, 32-bit and 64-bit processes alike; empty
// when the process has ended or cannot be read.
std::optional<QMap<QString, QString>> readProcessEnvironment(qint64 processID, const QStringList& names);
