#pragma once

#include <QString>
#include <QStringList>
#include <optional>

// Logins Ammolite does not hold, kept in Windows Credential Manager for this Windows user: an attached game's, one entry
// per game edition and account name, and a museum game's community servers', one entry per server and account name.
// The password never leaves this computer.
class GameLoginStore {
public:
  GameLoginStore(const QString& game, const QString& variant);
  GameLoginStore(const QString& game, const QString& variant, const QString& server);

  QStringList usernames() const;
  void save(const QString& username, const QString& password) const;
  std::optional<QString> password(const QString& username) const;
  void remove(const QString& username) const;

private:
  QString targetFor(const QString& username) const;

  QString prefix;
};
