#include "communityServerFeed.h"

#include <QFile>
#include <QNetworkAccessManager>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

namespace {

CommunityServerSource sourceAt(const QString& path)
{
  return { QStringLiteral("Asheron's Call"), QStringLiteral("endOfRetail"), QUrl::fromLocalFile(path), QStringLiteral("feedTest.xml"),
    QStringLiteral("ACE") };
}

void writeFile(const QString& path, const QByteArray& bytes)
{
  QFile file(path);
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(bytes);
}

}

class CommunityServerFeedTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase()
  {
    QStandardPaths::setTestModeEnabled(true);
  }

  void init()
  {
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/communityServers/feedTest.xml"));
  }

  void aGoodListIsKeptAndABadOneLeavesItAndSaysWhy()
  {
    QTemporaryDir folder;
    const QString listPath = folder.filePath(QStringLiteral("Servers.xml"));
    QFile fixture(QStringLiteral(ANKH_FIXTURE_DIR "/acServers.xml"));
    QVERIFY(fixture.open(QIODevice::ReadOnly));
    const QByteArray good = fixture.readAll();
    writeFile(listPath, good);
    QNetworkAccessManager network;
    CommunityServerFeed feed(&network);
    const CommunityServerSource source = sourceAt(listPath);
    QVERIFY(feed.isStale(source));
    QSignalSpy changed(&feed, &CommunityServerFeed::changed);
    feed.refresh(source);
    QVERIFY(changed.wait(10000));
    QCOMPARE(feed.lastProblem(source), QString());
    QCOMPARE(feed.document(source), good);
    QVERIFY(!feed.isStale(source));

    writeFile(listPath, "<html>Not found</html>");
    feed.refresh(source);
    QVERIFY(changed.wait(10000));
    QCOMPARE(feed.lastProblem(source), QStringLiteral("it is not a server list (its top element is html, not ArrayOfServerItem)"));
    QCOMPARE(feed.document(source), good);
  }

  void aFailedFetchDoesNotRetryOnItsOwnRightAway()
  {
    QTemporaryDir folder;
    QNetworkAccessManager network;
    CommunityServerFeed feed(&network);
    const CommunityServerSource source = sourceAt(folder.filePath(QStringLiteral("missing.xml")));
    QVERIFY(feed.isStale(source));
    QSignalSpy changed(&feed, &CommunityServerFeed::changed);
    feed.refresh(source);
    QVERIFY(changed.wait(10000));
    QVERIFY(!feed.lastProblem(source).isEmpty());
    QVERIFY(feed.document(source).isEmpty());
    QVERIFY(!feed.isStale(source));
  }

  void aListWithNoServersForTheGameIsRefused()
  {
    QTemporaryDir folder;
    const QString listPath = folder.filePath(QStringLiteral("Servers.xml"));
    writeFile(listPath, "<ArrayOfServerItem><ServerItem><name>Other</name><emu>GDLE</emu><server_host>o.example</server_host>"
      "<server_port>9000</server_port></ServerItem></ArrayOfServerItem>");
    QNetworkAccessManager network;
    CommunityServerFeed feed(&network);
    const CommunityServerSource source = sourceAt(listPath);
    QSignalSpy changed(&feed, &CommunityServerFeed::changed);
    feed.refresh(source);
    QVERIFY(changed.wait(10000));
    QCOMPARE(feed.lastProblem(source), QStringLiteral("it lists no ACE servers"));
    QVERIFY(feed.document(source).isEmpty());
  }
};

QTEST_GUILESS_MAIN(CommunityServerFeedTest)
#include "communityServerFeedTest.moc"
