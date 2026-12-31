#include "sessionProfiles.h"

#include <QtTest>

namespace {

SessionProfile profileOf(const QString& name, const QList<SessionCopy>& copies)
{
  return SessionProfile{name, copies};
}

SessionCopy copyOf(const QString& server, const QString& account, const QString& character = QString())
{
  return SessionCopy{QStringLiteral("world9"), server, account, character};
}

}

class SessionProfilesTest : public QObject {
  Q_OBJECT

private slots:
  void profilesSurviveWritingAndReading()
  {
    QList<SessionProfile> written = {
      profileOf(QStringLiteral("Leveling crew"), {copyOf(QStringLiteral("Pyreal"), QString(), QStringLiteral("Roster Liss")),
        copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("tankmain"))}),
      profileOf(QStringLiteral("Empty"), {}),
    };
    written[0].copies[1].isTicked = true;
    QString problem;
    const std::optional<QList<SessionProfile>> read = readSessionProfiles(writeSessionProfiles(written), problem);
    QVERIFY2(read.has_value(), qPrintable(problem));
    QCOMPARE(read->size(), 2);
    QCOMPARE(read->at(0).name, QStringLiteral("Leveling crew"));
    QCOMPARE(read->at(0).copies.size(), 2);
    QCOMPARE(read->at(0).copies[0].gameID, QStringLiteral("world9"));
    QCOMPARE(read->at(0).copies[0].character, QStringLiteral("Roster Liss"));
    QCOMPARE(read->at(0).copies[1].server, QStringLiteral("Drunkenfell"));
    QCOMPARE(read->at(0).copies[1].account, QStringLiteral("tankmain"));
    QCOMPARE(read->at(0).copies[0].isTicked, false);
    QCOMPARE(read->at(0).copies[1].isTicked, true);
    QCOMPARE(read->at(1).copies.size(), 0);
  }

  void anEmptyDocumentHoldsNoProfiles()
  {
    QString problem;
    const std::optional<QList<SessionProfile>> read = readSessionProfiles(QByteArray(), problem);
    QVERIFY(read.has_value());
    QCOMPARE(read->size(), 0);
  }

  void aDocumentThatIsNotProfilesIsRefusedWithItsProblem()
  {
    QString problem;
    QVERIFY(!readSessionProfiles(QByteArray("{\"profiles\": 3}"), problem).has_value());
    QCOMPARE(problem, QStringLiteral("it is not an object with a profiles list"));
    QVERIFY(!readSessionProfiles(QByteArray("{\"profiles\":[{\"name\":\"A\",\"copies\":[{\"game\":\"world9\",\"server\":1}]}]}"), problem).has_value());
    QCOMPARE(problem, QStringLiteral("a copy in profile A: server is not text"));
    QVERIFY(!readSessionProfiles(QByteArray("{\"profiles\":[{\"name\":\"A\",\"copies\":[]},{\"name\":\"a\",\"copies\":[]}]}"), problem).has_value());
    QCOMPARE(problem, QStringLiteral("There is already a profile named A."));
  }

  void aProfileNeedsAUniqueNameAndCopiesWithAGameAndServer()
  {
    const QList<SessionProfile> others = {profileOf(QStringLiteral("Raid"), {})};
    QCOMPARE(sessionProfileProblem(profileOf(QStringLiteral(" Raid2"), {}), others), QStringLiteral("A profile needs a name with no spaces at either end."));
    QCOMPARE(sessionProfileProblem(profileOf(QStringLiteral("raid"), {}), others), QStringLiteral("There is already a profile named Raid."));
    QCOMPARE(sessionProfileProblem(profileOf(QStringLiteral("Farm"), {copyOf(QString(), QStringLiteral("a"))}), others),
      QStringLiteral("Every copy in Farm needs a game and a server."));
    QCOMPARE(sessionProfileProblem(profileOf(QStringLiteral("Farm"), {copyOf(QStringLiteral("Pyreal"), QString(), QStringLiteral("Bad\"Name"))}), others),
      QStringLiteral("A character name is up to 32 characters, with no quotes and no spaces at either end."));
    QCOMPARE(sessionProfileProblem(profileOf(QStringLiteral("Farm"), {copyOf(QStringLiteral("Pyreal"), QString(), QStringLiteral("Roster Liss"))}), others),
      QString());
  }

  void copiesAlreadyRunningAreNotStartedAgain()
  {
    const SessionProfile profile = profileOf(QStringLiteral("Crew"), {copyOf(QStringLiteral("Pyreal"), QString()),
      copyOf(QStringLiteral("Pyreal"), QString()), copyOf(QStringLiteral("Pyreal"), QString())});
    const SessionStartPlan plan = planSessionStart(profile, {false, true, false}, {{QStringLiteral("Pyreal"), 1}}, {}, {});
    QCOMPARE(plan.starting, QList<int>({0, 2}));
    QCOMPARE(plan.heldByLimit, QList<int>());
  }

  void aServersClientLimitHoldsBackWhatItHasNoRoomFor()
  {
    const SessionProfile profile = profileOf(QStringLiteral("Crew"), {copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("a")),
      copyOf(QStringLiteral("Pyreal"), QString()), copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("b")),
      copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("c"))});
    const QMap<QString, int> limits = {{QStringLiteral("Drunkenfell"), 3}};
    const SessionStartPlan plan = planSessionStart(profile, {false, false, false, false}, {{QStringLiteral("Drunkenfell"), 1}}, limits, {});
    QCOMPARE(plan.starting, QList<int>({0, 1, 2}));
    QCOMPARE(plan.heldByLimit, QList<int>({3}));
  }

  void anOverriddenLimitStartsEverything()
  {
    const SessionProfile profile = profileOf(QStringLiteral("Crew"), {copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("a")),
      copyOf(QStringLiteral("Drunkenfell"), QStringLiteral("b"))});
    const SessionStartPlan plan = planSessionStart(profile, {false, false}, {}, {{QStringLiteral("Drunkenfell"), 1}},
      {QStringLiteral("Drunkenfell")});
    QCOMPARE(plan.starting, QList<int>({0, 1}));
    QCOMPARE(plan.heldByLimit, QList<int>());
  }

  void aSingleCopyGameIsOverrunByASecondCopyStartingOrAlreadyRunning()
  {
    const SessionProfile profile = profileOf(QStringLiteral("Crew"), {copyOf(QStringLiteral("Pyreal"), QString()),
      SessionCopy{QStringLiteral("world4"), QStringLiteral("Impervium"), QString(), QString()},
      SessionCopy{QStringLiteral("world4"), QStringLiteral("Impervium"), QString(), QString()}});
    const QStringList singleCopyGames = {QStringLiteral("world9")};
    QCOMPARE(gamesOverOneCopy(profile, SessionStartPlan{{0, 1, 2}, {}}, {}, singleCopyGames), QStringList());
    QCOMPARE(gamesOverOneCopy(profile, SessionStartPlan{{0, 1, 2}, {}}, {{QStringLiteral("world9"), 1}}, singleCopyGames),
      QStringList({QStringLiteral("world9")}));
    QCOMPARE(gamesOverOneCopy(profile, SessionStartPlan{{1, 2}, {}}, {{QStringLiteral("world9"), 1}}, singleCopyGames), QStringList());
    QCOMPARE(gamesOverOneCopy(profile, SessionStartPlan{{0, 1, 2}, {}}, {}, {QStringLiteral("world9"), QStringLiteral("world4")}),
      QStringList({QStringLiteral("world4")}));
  }

  void aRunningGamesServerComesFromAnkhsNameAndThenTheSignInServer()
  {
    QCOMPARE(serverOfProcess({{QStringLiteral("ankhServerName"), QStringLiteral("Pyreal")}}), QStringLiteral("Pyreal"));
    QCOMPARE(serverOfProcess({{QStringLiteral("ankhPluginsSignInServer"), QStringLiteral("Coldeve")}}), QStringLiteral("Coldeve"));
    QCOMPARE(serverOfProcess({{QStringLiteral("ankhServerName"), QStringLiteral("Coldeve")},
      {QStringLiteral("ankhPluginsSignInServer"), QStringLiteral("Drunkenfell")}}), QStringLiteral("Coldeve"));
    QCOMPARE(serverOfProcess({}), QString());
  }

  void onlyAsheronsCallEntersTheWorldAsANamedCharacter()
  {
    QVERIFY(takesCharacter(QStringLiteral("Asheron's Call"), QStringLiteral("endOfRetail")));
    QVERIFY(!takesCharacter(QStringLiteral("City of Heroes"), QStringLiteral("issue24")));
    QCOMPARE(characterArguments(QStringLiteral("Asheron's Call"), QStringLiteral("endOfRetail"), QStringLiteral("Roster Liss")),
      QStringList({QStringLiteral("-character"), QStringLiteral("Roster Liss")}));
    QCOMPARE(characterArguments(QStringLiteral("City of Heroes"), QStringLiteral("issue24"), QString()), QStringList());
  }
};

QTEST_GUILESS_MAIN(SessionProfilesTest)
#include "sessionProfilesTest.moc"
