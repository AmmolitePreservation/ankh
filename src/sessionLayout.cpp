#include "sessionLayout.h"

QList<QRect> arrangeSessions(const QRect& area, int count)
{
  if (count <= 0) {
    return {};
  }
  if (count == 1) {
    return {area};
  }
  // The screen in parts by parts equal cells: the large one takes all but the last column and the last row.
  const int small = count - 1;
  const int fewestParts = 4;
  int parts = fewestParts;
  while (2 * parts - 1 < small) {
    parts++;
  }
  const auto across = [&](int cell) { return area.x() + area.width() * cell / parts; };
  const auto down = [&](int cell) { return area.y() + area.height() * cell / parts; };
  const auto cells = [&](int left, int top, int right, int bottom) {
    return QRect(across(left), down(top), across(right) - across(left), down(bottom) - down(top));
  };
  QList<QRect> places{cells(0, 0, parts - 1, parts - 1)};
  for (int index = 0; index < small; index++) {
    const int row = qMin(index, parts - 1);
    const int column = index < parts ? parts - 1 : parts - 2 - (index - parts);
    places.append(cells(column, row, column + 1, row + 1));
  }
  return places;
}

void updatePlaces(QList<int>& places, const QList<int>& running, int inFront)
{
  places.removeIf([&running](int startID) { return !running.contains(startID); });
  for (int startID : running) {
    if (!places.contains(startID)) {
      places.append(startID);
    }
  }
  const qsizetype front = places.indexOf(inFront);
  if (front > 0) {
    places.swapItemsAt(0, front);
  }
}
