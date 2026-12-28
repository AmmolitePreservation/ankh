#include "thwargLauncherImport.h"

#include "communityServers.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

namespace {

const QString noCharacter = QStringLiteral("None");

// Commas and equals signs in a name or a password are written as ^c and ^e, and the ^ itself as ^u.
QString decoded(QString text)
{
  text.replace(QStringLiteral("^e"), QStringLiteral("="));
  text.replace(QStringLiteral("^c"), QStringLiteral(","));
  text.replace(QStringLiteral("^u"), QStringLiteral("^"));
  return text;
}

// A line for each account: Name=...,Password=...,Alias=...
QMap<QString, QString> readPasswords(const QByteArray& accounts)
{
  QMap<QString, QString> passwords;
  for (const QString& line : QString::fromUtf8(accounts).split(QLatin1Char('\n'))) {
    if (line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char('\''))) {
      continue;
    }
    QMap<QString, QString> fields;
    for (const QString& pair : line.trimmed().split(QLatin1Char(','))) {
      const int equals = pair.indexOf(QLatin1Char('='));
      if (equals > 0) {
        fields.insert(decoded(pair.left(equals)), decoded(pair.mid(equals + 1)));
      }
    }
    if (fields.contains(QStringLiteral("Name")) && fields.contains(QStringLiteral("Password"))) {
      passwords.insert(fields.value(QStringLiteral("Name")).toLower(), fields.value(QStringLiteral("Password")));
    }
  }
  return passwords;
}

QString knownServer(const QStringList& servers, const QString& name)
{
  for (const QString& server : servers) {
    if (server.compare(name, Qt::CaseInsensitive) == 0) {
      return server;
    }
  }
  return QString();
}

}

QString thwargLauncherFolder()
{
  return QDir(qEnvironmentVariable("APPDATA")).absoluteFilePath(QStringLiteral("ThwargLauncher"));
}

ThwargLauncherImport readThwargLauncher(const QByteArray& accounts, const QMap<QString, QByteArray>& profiles, const QString& gameID,
  const QStringList& servers)
{
  ThwargLauncherImport taken;
  const QMap<QString, QString> passwords = readPasswords(accounts);
  QSet<QString> takenLogins;
  QSet<QString> unknownServers;
  for (auto file = profiles.begin(); file != profiles.end(); ++file) {
    QJsonParseError parseError;
    const QJsonDocument json = QJsonDocument::fromJson(file.value(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !json.isObject()) {
      taken.notes.append(QStringLiteral("The profile %1 could not be read.").arg(file.key()));
      continue;
    }
    // An account the player has unticked starts nowhere, whatever servers are ticked for it.
    QSet<QString> unticked;
    for (const QJsonValue& state : json.object().value(QLatin1String("AccountStates")).toArray()) {
      if (!state.toObject().value(QLatin1String("Active")).toBool()) {
        unticked.insert(state.toObject().value(QLatin1String("AccountName")).toString().toLower());
      }
    }
    SessionProfile profile{file.key().trimmed(), {}};
    for (const QJsonValue& value : json.object().value(QLatin1String("CharacterSettings")).toArray()) {
      const QJsonObject setting = value.toObject();
      const QString account = setting.value(QLatin1String("AccountName")).toString();
      const QString named = setting.value(QLatin1String("ServerName")).toString();
      if (!setting.value(QLatin1String("Active")).toBool() || unticked.contains(account.toLower())) {
        continue;
      }
      const QString server = knownServer(servers, named);
      if (server.isEmpty()) {
        unknownServers.insert(named);
        continue;
      }
      const QString password = passwords.value(account.toLower());
      const QString problem = password.isEmpty() ? QStringLiteral("no password is saved for it")
        : !communityAccountProblem(account).isEmpty() ? communityAccountProblem(account) : communityPasswordProblem(password);
      if (!problem.isEmpty()) {
        taken.notes.append(QStringLiteral("The account %1 was left out: %2").arg(account, problem));
        continue;
      }
      const QString key = communityAccountKey(account);
      const QString chosen = setting.value(QLatin1String("ChosenCharacter")).toString();
      const QString character = chosen == noCharacter || !sessionCharacterProblem(chosen).isEmpty() ? QString() : chosen;
      profile.copies.append(SessionCopy{gameID, server, key, character});
      const QString login = server + QLatin1Char('\n') + key;
      if (!takenLogins.contains(login)) {
        takenLogins.insert(login);
        taken.logins.append(ThwargLauncherImport::Login{server, key, password});
      }
    }
    if (!profile.copies.isEmpty()) {
      taken.profiles.append(profile);
    }
  }
  QStringList unknown(unknownServers.begin(), unknownServers.end());
  std::sort(unknown.begin(), unknown.end());
  for (const QString& server : unknown) {
    taken.notes.append(QStringLiteral("The server %1 is not in the community's list, so its copies were left out.").arg(server));
  }
  taken.notes.removeDuplicates();
  return taken;
}

QList<SessionProfile> withTakenProfiles(const QList<SessionProfile>& profiles, const QList<SessionProfile>& taken)
{
  QList<SessionProfile> merged = profiles;
  for (const SessionProfile& profile : taken) {
    const auto known = std::find_if(merged.begin(), merged.end(),
      [&](const SessionProfile& candidate) { return candidate.name.compare(profile.name, Qt::CaseInsensitive) == 0; });
    if (known == merged.end()) {
      merged.append(profile);
    } else {
      known->copies = profile.copies;
    }
  }
  return merged;
}
