#include "gamePage.h"

#include <QLabel>
#include <QLayout>
#include <QtTest>

namespace {

Game installedGame()
{
  Game game;
  game.id = QStringLiteral("1");
  game.title = QStringLiteral("Alpha");
  game.edition = QStringLiteral("Alpha Era");
  game.worldName = QStringLiteral("Alpha Realm");
  game.isInstalled = true;
  game.executable = QStringLiteral("Alpha.exe");
  return game;
}

QStringList labelTexts(const QWidget* parent)
{
  QStringList texts;
  for (const QLabel* label : parent->findChildren<QLabel*>()) {
    texts.append(label->text());
  }
  return texts;
}

// The bottom bar's labels are placed by its layouts, while the page stays their parent.
void collectLayoutLabels(QLayout* layout, QStringList& texts)
{
  for (int index = 0; index < layout->count(); index++) {
    QLayoutItem* item = layout->itemAt(index);
    if (const QLabel* label = qobject_cast<const QLabel*>(item->widget())) {
      texts.append(label->text());
    } else if (item->layout() != nullptr) {
      collectLayoutLabels(item->layout(), texts);
    }
  }
}

QStringList bottomBarTexts(const GamePage& page)
{
  const QWidget* bottomBar = page.findChild<QWidget*>(QStringLiteral("bottomBar"));
  if (bottomBar == nullptr || bottomBar->layout() == nullptr) {
    qFatal("The game page has no bottom bar with a layout");
  }
  QStringList texts;
  collectLayoutLabels(bottomBar->layout(), texts);
  return texts;
}

}

class GamePageTest : public QObject {
  Q_OBJECT

private slots:
  void anInstalledGamesNoteIsOnTheStatusLineAndTheInstallKeepsItsState()
  {
    GamePage page;
    page.showGame(installedGame());
    const QString note = QStringLiteral("Could not replace ankh-plugins/multibox.dll (is the game running?); the change is incomplete.");
    page.setInstalled(note, QString());
    QVERIFY(bottomBarTexts(page).contains(note));
    QCOMPARE(labelTexts(&page).count(note), 1);
    QVERIFY(labelTexts(&page).contains(QStringLiteral("Up to date")));
  }

  void anInstallProblemReplacesUpToDateAndTheNoteStaysOnTheStatusLine()
  {
    GamePage page;
    page.showGame(installedGame());
    const QString note = QStringLiteral("Started Alpha on Alpha Realm.");
    const QString problem = QStringLiteral("No client is published for Alpha Alpha Era any more.");
    page.setInstalled(note, problem);
    QVERIFY(bottomBarTexts(page).contains(note));
    QVERIFY(!bottomBarTexts(page).contains(problem));
    QCOMPARE(labelTexts(&page).count(problem), 1);
    QVERIFY(!labelTexts(&page).contains(QStringLiteral("Up to date")));
  }

  void anInstalledGameWithNoNoteShowsItsRealmOnTheStatusLine()
  {
    GamePage page;
    Game game = installedGame();
    page.showGame(game);
    page.setInstalled(QString(), QString());
    QVERIFY(bottomBarTexts(page).contains(game.worldName));
  }
};

QTEST_MAIN(GamePageTest)
#include "gamePageTest.moc"
