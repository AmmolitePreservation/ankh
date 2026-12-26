#pragma once

#include <QList>
#include <QString>
#include <QtGlobal>

// What is known of a copy that Ankh keeps running. Times are in seconds.
struct CopyHealth {
  bool isRunning = true;
  // Of a copy that has ended.
  quint32 exitCode = 0;
  // How long its window has not answered, 0 while it does.
  qint64 silentSeconds = 0;
  // How long nothing has come from the server to a character in the world.
  qint64 unheardSeconds = 0;
  // How long it has been back at the sign-in screen after it was in the world, with nobody at it.
  qint64 droppedSeconds = 0;
  // How long ago Ankh started it again, each time.
  QList<qint64> restartsAgo;
};

enum class Healing { leaveAlone, end, startAgain, giveUp };

// Two minutes: the stability plugin writes its dump of a frozen game after one.
inline constexpr int silentSecondsAllowed = 120;
// The longest any of the games goes without a word from its server is half a minute.
inline constexpr int unheardSecondsAllowed = 180;
inline constexpr int droppedSecondsAllowed = 60;
inline constexpr int restartsAllowed = 3;
inline constexpr int restartWindowSeconds = 600;

// A copy that closed normally (exit code 0) was closed by the player and stays closed.
Healing healingFor(const CopyHealth& health);
// Why a running copy is ended: "stopped answering", "heard nothing from its server" or "lost its server".
QString describeEnding(const CopyHealth& health);
// "crashed (0xC0000005)", or "was ended" for any other code, such as Task Manager's.
QString describeEnd(quint32 exitCode);
