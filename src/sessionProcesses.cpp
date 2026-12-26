#include "sessionProcesses.h"

#include "fatal.h"

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <winternl.h>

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

qint64 processInFront()
{
  DWORD processID = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &processID);
  return processID;
}

static QRect rectangleOf(const RECT& area)
{
  return QRect(area.left, area.top, area.right - area.left, area.bottom - area.top);
}

static std::optional<MONITORINFOEXW> monitorInformation(HMONITOR monitor)
{
  MONITORINFOEXW information{};
  information.cbSize = sizeof(information);
  return GetMonitorInfoW(monitor, &information) ? std::optional<MONITORINFOEXW>(information) : std::nullopt;
}

static QString screenName(const MONITORINFOEXW& information)
{
  return QString::fromWCharArray(information.szDevice).section(QLatin1Char('\\'), -1);
}

static BOOL CALLBACK addScreen(HMONITOR monitor, HDC, LPRECT, LPARAM data)
{
  auto& screens = *reinterpret_cast<QList<ScreenArea>*>(data);
  if (const auto information = monitorInformation(monitor)) {
    const bool isPrimary = (information->dwFlags & MONITORINFOF_PRIMARY) != 0;
    screens.insert(isPrimary ? 0 : screens.size(), {screenName(*information), rectangleOf(information->rcMonitor), rectangleOf(information->rcWork)});
  }
  return TRUE;
}

QList<ScreenArea> connectedScreens()
{
  QList<ScreenArea> screens;
  EnumDisplayMonitors(nullptr, nullptr, addScreen, reinterpret_cast<LPARAM>(&screens));
  return screens;
}

QString screenOf(qint64 processID)
{
  WindowSearch search{static_cast<DWORD>(processID), nullptr};
  EnumWindows(findVisibleWindow, reinterpret_cast<LPARAM>(&search));
  const auto information = search.window == nullptr ? std::nullopt : monitorInformation(MonitorFromWindow(search.window, MONITOR_DEFAULTTONEAREST));
  return information ? screenName(*information) : QString();
}

bool isProcessAnswering(qint64 processID)
{
  WindowSearch search{static_cast<DWORD>(processID), nullptr};
  EnumWindows(findVisibleWindow, reinterpret_cast<LPARAM>(&search));
  return search.window == nullptr || !IsHungAppWindow(search.window);
}

std::shared_ptr<WatchedProcess> WatchedProcess::watch(qint64 processID)
{
  HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(processID));
  return process == nullptr ? nullptr : std::shared_ptr<WatchedProcess>(new WatchedProcess(process));
}

WatchedProcess::WatchedProcess(void* newHandle)
  : handle(newHandle)
{
}

WatchedProcess::~WatchedProcess()
{
  CloseHandle(handle);
}

bool WatchedProcess::isRunning() const
{
  return WaitForSingleObject(handle, 0) == WAIT_TIMEOUT;
}

std::optional<quint32> WatchedProcess::exitCode() const
{
  DWORD code = 0;
  if (isRunning() || !GetExitCodeProcess(handle, &code)) {
    return std::nullopt;
  }
  return code;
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

QList<qint64> processesOf(const QString& programPath)
{
  const QString wanted = QDir::toNativeSeparators(QFileInfo(programPath).absoluteFilePath());
  const QString wantedName = QFileInfo(programPath).fileName();
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    fatal(QStringLiteral("Windows could not list the running programs (error %1).").arg(GetLastError()));
  }
  QList<qint64> processIDs;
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
      processIDs.append(entry.th32ProcessID);
    }
    CloseHandle(process);
  }
  CloseHandle(snapshot);
  return processIDs;
}

bool requestProcessClose(qint64 processID)
{
  WindowSearch search{static_cast<DWORD>(processID), nullptr};
  EnumWindows(findVisibleWindow, reinterpret_cast<LPARAM>(&search));
  if (search.window == nullptr) {
    return false;
  }
  return PostMessageW(search.window, WM_CLOSE, 0, 0) != FALSE;
}

std::optional<QMap<QString, QString>> readProcessEnvironment(qint64 processID, const QStringList& names)
{
  HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, static_cast<DWORD>(processID));
  if (process == nullptr) {
    return std::nullopt;
  }
  const auto read = [process](quint64 address, void* buffer, size_t size) {
    SIZE_T done = 0;
    return ReadProcessMemory(process, reinterpret_cast<LPCVOID>(address), buffer, size, &done) && done == size;
  };
  BOOL isWow64 = FALSE;
  quint64 environment = 0;
  quint64 environmentSize = 0;
  bool isRead = IsWow64Process(process, &isWow64) != FALSE;
  // A 32-bit game changes its environment through its own 32-bit process block, so that is the one to read.
  if (isRead && isWow64) {
    ULONG_PTR block32 = 0;
    isRead = NtQueryInformationProcess(process, ProcessWow64Information, &block32, sizeof(block32), nullptr) == 0 && block32 != 0;
    quint32 parameters = 0;
    quint32 environment32 = 0;
    quint32 size32 = 0;
    isRead = isRead && read(block32 + 0x10, &parameters, sizeof(parameters)) && read(quint64(parameters) + 0x48, &environment32, sizeof(environment32))
      && read(quint64(parameters) + 0x290, &size32, sizeof(size32));
    environment = environment32;
    environmentSize = size32;
  } else if (isRead) {
    PROCESS_BASIC_INFORMATION basic{};
    isRead = NtQueryInformationProcess(process, ProcessBasicInformation, &basic, sizeof(basic), nullptr) == 0;
    quint64 parameters = 0;
    isRead = isRead && read(reinterpret_cast<quint64>(basic.PebBaseAddress) + 0x20, &parameters, sizeof(parameters))
      && read(parameters + 0x80, &environment, sizeof(environment)) && read(parameters + 0x3F0, &environmentSize, sizeof(environmentSize));
  }
  QByteArray block;
  if (isRead && environment != 0 && environmentSize > 0 && environmentSize <= 4 * 1024 * 1024) {
    block.resize(qsizetype(environmentSize));
    isRead = read(environment, block.data(), size_t(block.size()));
  } else {
    isRead = false;
  }
  CloseHandle(process);
  if (!isRead) {
    return std::nullopt;
  }
  QMap<QString, QString> values;
  const auto* text = reinterpret_cast<const wchar_t*>(block.constData());
  const qsizetype length = block.size() / qsizetype(sizeof(wchar_t));
  for (qsizetype start = 0; start < length && text[start] != 0;) {
    qsizetype end = start;
    while (end < length && text[end] != 0) {
      end++;
    }
    const QString entry = QString::fromWCharArray(text + start, int(end - start));
    const qsizetype equals = entry.indexOf(QLatin1Char('='), 1);
    for (const QString& name : names) {
      if (equals > 0 && entry.left(equals).compare(name, Qt::CaseInsensitive) == 0) {
        values.insert(name, entry.mid(equals + 1));
      }
    }
    start = end + 1;
  }
  return values;
}
