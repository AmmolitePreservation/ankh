#pragma once

#include "sessionProfiles.h"

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

// What a player of Asheron's Call who comes from ThwargLauncher brings along: the profiles, as Ankh's session profiles, and
// the logins their copies sign in with. ThwargLauncher keeps one password per account for every server.
struct ThwargLauncherImport {
  struct Login {
    QString server;
    QString account;
    QString password;
  };
  QList<SessionProfile> profiles;
  QList<Login> logins;
  // What could not be taken over, a sentence each. None holds a password.
  QStringList notes;
};

// Its folder for this Windows user, whether or not it is there.
QString thwargLauncherFolder();
// Accounts.txt, the files of its Profiles folder by profile name, the game in Ankh's library, and the servers Ankh knows
// for it.
ThwargLauncherImport readThwargLauncher(const QByteArray& accounts, const QMap<QString, QByteArray>& profiles, const QString& gameID,
  const QStringList& servers);
// The player's profiles with those taken over: a profile of the same name gets the copies and keeps what else the player set
// for it, so taking them over again brings them up to date, and the others stay.
QList<SessionProfile> withTakenProfiles(const QList<SessionProfile>& profiles, const QList<SessionProfile>& taken);
