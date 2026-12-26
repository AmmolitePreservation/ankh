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

QList<QRect> arrangeSessionsApart(const QRect& large, const QRect& other, const QSize& shape, int count)
{
  if (count <= 0) {
    return {};
  }
  QList<QRect> places{large};
  const int small = count - 1;
  if (small == 0 || shape.isEmpty() || other.isEmpty()) {
    return places;
  }
  QSize best;
  int bestColumns = 1;
  for (int columns = 1; columns <= small; columns++) {
    const int rows = (small + columns - 1) / columns;
    const QSize size = shape.scaled(other.width() / columns, other.height() / rows, Qt::KeepAspectRatio);
    if (size.width() > best.width()) {
      best = size;
      bestColumns = columns;
    }
  }
  for (int index = 0; index < small; index++) {
    places.append(QRect(QPoint(other.x() + index % bestColumns * best.width(), other.y() + index / bestColumns * best.height()), best));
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
