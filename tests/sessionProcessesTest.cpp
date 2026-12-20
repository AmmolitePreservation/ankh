#include "sessionProcesses.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QtTest>

#include <algorithm>
#include <memory>

namespace {

QString targetPath()
{
  return QCoreApplication::applicationDirPath() + QStringLiteral("/sessionTarget.exe");
}

std::unique_ptr<QProcess> startProcess(const QString& program, const QStringList& arguments, const QMap<QString, QString>& variables)
{
  auto process = std::make_unique<QProcess>();
  QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
  for (auto variable = variables.begin(); variable != variables.end(); ++variable) {
    environment.insert(variable.key(), variable.value());
  }
  process->setProcessEnvironment(environment);
  process->start(program, arguments);
  if (!process->waitForStarted(10000)) {
    qFatal("could not start %s", qPrintable(program));
  }
  return process;
}

bool closeWhenItHasAWindow(qint64 processID)
{
  QElapsedTimer waited;
  waited.start();
  while (waited.elapsed() < 15000) {
    if (requestProcessClose(processID)) {
      return true;
    }
    QTest::qWait(200);
  }
  return false;
}

}

class SessionProcessesTest : public QObject {
  Q_OBJECT

private slots:
  void everyCopyOfAProgramIsFoundByItsPath()
  {
    const auto first = startProcess(targetPath(), {}, {});
    const auto second = startProcess(targetPath(), {}, {});
    QList<qint64> found = processesOf(targetPath());
    std::sort(found.begin(), found.end());
    QList<qint64> expected = {first->processId(), second->processId()};
    std::sort(expected.begin(), expected.end());
    QCOMPARE(found, expected);
    first->kill();
    second->kill();
    first->waitForFinished();
    second->waitForFinished();
    QCOMPARE(processesOf(targetPath()), QList<qint64>());
  }

  void theNamedVariablesOfA64BitProcessAreRead()
  {
    const auto target = startProcess(targetPath(), {}, {{QStringLiteral("ankhServerName"), QStringLiteral("Coldeve")}});
    const auto values = readProcessEnvironment(target->processId(), {QStringLiteral("ankhServerName"), QStringLiteral("ankhPluginsSignInServer")});
    QVERIFY(values.has_value());
    QCOMPARE(*values, (QMap<QString, QString>{{QStringLiteral("ankhServerName"), QStringLiteral("Coldeve")}}));
    target->kill();
    target->waitForFinished();
  }

  void theNamedVariablesOfA32BitProcessAreRead()
  {
    const auto target = startProcess(QStringLiteral("C:/Windows/SysWOW64/cmd.exe"), {QStringLiteral("/k")},
      {{QStringLiteral("ANKHSERVERNAME"), QStringLiteral("Drunkenfell")}, {QStringLiteral("ankhPluginsSignInServer"), QStringLiteral("Drunkenfell")}});
    QTest::qWait(500);
    const auto values = readProcessEnvironment(target->processId(), {QStringLiteral("ankhServerName"), QStringLiteral("ankhPluginsSignInServer")});
    QVERIFY(values.has_value());
    QCOMPARE(*values, (QMap<QString, QString>{{QStringLiteral("ankhServerName"), QStringLiteral("Drunkenfell")},
      {QStringLiteral("ankhPluginsSignInServer"), QStringLiteral("Drunkenfell")}}));
    target->kill();
    target->waitForFinished();
  }

  void anEndedProcessHasNoEnvironment()
  {
    const auto target = startProcess(targetPath(), {}, {});
    const qint64 processID = target->processId();
    target->kill();
    target->waitForFinished();
    QVERIFY(!readProcessEnvironment(processID, {QStringLiteral("ankhServerName")}).has_value());
  }

  void aGameThatClosesEndsWhenAskedToClose()
  {
    const auto target = startProcess(targetPath(), {}, {});
    QVERIFY(closeWhenItHasAWindow(target->processId()));
    QVERIFY(target->waitForFinished(10000));
    QVERIFY(!isProcessRunning(target->processId()));
  }

  void aGameThatRefusesToCloseKeepsRunningUntilEnded()
  {
    const auto target = startProcess(targetPath(), {QStringLiteral("--refuseClose")}, {});
    const qint64 processID = target->processId();
    QVERIFY(closeWhenItHasAWindow(processID));
    QVERIFY(!target->waitForFinished(2000));
    QVERIFY(isProcessRunning(processID));
    QVERIFY(endProcess(processID));
    QVERIFY(target->waitForFinished(10000));
    QVERIFY(!isProcessRunning(processID));
  }
};

QTEST_MAIN(SessionProcessesTest)
#include "sessionProcessesTest.moc"
