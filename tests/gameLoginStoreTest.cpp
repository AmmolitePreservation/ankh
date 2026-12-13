#include "gameLoginStore.h"

#include <QUuid>
#include <QtTest>

#define NOMINMAX
#include <windows.h>
#include <wincred.h>

class GameLoginStoreTest : public QObject {
  Q_OBJECT

private slots:
  void init()
  {
    game = QStringLiteral("AnkhTest %1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  }

  void cleanup()
  {
    const GameLoginStore store(game, QStringLiteral("live"));
    for (const QString& name : store.usernames()) {
      store.remove(name);
    }
  }

  void loginsAreListedSortedReadBackReplacedAndRemovedPerEdition()
  {
    const GameLoginStore store(game, QStringLiteral("live"));
    const GameLoginStore otherEdition(game, QStringLiteral("classic"));
    QVERIFY(store.usernames().isEmpty());
    store.save(QStringLiteral("zed"), QStringLiteral("first"));
    store.save(QStringLiteral("Alpha"), QStringLiteral("a/b*c%d"));
    otherEdition.save(QStringLiteral("elsewhere"), QStringLiteral("x"));
    QCOMPARE(store.usernames(), (QStringList{QStringLiteral("Alpha"), QStringLiteral("zed")}));
    QCOMPARE(store.password(QStringLiteral("Alpha")), std::optional<QString>(QStringLiteral("a/b*c%d")));
    QCOMPARE(store.password(QStringLiteral("zed")), std::optional<QString>(QStringLiteral("first")));
    QVERIFY(!store.password(QStringLiteral("nobody")).has_value());
    store.save(QStringLiteral("zed"), QStringLiteral("second"));
    QCOMPARE(store.password(QStringLiteral("zed")), std::optional<QString>(QStringLiteral("second")));
    QCOMPARE(store.usernames().size(), 2);
    store.remove(QStringLiteral("zed"));
    store.remove(QStringLiteral("zed"));
    QCOMPARE(store.usernames(), QStringList{QStringLiteral("Alpha")});
    QCOMPARE(otherEdition.usernames(), QStringList{QStringLiteral("elsewhere")});
    otherEdition.remove(QStringLiteral("elsewhere"));
  }

  void aServersLoginsLiveUnderTheTargetTheGameReads()
  {
    const GameLoginStore server(game, QStringLiteral("live"), QStringLiteral("Odd/Server*1%"));
    const GameLoginStore otherServer(game, QStringLiteral("live"), QStringLiteral("Second"));
    server.save(QStringLiteral("acct"), QStringLiteral("p@ss"));
    otherServer.save(QStringLiteral("someone"), QStringLiteral("x"));
    const std::wstring target = (QStringLiteral("Ankh/AmmolitePreservation/gameLogin/") + game
      + QStringLiteral("/live/Odd%2FServer%2A1%25/acct")).toStdWString();
    PCREDENTIALW credential = nullptr;
    QVERIFY(CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential));
    QCOMPARE(QString::fromWCharArray(credential->UserName), QStringLiteral("acct"));
    QCOMPARE(QByteArray(reinterpret_cast<const char*>(credential->CredentialBlob), static_cast<int>(credential->CredentialBlobSize)),
      QByteArray("p@ss"));
    CredFree(credential);
    QCOMPARE(server.usernames(), QStringList{QStringLiteral("acct")});
    QCOMPARE(otherServer.usernames(), QStringList{QStringLiteral("someone")});
    server.remove(QStringLiteral("acct"));
    otherServer.remove(QStringLiteral("someone"));
    QVERIFY(server.usernames().isEmpty());
  }

  void aNameWithSlashesOrStarsStaysItself()
  {
    const GameLoginStore store(game, QStringLiteral("live"));
    store.save(QStringLiteral("odd/na*me"), QStringLiteral("pw"));
    QCOMPARE(store.usernames(), QStringList{QStringLiteral("odd/na*me")});
    QCOMPARE(store.password(QStringLiteral("odd/na*me")), std::optional<QString>(QStringLiteral("pw")));
  }

private:
  QString game;
};

QTEST_GUILESS_MAIN(GameLoginStoreTest)
#include "gameLoginStoreTest.moc"
