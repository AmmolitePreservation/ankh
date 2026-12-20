#include "communityServers.h"

#include <QFile>
#include <QtTest>

namespace {

QByteArray listOf(const QByteArray& items)
{
  return QByteArray("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<ArrayOfServerItem>\n") + items + QByteArray("</ArrayOfServerItem>\n");
}

QByteArray item(const QByteArray& name, const QByteArray& host, const QByteArray& port, const QByteArray& emu = "ACE")
{
  return "<ServerItem><id>x</id><name>" + name + "</name><description>d</description><emu>" + emu + "</emu><server_host>" + host
    + "</server_host><server_port>" + port + "</server_port><type>PvE</type><status>Stable</status></ServerItem>\n";
}

QStringList namesOf(const CommunityServerList& list)
{
  QStringList names;
  for (const CommunityServer& server : list.servers) {
    names.append(server.name);
  }
  return names;
}

}

class CommunityServersTest : public QObject {
  Q_OBJECT

private slots:
  void aClientLimitIsReadWhenTheListStatesOneAndABadOneIsNamed()
  {
    QByteArray limited = item("Limited", "limited.example.com", "9000");
    limited.replace("</status>", "</status><client_limit>3</client_limit>");
    QByteArray broken = item("Broken", "broken.example.com", "9000");
    broken.replace("</status>", "</status><client_limit>three</client_limit>");
    const CommunityServerList list = parseCommunityServers(listOf(limited + broken + item("Plain", "plain.example.com", "9000")), QStringLiteral("ACE"));
    QCOMPARE(namesOf(list), QStringList({QStringLiteral("Broken"), QStringLiteral("Limited"), QStringLiteral("Plain")}));
    QCOMPARE(list.servers[1].clientLimit, std::optional<int>(3));
    QCOMPARE(list.servers[0].clientLimit, std::optional<int>());
    QCOMPARE(list.servers[2].clientLimit, std::optional<int>());
    QCOMPARE(list.problems, QStringList({QStringLiteral("Broken's client_limit 'three' is not a whole number from 1 up; no limit is used")}));
  }

  void asheronsCallHasTheCommunityListAndOthersNone()
  {
    const CommunityServerSource* source = communityServerSourceFor(QStringLiteral("Asheron's Call"), QStringLiteral("endOfRetail"));
    QVERIFY(source != nullptr);
    QCOMPARE(source->fileName, QStringLiteral("acServers.xml"));
    QCOMPARE(source->emulator, QStringLiteral("ACE"));
    QCOMPARE(source->listUrl, QUrl(QStringLiteral("https://raw.githubusercontent.com/acresources/serverslist/master/Servers.xml")));
    QVERIFY(communityServerSourceFor(QStringLiteral("EverQuest"), QStringLiteral("pop")) == nullptr);
  }

  void thePublishedListReadsWithEveryAceServerAndNoProblems()
  {
    QFile file(QStringLiteral(ANKH_FIXTURE_DIR "/acServers.xml"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray document = file.readAll();
    const CommunityServerList list = parseCommunityServers(document, QStringLiteral("ACE"));
    QCOMPARE(list.documentProblem, QString());
    QCOMPARE(list.problems, QStringList());
    QCOMPARE(list.servers.size(), document.count("<emu>ACE</emu>"));
    const auto drunkenfell = std::find_if(list.servers.begin(), list.servers.end(),
      [](const CommunityServer& server) { return server.name == QStringLiteral("Drunkenfell"); });
    QVERIFY(drunkenfell != list.servers.end());
    QCOMPARE(drunkenfell->host, QStringLiteral("df.drunkenfell.com"));
    QCOMPARE(drunkenfell->port, 9000);
  }

  void otherEmulatorsAreLeftOutAndNamesSortWithNumbersAsNumbers()
  {
    const CommunityServerList list = parseCommunityServers(listOf(item("Zeta", "z.example", "9000") + item("Gdle One", "g.example", "9000", "GDLE")
      + item("Server 10", "a.example", "9000") + item("server 9", "b.example", "9000") + item("Alpha", "c.example", "9000")),
      QStringLiteral("ACE"));
    QCOMPARE(list.documentProblem, QString());
    QCOMPARE(namesOf(list), (QStringList{QStringLiteral("Alpha"), QStringLiteral("server 9"), QStringLiteral("Server 10"), QStringLiteral("Zeta")}));
  }

  void entriesTheGameCannotUseAreSkippedAndNamed()
  {
    const CommunityServerList list = parseCommunityServers(listOf(item("Good", "good.example", "9000")
      + item("Snow&#x2603;", "s.example", "9000") + item("HostPort", "h.example:9001", "9000") + item("Zero", "z.example", "0")
      + item("TooBig", "t.example", "70000") + item("good", "dup.example", "9000") + item("NoHost", "", "9000")),
      QStringLiteral("ACE"));
    QCOMPARE(namesOf(list), QStringList{QStringLiteral("Good")});
    QCOMPARE(list.problems, (QStringList{
      QStringLiteral("a server's name has characters outside Windows-1252"),
      QStringLiteral("HostPort's server_host 'h.example:9001' is not a host name or address"),
      QStringLiteral("Zero's server_port '0' is not a port from 1 to 65535"),
      QStringLiteral("TooBig's server_port '70000' is not a port from 1 to 65535"),
      QStringLiteral("good is listed twice, ignoring case; only the first is used"),
      QStringLiteral("NoHost's server_host '' is not a host name or address"),
    }));
  }

  void aDocumentThatIsNotAServerListSaysWhy()
  {
    QCOMPARE(parseCommunityServers("<html><body>Not found</body></html>", QStringLiteral("ACE")).documentProblem,
      QStringLiteral("its top element is html, not ArrayOfServerItem"));
    const CommunityServerList broken = parseCommunityServers("<ArrayOfServerItem><ServerItem><name>A</name>", QStringLiteral("ACE"));
    QVERIFY(!broken.documentProblem.isEmpty());
    QVERIFY(broken.servers.isEmpty());
    QVERIFY(!parseCommunityServers(QByteArray(), QStringLiteral("ACE")).documentProblem.isEmpty());
  }

  void accountsAndPasswordsFollowTheGamesOwnSignIn()
  {
    QCOMPARE(communityAccountProblem(QStringLiteral("Player01")), QString());
    QVERIFY(!communityAccountProblem(QString()).isEmpty());
    QVERIFY(!communityAccountProblem(QStringLiteral("has space")).isEmpty());
    QVERIFY(!communityAccountProblem(QString(33, QLatin1Char('a'))).isEmpty());
    QCOMPARE(communityAccountProblem(QString(32, QLatin1Char('a'))), QString());
    QCOMPARE(communityPasswordProblem(QString(128, QLatin1Char('p'))), QString());
    QVERIFY(!communityPasswordProblem(QString(129, QLatin1Char('p'))).isEmpty());
    QVERIFY(!communityPasswordProblem(QStringLiteral("pass word")).isEmpty());
    QVERIFY(!communityPasswordProblem(QStringLiteral("päss")).isEmpty());
    QCOMPARE(communityAccountKey(QStringLiteral("MixedCase")), QStringLiteral("mixedcase"));
  }
};

QTEST_GUILESS_MAIN(CommunityServersTest)
#include "communityServersTest.moc"
