#pragma once

#include <QList>
#include <QMap>
#include <QRect>
#include <QString>
#include <QStringList>

#include <memory>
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
// The process of the window in front.
qint64 processInFront();
struct ScreenArea {
  // DISPLAY1 and so on.
  QString name;
  // In Windows' own pixels: all of it, and what its taskbar leaves free.
  QRect whole;
  QRect free;
};

// The primary one first.
QList<ScreenArea> connectedScreens();
// The name of the screen the process's main window is on; empty while it has none.
QString screenOf(qint64 processID);
// Whether the process's main window reads its messages; true while it has none.
bool isProcessAnswering(qint64 processID);

// A process held from its start on, so what it ended with can be read, and its number cannot come to mean another one.
class WatchedProcess {
public:
  // Null when the process is gone already or Windows refuses.
  static std::shared_ptr<WatchedProcess> watch(qint64 processID);
  ~WatchedProcess();
  WatchedProcess(const WatchedProcess&) = delete;
  WatchedProcess& operator=(const WatchedProcess&) = delete;

  bool isRunning() const;
  // What it ended with; std::nullopt while it runs.
  std::optional<quint32> exitCode() const;

private:
  explicit WatchedProcess(void* handle);
  void* handle;
};

// The values of these variables in the process's environment as it is now, 32-bit and 64-bit processes alike; empty
// when the process has ended or cannot be read.
std::optional<QMap<QString, QString>> readProcessEnvironment(qint64 processID, const QStringList& names);
