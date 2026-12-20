#include "sessionProcesses.h"

#include "fatal.h"

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>

#include <QDir>
#include <QFileInfo>

namespace {

struct WindowSearch {
  DWORD processID;
  HWND window;
};

BOOL CALLBACK findVisibleWindow(HWND window, LPARAM parameter)
{
  auto* search = reinterpret_cast<WindowSearch*>(parameter);
  DWORD owner = 0;
  GetWindowThreadProcessId(window, &owner);
  if (owner == search->processID && IsWindowVisible(window) && GetWindow(window, GW_OWNER) == nullptr) {
    search->window = window;
    return FALSE;
  }
  return TRUE;
}

}

bool isProcessRunning(qint64 processID)
{
  HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(processID));
  if (process == nullptr) {
    return false;
  }
  const bool isRunning = WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
  CloseHandle(process);
  return isRunning;
}

bool bringProcessToFront(qint64 processID)
{
  WindowSearch search{static_cast<DWORD>(processID), nullptr};
  EnumWindows(findVisibleWindow, reinterpret_cast<LPARAM>(&search));
  if (search.window == nullptr) {
    return false;
  }
  if (IsIconic(search.window)) {
    ShowWindow(search.window, SW_RESTORE);
  }
  return SetForegroundWindow(search.window) != FALSE;
}

bool endProcess(qint64 processID)
{
  HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(processID));
  if (process == nullptr) {
    return false;
  }
  const bool isEnded = TerminateProcess(process, 1) != FALSE;
  CloseHandle(process);
  return isEnded;
}

int countProcessesOf(const QString& programPath)
{
  const QString wanted = QDir::toNativeSeparators(QFileInfo(programPath).absoluteFilePath());
  const QString wantedName = QFileInfo(programPath).fileName();
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    fatal(QStringLiteral("Windows could not list the running programs (error %1).").arg(GetLastError()));
  }
  int count = 0;
  PROCESSENTRY32W entry{};
  entry.dwSize = sizeof(entry);
  for (BOOL hasEntry = Process32FirstW(snapshot, &entry); hasEntry; hasEntry = Process32NextW(snapshot, &entry)) {
    if (QString::fromWCharArray(entry.szExeFile).compare(wantedName, Qt::CaseInsensitive) != 0) {
      continue;
    }
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
    if (process == nullptr) {
      continue;
    }
    wchar_t path[MAX_PATH * 4];
    DWORD length = MAX_PATH * 4;
    if (QueryFullProcessImageNameW(process, 0, path, &length)
        && QString::fromWCharArray(path, int(length)).compare(wanted, Qt::CaseInsensitive) == 0) {
      count++;
    }
    CloseHandle(process);
  }
  CloseHandle(snapshot);
  return count;
}
