#pragma once

#include <QStyledItemDelegate>

// Draws the rows of the Plugins tab: a plugin's box, name and state with what it does below, in one line and for the selected
// one in full, and a category's box and name. Anywhere left of the text ticks a plugin, as wide as the row is high; the whole row ticks a category.
class PluginRowDelegate : public QStyledItemDelegate {
  Q_OBJECT

public:
  enum Role { descriptionRole = Qt::UserRole + 1, stateRole, isCategoryRole };

  using QStyledItemDelegate::QStyledItemDelegate;

  void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
  QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

protected:
  bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index) override;
};
