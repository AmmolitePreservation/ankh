#include "sessionsPage.h"

#include <QCheckBox>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QTableWidget>
#include <QStyleOptionViewItem>
#include <QTextLayout>
#include <QtTest>

namespace {

SessionGameChoice asheronsCall()
{
  return SessionGameChoice{QStringLiteral("world9"), QStringLiteral("Asheron's Call (Pyreal)"), QStringLiteral("Asheron's Call"), true,
    {SessionServerChoice{QStringLiteral("Pyreal"), true, {QString()}, std::nullopt},
      SessionServerChoice{QStringLiteral("Coldeve"), false, {QStringLiteral("tank")}, 2}}};
}

QList<QCheckBox*> limitBoxes(const SessionsPage& page)
{
  QList<QCheckBox*> boxes = page.findChildren<QCheckBox*>();
  boxes.removeIf([](const QCheckBox* box) { return !box->text().startsWith(QStringLiteral("Let me start more copies")); });
  return boxes;
}

QLabel* labelStartingWith(const QWidget& page, const QString& start)
{
  for (QLabel* label : page.findChildren<QLabel*>()) {
    if (label->text().startsWith(start)) {
      return label;
    }
  }
  return nullptr;
}

}

class SessionsPageTest : public QObject {
  Q_OBJECT

private slots:
  void theGameColumnNamesTheServerEachCopyGoesTo()
  {
    SessionsPage page;
    page.setChoices({asheronsCall()});
    page.setProfiles({SessionProfile{QStringLiteral("Crew"), {SessionCopy{QStringLiteral("world9"), QStringLiteral("Pyreal"), QString(), QString()},
      SessionCopy{QStringLiteral("world9"), QStringLiteral("Coldeve"), QStringLiteral("tank"), QStringLiteral("Brakk")},
      SessionCopy{QStringLiteral("world4"), QStringLiteral("Impervium"), QString(), QString()}}}}, QStringLiteral("Crew"));
    auto* table = page.findChild<QTableWidget*>();
    QVERIFY(table != nullptr);
    QCOMPARE(table->rowCount(), 3);
    QCOMPARE(table->item(0, 0)->text(), QStringLiteral("Asheron's Call (Pyreal)"));
    QCOMPARE(table->item(1, 0)->text(), QStringLiteral("Asheron's Call (Coldeve)"));
    QCOMPARE(table->item(2, 0)->text(), QStringLiteral("world4 (not installed)"));
  }

