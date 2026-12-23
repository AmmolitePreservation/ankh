#pragma once

#include <QByteArray>
#include <QString>

#include <functional>
#include <optional>

class QObject;

// Where a running game stands, as its login plugin tells it on the loader's pipe.
struct SessionReport {
  // starting, signIn, characters, entering, world, or unknown for a game that does not say.
  QString screen;
  QString character;
  // Since anything last came from the server; std::nullopt when the plugin does not say, or none is needed at the moment.
  std::optional<qint64> unheardSeconds;
};

// The plugin's answer line; std::nullopt for anything else, such as an older plugin's error.
std::optional<SessionReport> parseSessionReport(const QByteArray& line);
// "In the world as Roster Liss", and so on; empty for a game that does not say.
QString describeSession(const SessionReport& report);
// The server is done with this copy's sign-in, so the next one can come.
bool isPastSignIn(const SessionReport& report);
bool isInWorld(const SessionReport& report);

// Sends one command to the plugins of a running game and hands their answer line to done, on this thread, unless context has
// gone by then; empty when the game has no such pipe, or does not answer within a second.
void sendToGame(qint64 processID, const QByteArray& command, QObject* context, const std::function<void(const QByteArray&)>& done);

// Asks the game and hands the answer to done, on this thread; std::nullopt when there is none.
void askSession(qint64 processID, QObject* context, const std::function<void(const std::optional<SessionReport>&)>& done);
