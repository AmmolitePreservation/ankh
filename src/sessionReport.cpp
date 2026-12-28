#include "sessionReport.h"

#include <QLocalSocket>
#include <QMap>
#include <QStringList>
#include <QTimer>

#include <memory>

namespace {

constexpr int answerMilliseconds = 1000;

}

std::optional<SessionReport> parseSessionReport(const QByteArray& line)
{
  const QList<QByteArray> words = line.trimmed().split(' ');
  if (words.first() != "ok") {
    return std::nullopt;
  }
  QMap<QByteArray, QByteArray> fields;
  for (const QByteArray& word : words.mid(1)) {
    const qsizetype equals = word.indexOf('=');
    if (equals > 0) {
      fields.insert(word.left(equals), QByteArray::fromPercentEncoding(word.mid(equals + 1)));
    }
  }
  static const QStringList screens = {QStringLiteral("unknown"), QStringLiteral("starting"), QStringLiteral("signIn"),
    QStringLiteral("characters"), QStringLiteral("entering"), QStringLiteral("world")};
  bool isHeard = false;
  const qint64 unheard = fields.value("heard").toLongLong(&isHeard);
  const SessionReport report{QString::fromLatin1(fields.value("screen")), QString::fromLatin1(fields.value("character")),
    isHeard ? std::optional<qint64>(unheard) : std::nullopt};
  if (!screens.contains(report.screen)) {
    return std::nullopt;
  }
  return report;
}

QString describeSession(const SessionReport& report)
{
  if (report.screen == QLatin1String("starting")) {
    return QStringLiteral("Starting up");
  }
  if (report.screen == QLatin1String("signIn")) {
    return QStringLiteral("Signing in");
  }
  if (report.screen == QLatin1String("characters")) {
    return QStringLiteral("Character select");
  }
  const QString as = report.character.isEmpty() ? QString() : QStringLiteral(" as %1").arg(report.character);
  if (report.screen == QLatin1String("entering")) {
    return QStringLiteral("Entering the world") + as;
  }
  if (!isInWorld(report)) {
    return QString();
  }
  // Every game hears from its server at least twice a minute.
  constexpr qint64 noticeableSeconds = 45;
  const qint64 unheard = report.unheardSeconds.value_or(0);
  return QStringLiteral("In the world") + as + (unheard < noticeableSeconds ? QString()
    : QStringLiteral(", nothing from the server for %1 seconds").arg(unheard));
}

bool isInWorld(const SessionReport& report)
{
  return report.screen == QLatin1String("world");
}

bool isPastSignIn(const SessionReport& report)
{
  return report.screen == QLatin1String("characters") || report.screen == QLatin1String("entering") || report.screen == QLatin1String("world");
}

void sendToGame(qint64 processID, const QByteArray& command, QObject* context, const std::function<void(const QByteArray&)>& done)
{
  auto* socket = new QLocalSocket(context);
  auto isAnswered = std::make_shared<bool>(false);
  const auto finish = [socket, isAnswered, done](const QByteArray& answer) {
    if (*isAnswered) {
      return;
    }
    *isAnswered = true;
    socket->deleteLater();
    done(answer);
  };
  QObject::connect(socket, &QLocalSocket::connected, socket, [socket, command] { socket->write(command + '\n'); });
  QObject::connect(socket, &QLocalSocket::readyRead, socket, [socket, finish] {
    if (socket->canReadLine()) {
      finish(socket->readLine());
    }
  });
  QObject::connect(socket, &QLocalSocket::errorOccurred, socket, [finish] { finish(QByteArray()); });
  QTimer::singleShot(answerMilliseconds, socket, [finish] { finish(QByteArray()); });
  socket->connectToServer(QStringLiteral("ankh-plugins-%1").arg(processID));
}

void askSession(qint64 processID, QObject* context, const std::function<void(const std::optional<SessionReport>&)>& done)
{
  sendToGame(processID, "session", context, [done](const QByteArray& answer) { done(parseSessionReport(answer)); });
}
