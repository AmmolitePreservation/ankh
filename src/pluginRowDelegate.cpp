#include "pluginRowDelegate.h"

#include <QAbstractItemView>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTextLayout>

namespace {

constexpr int boxSize = 20;
constexpr int boxLeft = 12;
constexpr int textLeft = 48;
constexpr int textRight = 12;
constexpr int verticalMargin = 5;
constexpr int categoryTop = 10;

QFont nameFont(const QStyleOptionViewItem& option)
{
  QFont font = option.font;
  font.setBold(true);
  return font;
}

QColor secondaryOf(const QStyleOptionViewItem& option)
{
  QColor color = option.palette.color(QPalette::Text);
  color.setAlphaF(0.72f);
  return color;
}

// The text's lines at this width, or its beginning in one line that ends in dots when there is more.
QStringList linesOf(const QString& text, const QFont& font, int width, bool isWhole)
{
  if (text.isEmpty()) {
    return {};
  }
  if (!isWhole) {
    return {QFontMetrics(font).elidedText(text, Qt::ElideRight, width)};
  }
  QStringList lines;
  QTextLayout layout(text, font);
  layout.beginLayout();
  for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
    line.setLineWidth(width);
    lines.append(text.mid(line.textStart(), line.textLength()).trimmed());
  }
  layout.endLayout();
  return lines;
}

int rowWidth(const QStyleOptionViewItem& option)
{
  const auto* view = qobject_cast<const QAbstractItemView*>(option.widget);
  return view != nullptr ? view->viewport()->width() : option.rect.width();
}

bool isOpen(const QStyleOptionViewItem& option, const QModelIndex& index)
{
  const auto* view = qobject_cast<const QAbstractItemView*>(option.widget);
  return view != nullptr && view->currentIndex() == index;
}

QRect boxOf(const QRect& row, int lineTop, int lineHeight)
{
  return QRect(row.left() + boxLeft, lineTop + (lineHeight - boxSize) / 2, boxSize, boxSize);
}

}

void PluginRowDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
  QStyleOptionViewItem row = option;
  initStyleOption(&row, index);
  QStyle* const style = row.widget->style();
  const bool isCategory = index.data(isCategoryRole).toBool();
  painter->save();
  if (!isCategory) {
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &row, painter, row.widget);
  }
  const QFont font = nameFont(option);
  const QFontMetrics metrics(font);
  int top = option.rect.top() + (isCategory ? categoryTop : verticalMargin);
  const int right = option.rect.right() - textRight;
  if (index.data(Qt::CheckStateRole).isValid()) {
    QStyleOptionViewItem box = row;
    box.rect = boxOf(option.rect, top, metrics.height());
    box.state &= ~(QStyle::State_On | QStyle::State_Off | QStyle::State_NoChange);
    const Qt::CheckState state = static_cast<Qt::CheckState>(index.data(Qt::CheckStateRole).toInt());
    if ((index.flags() & Qt::ItemIsUserCheckable) == 0) {
      box.state &= ~QStyle::State_Enabled;
    }
    box.state |= state == Qt::Checked ? QStyle::State_On : state == Qt::PartiallyChecked ? QStyle::State_NoChange : QStyle::State_Off;
    style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &box, painter, row.widget);
  }
  const QString name = index.data(Qt::DisplayRole).toString().section(QLatin1Char('\n'), 0, 0);
  const int left = option.rect.left() + textLeft;
  painter->setFont(font);
  painter->setPen(option.palette.color(QPalette::Text));
  painter->drawText(QRect(left, top, right - left, metrics.height()), Qt::AlignLeft | Qt::AlignVCenter, name);
  if (!isCategory) {
    painter->setFont(option.font);
    painter->setPen(secondaryOf(option));
    const int nameWidth = metrics.horizontalAdvance(name) + 14;
    painter->drawText(QRect(left + nameWidth, top, right - left - nameWidth, metrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
      index.data(stateRole).toString());
    top += metrics.height();
    const QFontMetrics plain(option.font);
    for (const QString& line : linesOf(index.data(descriptionRole).toString(), option.font, right - left, isOpen(option, index))) {
      painter->drawText(QRect(left, top, right - left, plain.height()), Qt::AlignLeft | Qt::AlignVCenter, line);
      top += plain.height();
    }
  }
  painter->restore();
}

QSize PluginRowDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
  const int width = rowWidth(option);
  const int nameHeight = QFontMetrics(nameFont(option)).height();
  if (index.data(isCategoryRole).toBool()) {
    return QSize(width, categoryTop + nameHeight + 4);
  }
  const qsizetype lines = linesOf(index.data(descriptionRole).toString(), option.font, width - textLeft - textRight,
    isOpen(option, index)).size();
  return QSize(width, 2 * verticalMargin + nameHeight + int(lines) * QFontMetrics(option.font).height());
}

bool PluginRowDelegate::editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index)
{
  const bool isCheckable = (index.flags() & Qt::ItemIsUserCheckable) != 0 && (index.flags() & Qt::ItemIsEnabled) != 0;
  if (!isCheckable) {
    return false;
  }
  if (event->type() == QEvent::KeyPress) {
    return QStyledItemDelegate::editorEvent(event, model, option, index);
  }
  if (event->type() != QEvent::MouseButtonRelease) {
    return false;
  }
  const auto* mouse = static_cast<QMouseEvent*>(event);
  const bool isOnBox = index.data(isCategoryRole).toBool() || mouse->position().x() < option.rect.left() + textLeft;
  if (mouse->button() != Qt::LeftButton || !option.rect.contains(mouse->position().toPoint()) || !isOnBox) {
    return false;
  }
  const bool wasChecked = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
  return model->setData(index, wasChecked ? Qt::Unchecked : Qt::Checked, Qt::CheckStateRole);
}