  void everyCellShowsItsWholeTextAtTheLongestNames()
  {
    SessionsPage page;
    page.resize(640, 600);
    page.setChoices({asheronsCall()});
    const QString login = QStringLiteral("claudetestuserwiththirtytwolettr");
    const QString character = QStringLiteral("Brakk Ironhide the Unyielding Iv");
    QCOMPARE(login.size(), 32);
    QCOMPARE(character.size(), 32);
    page.setProfiles({SessionProfile{QStringLiteral("Crew"), {SessionCopy{QStringLiteral("world9"), QStringLiteral("Coldeve"), login, character},
      SessionCopy{QStringLiteral("world9"), QStringLiteral("Pyreal"), QString(), QString()}}}}, QStringLiteral("Crew"));
    page.setCopyStatuses({QStringLiteral("Ended: it did not close, so Ankh ended it"), QStringLiteral("Held back: Coldeve allows 2 at once")});
    page.show();
    QVERIFY(QTest::qWaitForWindowExposed(&page));
    auto* table = page.findChild<QTableWidget*>();
    QVERIFY(table != nullptr);
    QStyleOptionViewItem option;
    option.font = table->font();
    const int lineHeight = QFontMetrics(table->font()).height();
    for (int row = 0; row < table->rowCount(); row++) {
      for (int column = 0; column < table->columnCount(); column++) {
        QTextLayout layout(table->item(row, column)->text(), table->font());
        QTextOption wrapping;
        wrapping.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(wrapping);
        layout.beginLayout();
        qreal needed = 0;
        for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
          line.setLineWidth(table->columnWidth(column) - 12);
          needed += line.height();
        }
        layout.endLayout();
        QVERIFY2(table->rowHeight(row) >= needed + 12, qPrintable(QStringLiteral("row %1 column %2: %3 of %4 pixels")
          .arg(row).arg(column).arg(table->rowHeight(row)).arg(needed + 12)));
        QCOMPARE(table->item(row, column)->toolTip(), table->item(row, column)->text());
      }
    }
    QCOMPARE(table->item(0, 2)->text(), login);
    QVERIFY(QFontMetrics(table->font()).horizontalAdvance(login) > table->columnWidth(2));
    QVERIFY(table->itemDelegate()->sizeHint(option, table->model()->index(0, 2)).height() > 2 * lineHeight);
  }

  void tickedCopiesAreCountedToldAndKept()
  {
    SessionsPage page;
    page.setChoices({asheronsCall()});
    page.setProfiles({SessionProfile{QStringLiteral("Crew"), {SessionCopy{QStringLiteral("world9"), QStringLiteral("Pyreal"), QString(), QString()},
      SessionCopy{QStringLiteral("world9"), QStringLiteral("Coldeve"), QStringLiteral("tank"), QStringLiteral("Brakk")}}}}, QStringLiteral("Crew"));
    QPushButton* startTicked = nullptr;
    for (QPushButton* button : page.findChildren<QPushButton*>()) {
      if (button->text() == QStringLiteral("Start ticked")) {
        startTicked = button;
      }
    }
    QVERIFY(startTicked != nullptr);
    QVERIFY(!startTicked->isEnabled());
    QSignalSpy ticks(&page, &SessionsPage::copyTicked);
    QSignalSpy starts(&page, &SessionsPage::startRequested);
    auto* table = page.findChild<QTableWidget*>();
    page.show();
    QVERIFY(QTest::qWaitForWindowExposed(&page));
    QStyleOptionViewItem option;
    option.initFrom(table);
    option.rect = table->visualItemRect(table->item(1, 0));
    option.features = QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDisplay;
    option.text = table->item(1, 0)->text();
    QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier,
      table->style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, table).center());
    QCOMPARE(ticks.size(), 1);
    QCOMPARE(ticks[0], (QVariantList{QStringLiteral("Crew"), 1, true}));
    QCOMPARE(startTicked->text(), QStringLiteral("Start 1 ticked"));
    startTicked->click();
    QCOMPARE(starts.size(), 1);
    QCOMPARE(starts[0], (QVariantList{QStringLiteral("Crew"), true}));
    page.setChoices({asheronsCall()});
    page.setCopyStatuses({QStringLiteral("Not running"), QStringLiteral("Waiting to start")});
    QCOMPARE(table->item(0, 0)->checkState(), Qt::Unchecked);
    QCOMPARE(table->item(1, 0)->checkState(), Qt::Checked);
    QCOMPARE(ticks.size(), 1);
  }

  void theNudgeShowsOnlyWhileTheLimitIsOverridden()
  {
    SessionsPage page;
    page.show();
    page.setLimits({{QStringLiteral("Coldeve"), 2}}, {});
    auto* override = limitBoxes(page).value(0);
    QVERIFY(override != nullptr);
    QCOMPARE(override->text(), QStringLiteral("Let me start more copies than Coldeve allows"));
    QLabel* nudge = labelStartingWith(page, QStringLiteral("This server's owners"));
    QVERIFY(nudge != nullptr);
    QCOMPARE(nudge->text(), QStringLiteral("This server's owners asked players to run at most 2 copies at once. Ankh will let you run more, "
      "but the server may refuse or ban accounts that go over."));
    QVERIFY(!nudge->isVisible());
    QSignalSpy changes(&page, &SessionsPage::limitOverrideChanged);
    override->setChecked(true);
    QVERIFY(nudge->isVisible());
    QCOMPARE(changes.size(), 1);
    QCOMPARE(changes[0][0].toString(), QStringLiteral("Coldeve"));
    QCOMPARE(changes[0][1].toBool(), true);
    override->setChecked(false);
    QVERIFY(!nudge->isVisible());
  }

  void theSameLimitsLeaveTheLimitAreaAsItIs()
  {
    SessionsPage page;
    page.setLimits({{QStringLiteral("Coldeve"), 2}}, {});
    QPointer<QCheckBox> shown = limitBoxes(page).value(0);
    QVERIFY(!shown.isNull());
    page.setLimits({{QStringLiteral("Coldeve"), 2}}, {});
    QVERIFY(!shown.isNull());
    page.setLimits({{QStringLiteral("Coldeve"), 3}}, {});
    QVERIFY(shown.isNull());
    QCOMPARE(limitBoxes(page).size(), 1);
  }

  void aLimitOfOneSaysOneCopy()
  {
    SessionsPage page;
    page.setLimits({{QStringLiteral("Coldeve"), 1}}, {QStringLiteral("Coldeve")});
    QLabel* nudge = labelStartingWith(page, QStringLiteral("This server's owners"));
    QVERIFY(nudge != nullptr);
    QCOMPARE(nudge->text(), QStringLiteral("This server's owners asked players to run at most 1 copy at once. Ankh will let you run more, "
      "but the server may refuse or ban accounts that go over."));
  }
};

QTEST_MAIN(SessionsPageTest)
#include "sessionsPageTest.moc"
