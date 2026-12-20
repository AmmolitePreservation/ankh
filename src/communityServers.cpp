#include "communityServers.h"

#include <QMap>
#include <QXmlStreamReader>

#include <algorithm>

#define NOMINMAX
#include <windows.h>

namespace {

const int accountNameLimit = 32;
const int passwordLimit = 128;
const int serverNameLimit = 65535;

const QList<CommunityServerSource>& sources()
{
  static const QList<CommunityServerSource> all = {
    { QStringLiteral("Asheron's Call"), QStringLiteral("endOfRetail"),
      QUrl(QStringLiteral("https://raw.githubusercontent.com/acresources/serverslist/master/Servers.xml")), QStringLiteral("acServers.xml"),
      QStringLiteral("ACE") },
  };
  return all;
}

bool isSendable(const QString& text)
{
  return std::all_of(text.begin(), text.end(), [](QChar character) { return character.unicode() >= 0x21 && character.unicode() <= 0x7E; });
}

bool isSameName(const QString& first, const QString& second)
{
  return CompareStringOrdinal(reinterpret_cast<LPCWCH>(first.utf16()), static_cast<int>(first.size()),
    reinterpret_cast<LPCWCH>(second.utf16()), static_cast<int>(second.size()), TRUE) == CSTR_EQUAL;
}

// The game shows and sends a server's name as Windows-1252 text.
QString serverNameProblem(const QString& name)
{
  if (name.isEmpty()) {
    return QStringLiteral("is empty");
  }
  if (name.front().isSpace() || name.back().isSpace()) {
    return QStringLiteral("starts or ends with a space");
  }
  if (std::any_of(name.begin(), name.end(), [](QChar character) { return character.unicode() < 0x20 || character.unicode() == 0x7F; })) {
    return QStringLiteral("has control characters");
  }
  BOOL isUnrepresentable = FALSE;
  const int narrowLength = WideCharToMultiByte(1252, WC_NO_BEST_FIT_CHARS, reinterpret_cast<LPCWCH>(name.utf16()), static_cast<int>(name.size()),
    nullptr, 0, nullptr, &isUnrepresentable);
  if (narrowLength == 0 || isUnrepresentable) {
    return QStringLiteral("has characters outside Windows-1252");
  }
  if (narrowLength > serverNameLimit) {
    return QStringLiteral("is longer than 65535 characters");
  }
  return QString();
}

QString itemProblem(const QMap<QString, QString>& fields, CommunityServer& server)
{
  server.name = fields.value(QStringLiteral("name"));
  const QString nameProblem = serverNameProblem(server.name);
  if (!nameProblem.isEmpty()) {
    return QStringLiteral("a server's name %1").arg(nameProblem);
  }
  server.host = fields.value(QStringLiteral("server_host"));
  server.type = fields.value(QStringLiteral("type"));
  server.status = fields.value(QStringLiteral("status"));
  server.description = fields.value(QStringLiteral("description"));
  server.websiteUrl = fields.value(QStringLiteral("website_url"));
  server.discordUrl = fields.value(QStringLiteral("discord_url"));
  static const QString hostBreakers = QStringLiteral(" \t\",:");
  if (server.host.isEmpty() || std::any_of(server.host.begin(), server.host.end(), [](QChar character) { return hostBreakers.contains(character); })) {
    return QStringLiteral("%1's server_host '%2' is not a host name or address").arg(server.name, server.host);
  }
  const QString port = fields.value(QStringLiteral("server_port"));
  const bool isPortNumber = !port.isEmpty() && port.size() <= 5
    && std::all_of(port.begin(), port.end(), [](QChar character) { return character >= QLatin1Char('0') && character <= QLatin1Char('9'); });
  server.port = isPortNumber ? port.toInt() : 0;
  if (server.port < 1 || server.port > 65535) {
    return QStringLiteral("%1's server_port '%2' is not a port from 1 to 65535").arg(server.name, port);
  }
  return QString();
}

bool isNameBefore(const CommunityServer& first, const CommunityServer& second)
{
  const int result = CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS,
    reinterpret_cast<LPCWCH>(first.name.utf16()), static_cast<int>(first.name.size()), reinterpret_cast<LPCWCH>(second.name.utf16()),
    static_cast<int>(second.name.size()), nullptr, nullptr, 0);
  if (result == 0) {
    qFatal("Windows could not compare two server names (error %lu)", GetLastError());
  }
  return result == CSTR_LESS_THAN;
}

}

const CommunityServerSource* communityServerSourceFor(const QString& game, const QString& variant)
{
  for (const CommunityServerSource& source : sources()) {
    if (source.game == game && source.variant == variant) {
      return &source;
    }
  }
  return nullptr;
}

CommunityServerList parseCommunityServers(const QByteArray& document, const QString& emulator)
{
  CommunityServerList list;
  QXmlStreamReader reader(document);
  if (!reader.readNextStartElement()) {
    list.documentProblem = reader.hasError() ? reader.errorString() : QStringLiteral("it has no elements");
    return list;
  }
  if (reader.name() != QLatin1String("ArrayOfServerItem")) {
    list.documentProblem = QStringLiteral("its top element is %1, not ArrayOfServerItem").arg(reader.name().toString());
    return list;
  }
  QList<CommunityServer> servers;
  QStringList problems;
  while (reader.readNextStartElement()) {
    if (reader.name() != QLatin1String("ServerItem")) {
      reader.skipCurrentElement();
      continue;
    }
    QMap<QString, QString> fields;
    while (reader.readNextStartElement()) {
      const QString field = reader.name().toString();
      fields.insert(field, reader.readElementText(QXmlStreamReader::IncludeChildElements).trimmed());
    }
    CommunityServer server;
    const QString problem = itemProblem(fields, server);
    if (!problem.isEmpty()) {
      problems.append(problem);
      continue;
    }
    if (fields.value(QStringLiteral("emu")).compare(emulator, Qt::CaseInsensitive) != 0) {
      continue;
    }
    if (std::any_of(servers.begin(), servers.end(), [&](const CommunityServer& other) { return isSameName(other.name, server.name); })) {
      problems.append(QStringLiteral("%1 is listed twice, ignoring case; only the first is used").arg(server.name));
      continue;
    }
    if (fields.contains(QStringLiteral("client_limit"))) {
      const QString limit = fields.value(QStringLiteral("client_limit"));
      bool isNumber = false;
      const int value = limit.toInt(&isNumber);
      if (isNumber && value >= 1 && limit == QString::number(value)) {
        server.clientLimit = value;
      } else {
        problems.append(QStringLiteral("%1's client_limit '%2' is not a whole number from 1 up; no limit is used").arg(server.name, limit));
      }
    }
    servers.append(server);
  }
  if (reader.hasError()) {
    list.documentProblem = QStringLiteral("line %1: %2").arg(reader.lineNumber()).arg(reader.errorString());
    return list;
  }
  std::sort(servers.begin(), servers.end(), isNameBefore);
  list.servers = servers;
  list.problems = problems;
  return list;
}

QString communityAccountProblem(const QString& account)
{
  if (account.isEmpty() || account.size() > accountNameLimit || !isSendable(account)) {
    return QStringLiteral("An account name is 1 to %1 printable characters without spaces.").arg(accountNameLimit);
  }
  return QString();
}

QString communityPasswordProblem(const QString& password)
{
  if (password.isEmpty() || password.size() > passwordLimit || !isSendable(password)) {
    return QStringLiteral("The game sends passwords of 1 to %1 printable characters without spaces.").arg(passwordLimit);
  }
  return QString();
}

QString communityAccountKey(const QString& account)
{
  return account.toLower();
}
