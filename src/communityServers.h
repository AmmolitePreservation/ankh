#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <optional>

// Where a game's community lists its servers, and the rules of the game's own sign-in that Ankh's saved logins for those
// servers must keep, since the game's login plugin reads the same Credential Manager entries.
struct CommunityServerSource {
  QString game;
  QString variant;
  QUrl listUrl;
  // The list's file in the game's ankh-plugins folder, which the game's login plugin reads.
  QString fileName;
  // Only servers running this emulator take the game's sign-in.
  QString emulator;
};

struct CommunityServer {
  QString name;
  QString host;
  int port = 0;
  QString type;
  QString status;
  QString description;
  QString websiteUrl;
  QString discordUrl;
  // The most copies of the game one player may run on the server at once, when the list states it in a client_limit
  // element; the community's format has no such field yet, so a server without one has no limit in Ankh.
  std::optional<int> clientLimit;
};

struct CommunityServerList {
  // Empty when the document is a server list; what is wrong with it otherwise, and then nothing else is filled.
  QString documentProblem;
  QList<CommunityServer> servers;
  // Entries the game could not use, each skipped.
  QStringList problems;
};

const CommunityServerSource* communityServerSourceFor(const QString& game, const QString& variant);
// A Servers.xml document read the way the game's login plugin reads it: entries it cannot use are skipped and named,
// other emulators' servers are left out, the first of two names that differ only in case is kept, sorted by name.
CommunityServerList parseCommunityServers(const QByteArray& document, const QString& emulator);
// Why the game cannot send this account name or password, or an empty string.
QString communityAccountProblem(const QString& account);
QString communityPasswordProblem(const QString& password);
// The account name as the game signs in with it and keeps it in the shared store.
QString communityAccountKey(const QString& account);
