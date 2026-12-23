#pragma once

#include <QList>
#include <QRect>

// Places for that many games on a screen, the first the large one at the top left, the others small ones of the screen's own
// shape down its right side and then along its bottom from the right. One game alone has the whole area.
QList<QRect> arrangeSessions(const QRect& area, int count);
// The first has a screen of its own, large; the others are as big as they can be together on another, in rows, each of the
// shape the games are drawn in.
QList<QRect> arrangeSessionsApart(const QRect& large, const QRect& other, const QSize& shape, int count);

// Who has which place, by start ID: a new game takes the place after the others, one that has gone leaves no gap, and the
// one in front trades places with the large one. The first of places is the large one.
void updatePlaces(QList<int>& places, const QList<int>& running, int inFront);
