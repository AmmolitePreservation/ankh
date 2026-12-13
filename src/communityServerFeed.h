#pragma once

#include "communityServers.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QSet>

class QNetworkAccessManager;

// Each community's server list, fetched from where the community publishes it, kept on this computer as the last copy
// that read as a server list with servers the game can use. A refresh that fails leaves that copy and says why.
class CommunityServerFeed : public QObject {
  Q_OBJECT

public:
  CommunityServerFeed(QNetworkAccessManager* network, QObject* parent = nullptr);

  QByteArray document(const CommunityServerSource& source) const;
  QDateTime fetchedAt(const CommunityServerSource& source) const;
  QString lastProblem(const CommunityServerSource& source) const;
  bool isFetching(const CommunityServerSource& source) const;
  // Due for an automatic refresh: no copy or an old one, and no failed refresh in the last few minutes. A player's own
  // refresh does not wait.
  bool isStale(const CommunityServerSource& source) const;
  void refresh(const CommunityServerSource& source);

signals:
  void changed(const QString& fileName);

private:
  QString cachePath(const CommunityServerSource& source) const;

  QNetworkAccessManager* network;
  QHash<QString, QString> problems;
  QHash<QString, QDateTime> failedAt;
  QSet<QString> fetching;
};
