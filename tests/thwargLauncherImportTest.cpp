#include "thwargLauncherImport.h"

#include <QTest>

class ThwargLauncherImportTest : public QObject {
  Q_OBJECT

private slots:
  void takesTickedCopiesWithTheirLogins()
  {
    const QByteArray accounts = "# Name=xxx,Password=xxx\nVersion=2\nName=Mule1,Password=a^cb^ec,Alias=x\nName=Mule2,Password=\n";
    const QByteArray profile = R"({"Name":"Runs","AccountStates":[{"AccountName":"Mule1","Active":true},{"AccountName":"Mule3","Active":false}],
      "CharacterSettings":[
        {"AccountName":"Mule1","ServerName":"levistras","Active":true,"ChosenCharacter":"Ansel"},
        {"AccountName":"Mule1","ServerName":"Coldeve","Active":true,"ChosenCharacter":"None"},
        {"AccountName":"Mule1","ServerName":"Gone","Active":true,"ChosenCharacter":"None"},
        {"AccountName":"Mule1","ServerName":"Coldeve","Active":false,"ChosenCharacter":"Edda"},
        {"AccountName":"Mule3","ServerName":"Coldeve","Active":true,"ChosenCharacter":"Edda"},
        {"AccountName":"Mule2","ServerName":"Coldeve","Active":true,"ChosenCharacter":"None"}]})";
    const ThwargLauncherImport taken = readThwargLauncher(accounts, {{"Runs", profile}, {"Broken", "{"}}, "ac", {"Levistras", "Coldeve"});
    QCOMPARE(taken.profiles.size(), 1);
    QCOMPARE(taken.profiles[0].copies.size(), 2);
    QCOMPARE(taken.profiles[0].copies[0].server, QString("Levistras"));
    QCOMPARE(taken.profiles[0].copies[0].account, QString("mule1"));
    QCOMPARE(taken.profiles[0].copies[0].character, QString("Ansel"));
    QCOMPARE(taken.profiles[0].copies[1].character, QString());
    QCOMPARE(taken.logins.size(), 2);
    QCOMPARE(taken.logins[0].password, QString("a,b=c"));
    QCOMPARE(taken.notes.size(), 3);
  }

  void takingOverAgainUpdatesInsteadOfAdding()
  {
    SessionProfile kept{"runs", {SessionCopy{"ac", "Coldeve", "mule1", "Edda"}}};
    kept.isKeptRunning = true;
    const SessionProfile own{"Mine", {SessionCopy{"ac", "Coldeve", "mule9", QString()}}};
    const SessionProfile taken{"Runs", {SessionCopy{"ac", "Coldeve", "mule1", "Edda"}, SessionCopy{"ac", "Coldeve", "mule2", QString()}}};
    const QList<SessionProfile> merged = withTakenProfiles({kept, own}, {taken});
    QCOMPARE(merged.size(), 2);
    QCOMPARE(merged[0].copies.size(), 2);
    QVERIFY(merged[0].isKeptRunning);
    QCOMPARE(merged[1].copies[0].account, QString("mule9"));
  }
};

QTEST_GUILESS_MAIN(ThwargLauncherImportTest)
#include "thwargLauncherImportTest.moc"
