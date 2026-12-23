#include "sessionHealing.h"

#include <algorithm>

Healing healingFor(const CopyHealth& health)
{
  if (health.isRunning) {
    return health.silentSeconds >= silentSecondsAllowed ? Healing::end : Healing::leaveAlone;
  }
  if (health.exitCode == 0) {
    return Healing::leaveAlone;
  }
  const auto recent = std::count_if(health.restartsAgo.begin(), health.restartsAgo.end(), [](qint64 ago) { return ago < restartWindowSeconds; });
  return recent < restartsAllowed ? Healing::startAgain : Healing::giveUp;
}

QString describeEnd(quint32 exitCode)
{
  // Exceptions a program ends of have the severity "error" in their top two bits; small negative numbers have it too.
  const bool isException = (exitCode & 0xC0000000u) == 0xC0000000u && (exitCode >> 28) != 0xF;
  return isException ? QStringLiteral("crashed (0x%1)").arg(QString::number(exitCode, 16).toUpper()) : QStringLiteral("was ended");
}
