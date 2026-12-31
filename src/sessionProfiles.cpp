#include "sessionProfiles.h"

#include "fatal.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace {

const int characterNameLimit = 32;

std::optional<QString> textField(const QJsonObject& object, const char* key, QString& problem)
{
  const QJsonValue value = object.value(QLatin1String(key));
  if (!value.isString()) {
    problem = QStringLiteral("%1 is not text").arg(QLatin1String(key));
    return std::nullopt;
  }
  return value.toString();
}

}

std::optional<QList<SessionProfile>> readSessionProfiles(const QByteArray& document, QString& problem)
{
  if (document.isEmpty()) {
    return QList<SessionProfile>();
  }
  QJsonParseError parseError;
  const QJsonDocument json = QJsonDocument::fromJson(document, &parseError);
  if (parseError.error != QJsonParseError::NoError) {
    problem = parseError.errorString();
    return std::nullopt;
  }
  if (!json.isObject() || !json.object().value(QLatin1String("profiles")).isArray()) {
    problem = QStringLiteral("it is not an object with a profiles list");
    return std::nullopt;
  }
  QList<SessionProfile> profiles;
  for (const QJsonValue& profileValue : json.object().value(QLatin1String("profiles")).toArray()) {
    const QJsonObject profileObject = profileValue.toObject();
    const std::optional<QString> name = textField(profileObject, "name", problem);
    if (!name || !profileObject.value(QLatin1String("copies")).isArray()) {
      problem = name ? QStringLiteral("profile %1 has no copies list").arg(*name) : QStringLiteral("a profile's %1").arg(problem);
      return std::nullopt;
    }
    // Profiles saved before Ankh could do these say nothing about them.
    SessionProfile profile{*name, {}, profileObject.value(QLatin1String("isKeptRunning")).toBool(false),
      profileObject.value(QLatin1String("isArranged")).toBool(false), profileObject.value(QLatin1String("smallScreen")).toString()};
    for (const QJsonValue& copyValue : profileObject.value(QLatin1String("copies")).toArray()) {
      const QJsonObject copyObject = copyValue.toObject();
      SessionCopy copy;
      for (const auto& [key, destination] : { std::pair<const char*, QString*>{"game", &copy.gameID}, {"server", &copy.server},
          {"account", &copy.account}, {"character", &copy.character} }) {
        const std::optional<QString> text = textField(copyObject, key, problem);
        if (!text) {
          problem = QStringLiteral("a copy in profile %1: %2").arg(profile.name, problem);
          return std::nullopt;
        }
        *destination = *text;
      }
      copy.isTicked = copyObject.value(QLatin1String("isTicked")).toBool(false);
      profile.copies.append(copy);
    }
    const QString profileProblem = sessionProfileProblem(profile, profiles);
    if (!profileProblem.isEmpty()) {
      problem = profileProblem;
      return std::nullopt;
    }
    profiles.append(profile);
  }
  return profiles;
}

QByteArray writeSessionProfiles(const QList<SessionProfile>& profiles)
{
  QJsonArray profileArray;
  for (const SessionProfile& profile : profiles) {
    QJsonArray copyArray;
    for (const SessionCopy& copy : profile.copies) {
      copyArray.append(QJsonObject{{QStringLiteral("game"), copy.gameID}, {QStringLiteral("server"), copy.server},
        {QStringLiteral("account"), copy.account}, {QStringLiteral("character"), copy.character},
        {QStringLiteral("isTicked"), copy.isTicked}});
    }
    profileArray.append(QJsonObject{{QStringLiteral("name"), profile.name}, {QStringLiteral("copies"), copyArray},
      {QStringLiteral("isKeptRunning"), profile.isKeptRunning}, {QStringLiteral("isArranged"), profile.isArranged},
      {QStringLiteral("smallScreen"), profile.smallScreen}});
  }
  return QJsonDocument(QJsonObject{{QStringLiteral("profiles"), profileArray}}).toJson(QJsonDocument::Indented);
}

QString sessionCharacterProblem(const QString& character)
{
  if (character.size() > characterNameLimit || character.trimmed() != character
      || std::any_of(character.begin(), character.end(), [](QChar letter) { return letter.unicode() < 0x20 || letter == QLatin1Char('"'); })) {
    return QStringLiteral("A character name is up to %1 characters, with no quotes and no spaces at either end.").arg(characterNameLimit);
  }
  return QString();
}

QString sessionProfileProblem(const SessionProfile& profile, const QList<SessionProfile>& others)
{
  if (profile.name.trimmed().isEmpty() || profile.name.trimmed() != profile.name) {
    return QStringLiteral("A profile needs a name with no spaces at either end.");
  }
  for (const SessionProfile& other : others) {
    if (other.name.compare(profile.name, Qt::CaseInsensitive) == 0) {
      return QStringLiteral("There is already a profile named %1.").arg(other.name);
    }
  }
  for (const SessionCopy& copy : profile.copies) {
    if (copy.gameID.isEmpty() || copy.server.isEmpty()) {
      return QStringLiteral("Every copy in %1 needs a game and a server.").arg(profile.name);
    }
    const QString characterProblem = sessionCharacterProblem(copy.character);
    if (!characterProblem.isEmpty()) {
      return characterProblem;
    }
  }
  return QString();
}

SessionStartPlan planSessionStart(const SessionProfile& profile, const QList<bool>& isLeftOut, const QMap<QString, int>& runningPerServer,
  const QMap<QString, int>& clientLimits, const QStringList& overriddenServers)
{
  if (isLeftOut.size() != profile.copies.size()) {
    fatal(QStringLiteral("The left out copies of profile %1 have %2 entries for %3 copies.").arg(profile.name).arg(isLeftOut.size())
      .arg(profile.copies.size()));
  }
  SessionStartPlan plan;
  QMap<QString, int> counted = runningPerServer;
  for (int index = 0; index < profile.copies.size(); index++) {
    if (isLeftOut[index]) {
      continue;
    }
    const QString& server = profile.copies[index].server;
    if (clientLimits.contains(server) && !overriddenServers.contains(server) && counted.value(server) >= clientLimits.value(server)) {
      plan.heldByLimit.append(index);
      continue;
    }
    counted[server] = counted.value(server) + 1;
    plan.starting.append(index);
  }
  return plan;
}

QStringList gamesOverOneCopy(const SessionProfile& profile, const SessionStartPlan& plan, const QMap<QString, int>& runningPerGame,
  const QStringList& singleCopyGames)
{
  QMap<QString, int> copiesPerGame = runningPerGame;
  for (int index : plan.starting) {
    const QString& gameID = profile.copies[index].gameID;
    copiesPerGame[gameID] = copiesPerGame.value(gameID) + 1;
  }
  QStringList overrun;
  for (const QString& gameID : singleCopyGames) {
    if (copiesPerGame.value(gameID) > 1) {
      overrun.append(gameID);
    }
  }
  return overrun;
}

QString serverOfProcess(const QMap<QString, QString>& environment)
{
  const QString named = environment.value(serverNameVariable);
  return named.isEmpty() ? environment.value(signInServerVariable) : named;
}

bool takesCharacter(const QString& game, const QString& variant)
{
  return game == QLatin1String("Asheron's Call") && variant == QLatin1String("endOfRetail");
}

QStringList characterArguments(const QString& game, const QString& variant, const QString& character)
{
  if (character.isEmpty()) {
    return {};
  }
  if (!takesCharacter(game, variant)) {
    fatal(QStringLiteral("%1 cannot enter the world as a character named at start.").arg(game));
  }
  return {QStringLiteral("-character"), character};
}
