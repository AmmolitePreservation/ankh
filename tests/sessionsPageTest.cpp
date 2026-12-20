#include "sessionsPage.h"

#include <QCheckBox>
#include <QLabel>
#include <QPointer>
#include <QTableWidget>
#include <QtTest>

namespace {

SessionGameChoice asheronsCall()
{
  return SessionGameChoice{QStringLiteral("world9"), QStringLiteral("Asheron's Call (Pyreal)"), QStringLiteral("Asheron's Call"), true,
    {SessionServerChoice{QStringLiteral("Pyreal"), true, {QString()}, std::nullopt},
      SessionServerChoice{QStringLiteral("Coldeve"), false, {QStringLiteral("tank")}, 2}}};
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

  void theNudgeShowsOnlyWhileTheLimitIsOverridden()
  {
    SessionsPage page;
    page.show();
    page.setLimits({{QStringLiteral("Coldeve"), 2}}, {});
    auto* override = page.findChild<QCheckBox*>();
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
    QPointer<QCheckBox> shown = page.findChild<QCheckBox*>();
    QVERIFY(!shown.isNull());
    page.setLimits({{QStringLiteral("Coldeve"), 2}}, {});
    QVERIFY(!shown.isNull());
    page.setLimits({{QStringLiteral("Coldeve"), 3}}, {});
    QVERIFY(shown.isNull());
    QCOMPARE(page.findChildren<QCheckBox*>().size(), 1);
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
