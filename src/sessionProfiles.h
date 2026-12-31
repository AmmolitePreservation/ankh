#pragma once

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>

// One copy of a game that a profile starts: the game in Ankh's library, the world or community server it signs in to,
// the saved login it signs in with (empty for the player's own account on the game's world), and the character it
// enters the world as (empty to stop at character select).
struct SessionCopy {
  QString gameID;
  QString server;
  QString account;
  QString character;
  // Among the copies the player starts together with Start ticked.
  bool isTicked = false;
};

struct SessionProfile {
  QString name;
  QList<SessionCopy> copies;
  // A copy that crashes or stops answering is started again.
  bool isKeptRunning = false;
  // Its games share a screen, the one in front large and the others small beside it.
  bool isArranged = false;
  // The screen the small ones go to by its name in Windows (DISPLAY2); empty for beside the large one.
  QString smallScreen;
};

// The profiles as Ankh keeps them, a JSON document; an empty document holds none.
std::optional<QList<SessionProfile>> readSessionProfiles(const QByteArray& document, QString& problem);
QByteArray writeSessionProfiles(const QList<SessionProfile>& profiles);
// Why a profile cannot be kept beside the others, or an empty string.
QString sessionProfileProblem(const SessionProfile& profile, const QList<SessionProfile>& others);
QString sessionCharacterProblem(const QString& character);

struct SessionStartPlan {
  QList<int> starting;
  QList<int> heldByLimit;
};

// Which of a profile's copies start, in the profile's order: those not left out, as a running one is, except where a server's client limit,
// counting the copies already running there, leaves no room and the player has not overridden that server's limit.
SessionStartPlan planSessionStart(const SessionProfile& profile, const QList<bool>& isLeftOut, const QMap<QString, int>& runningPerServer,
  const QMap<QString, int>& clientLimits, const QStringList& overriddenServers);

// The games a plan would run more than one copy of at once, counting the copies already running, among the games that
// run one copy at a time.
QStringList gamesOverOneCopy(const SessionProfile& profile, const SessionStartPlan& plan, const QMap<QString, int>& runningPerGame,
  const QStringList& singleCopyGames);

// Ankh names the server it starts a game for in the game's environment, so the copies running on a server can be
// counted however they were started; the login plugin's own variable names a community server too.
inline const QString serverNameVariable = QStringLiteral("ankhServerName");
inline const QString signInServerVariable = QStringLiteral("ankhPluginsSignInServer");
inline const QStringList serverVariables{serverNameVariable, signInServerVariable};
// The server a running game was started for, from those variables; empty when it does not say.
QString serverOfProcess(const QMap<QString, QString>& environment);

// Whether the game's login plugin enters the world as a character named at start, and the arguments that name it.
bool takesCharacter(const QString& game, const QString& variant);
QStringList characterArguments(const QString& game, const QString& variant, const QString& character);
