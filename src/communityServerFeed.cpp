#include "communityServerFeed.h"

#include "fatal.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>

namespace {

const qint64 refreshSeconds = 6 * 60 * 60;
const qint64 retrySeconds = 10 * 60;
const qint64 listSizeLimit = 4 * 1024 * 1024;

}

CommunityServerFeed::CommunityServerFeed(QNetworkAccessManager* network, QObject* parent)
  : QObject(parent), network(network)
{
}

QString CommunityServerFeed::cachePath(const CommunityServerSource& source) const
{
  return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("communityServers/") + source.fileName);
}

QByteArray CommunityServerFeed::document(const CommunityServerSource& source) const
{
  QFile file(cachePath(source));
  if (!file.exists()) {
    return {};
  }
  if (!file.open(QIODevice::ReadOnly)) {
    fatal(QStringLiteral("Ankh could not read its copy of the community server list at %1 (%2).")
      .arg(QDir::toNativeSeparators(file.fileName()), file.errorString()));
  }
  return file.readAll();
}

QDateTime CommunityServerFeed::fetchedAt(const CommunityServerSource& source) const
{
  const QFileInfo info(cachePath(source));
  return info.exists() ? info.lastModified() : QDateTime();
}

QString CommunityServerFeed::lastProblem(const CommunityServerSource& source) const
{
  return problems.value(source.fileName);
}

bool CommunityServerFeed::isFetching(const CommunityServerSource& source) const
{
  return fetching.contains(source.fileName);
}

bool CommunityServerFeed::isStale(const CommunityServerSource& source) const
{
  const QDateTime now = QDateTime::currentDateTime();
  const QDateTime failed = failedAt.value(source.fileName);
  if (failed.isValid() && failed.secsTo(now) < retrySeconds) {
    return false;
  }
  const QDateTime fetched = fetchedAt(source);
  return !fetched.isValid() || fetched.secsTo(now) > refreshSeconds;
}

void CommunityServerFeed::refresh(const CommunityServerSource& source)
{
  if (fetching.contains(source.fileName)) {
    return;
  }
  fetching.insert(source.fileName);
  QNetworkRequest request(source.listUrl);
  request.setTransferTimeout(30000);
  QNetworkReply* reply = network->get(request);
  const CommunityServerSource kept = source;
  connect(reply, &QNetworkReply::finished, this, [this, reply, kept] {
    reply->deleteLater();
    fetching.remove(kept.fileName);
    QString problem;
    const QByteArray body = reply->read(listSizeLimit + 1);
    if (reply->error() != QNetworkReply::NoError) {
      problem = reply->errorString();
    } else if (body.size() > listSizeLimit) {
      problem = QStringLiteral("the list is larger than 4 MB");
    } else {
      const CommunityServerList list = parseCommunityServers(body, kept.emulator);
      if (!list.documentProblem.isEmpty()) {
        problem = QStringLiteral("it is not a server list (%1)").arg(list.documentProblem);
      } else if (list.servers.isEmpty()) {
        problem = QStringLiteral("it lists no %1 servers").arg(kept.emulator);
      } else {
        const QString path = cachePath(kept);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(body) != body.size() || !file.commit()) {
          problem = QStringLiteral("it could not be saved to %1 (%2)").arg(QDir::toNativeSeparators(path), file.errorString());
        }
      }
    }
    if (problem.isEmpty()) {
      problems.remove(kept.fileName);
      failedAt.remove(kept.fileName);
    } else {
      problems.insert(kept.fileName, problem);
      failedAt.insert(kept.fileName, QDateTime::currentDateTime());
    }
    emit changed(kept.fileName);
  });
}
