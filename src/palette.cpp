#include "palette.h"

const Palette& ankhPalette()
{
  static const Palette colors = {QColor("#181B1D"), QColor("#1E2224"), QColor("#F2EFE6"), QColor("#A9ADAE"), QColor("#E6C46F"), QColor("#373B3C"), QColor("#78D268")};
  return colors;
}

QString buildStyleSheet(const Palette& colors)
{
  QString sheet = QStringLiteral(R"(
* { font-family: "Segoe UI"; font-size: 17px; color: @text@; }
QWidget { background: @base@; }
QWidget#bottomBar { background: @base@; }
QFrame#divider { background: @border@; border: none; }
QWidget#header, QWidget#sidebarHeader { border-bottom: 1px solid @border@; }
QLabel, QSvgWidget { background: transparent; }
QLabel[secondary="true"] { color: @secondary@; font-size: 16px; }
QLabel[fieldLabel="true"] { color: @secondary@; font-size: 16px; }
QLabel[bodySecondary="true"] { color: @secondary@; font-size: 17px; }
QLabel[heading="true"] { font-size: 30px; font-weight: 600; }
QLabel[subheading="true"] { font-size: 21px; color: @secondary@; }
QLabel[sectionHeading="true"] { font-size: 26px; font-weight: 600; }
QLabel[characterName="true"] { font-size: 19px; font-weight: 600; }
QLabel[statusTitle="true"] { font-size: 20px; font-weight: 600; }
QLineEdit, QComboBox { background: @raised@; border: 1px solid @border@; border-radius: 4px; padding: 6px 14px; min-height: 26px; font-size: 17px; }
QLineEdit:focus, QComboBox:focus { border-color: @accent@; }
QComboBox::drop-down { border: none; width: 30px; }
QComboBox QAbstractItemView { background: @raised@; border: 1px solid @border@; selection-background-color: @border@; outline: none; }
QMenu { background: @raised@; border: 1px solid @border@; padding: 4px; }
QMenu::item { padding: 8px 24px; border-radius: 3px; }
QMenu::item:selected { background: @border@; }
QMenu::item:disabled { color: @secondary@; }
QMenu::separator { height: 1px; background: @border@; margin: 4px 8px; }
QPushButton { background: transparent; border: 1px solid @border@; border-radius: 4px; padding: 8px 18px; min-height: 26px; }
QPushButton:hover, QPushButton:focus { border-color: @accent@; }
QPushButton:disabled { color: @secondary@; }
QPushButton::menu-indicator { image: none; width: 0; }
QPushButton#primary { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #EAC45D, stop:1 #DDAF5B); color: #16120A; border: 1px solid #C79B3F; font-weight: 700; padding: 9px 32px; }
QPushButton#primary:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #F0CD70, stop:1 #E4B866); }
QPushButton#primary[large="true"] { font-size: 24px; padding: 12px 40px; }
QPushButton#primary:disabled { background: @border@; color: @secondary@; border-color: @border@; }
QPushButton[link="true"] { border: none; color: @accent@; padding: 2px 4px; text-align: left; min-height: 22px; }
QPushButton[link="true"]:disabled { color: @accent@; }
QPushButton[underlined="true"] { text-decoration: underline; }
QPushButton[iconToggle="true"] { padding: 0; min-height: 0; }
QPushButton[iconToggle="true"]:checked { border-color: @accent@; background: #2A2820; }
QPushButton[disclosure="true"] { border: none; padding: 4px 0; text-align: left; font-size: 18px; }
QPushButton[footer="true"] { border: none; padding: 8px 4px; font-size: 18px; }
QPushButton[footer="true"]:disabled { color: @text@; }
QPushButton[navigation="true"] { border: none; border-bottom: 3px solid transparent; border-radius: 0; padding: 0 8px; margin: 0 4px; font-size: 19px; }
QPushButton[navigation="true"]:checked { border-bottom: 3px solid @accent@; color: @accent@; font-weight: 600; }
QPushButton[settingsNavigation="true"] { border: none; border-radius: 4px; padding: 10px 14px; text-align: left; min-height: 28px; font-size: 18px; }
QPushButton[settingsNavigation="true"]:checked { background: @border@; }
QListView { background: transparent; border: none; outline: none; }
QListWidget#pluginList::item { padding: 8px 10px; border-radius: 4px; }
QListWidget#pluginList::item:selected { background: @border@; }
QListWidget#pluginList::indicator { width: 20px; height: 20px; border: 1px solid @secondary@; border-radius: 3px; background: @raised@; }
QListWidget#pluginList::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/glyphs/check.svg); }
QListWidget#pluginList::indicator:indeterminate { background: @accent@; border-color: @accent@; image: url(:/glyphs/dash.svg); }
QListWidget#pluginList::indicator:disabled { background: @secondary@; border-color: @secondary@; }
QCheckBox#allPlugins { font-weight: 700; margin-left: 13px; spacing: 15px; }
QCheckBox#allPlugins::indicator { width: 20px; height: 20px; }
QCheckBox#allPlugins::indicator:indeterminate { background: @accent@; border-color: @accent@; image: url(:/glyphs/dash.svg); }
QCheckBox { spacing: 10px; }
QCheckBox::indicator { width: 18px; height: 18px; border: 1px solid @secondary@; border-radius: 3px; background: @raised@; }
QCheckBox::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/glyphs/check.svg); }
QTableView { background: @raised@; border: 1px solid @border@; border-radius: 4px; gridline-color: @border@; selection-background-color: @border@; selection-color: @text@; outline: none; }
QTableView::indicator { width: 18px; height: 18px; border: 1px solid @secondary@; border-radius: 3px; background: @raised@; }
QTableView::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/glyphs/check.svg); }
QHeaderView { background: @raised@; border: none; }
QHeaderView::section { background: @raised@; color: @secondary@; border: none; border-bottom: 1px solid @border@; padding: 6px; font-weight: 600; }
QFrame#helpBox { background: @raised@; border: 1px solid @border@; border-radius: 6px; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; border: none; border-bottom: 3px solid transparent; padding: 10px 24px; font-size: 19px; color: @text@; }
QTabBar::tab:selected { color: @accent@; border-bottom: 3px solid @accent@; }
QTabBar::tab:hover { color: @accent@; }
QPlainTextEdit, QTextBrowser { background: @raised@; border: 1px solid @border@; border-radius: 4px; }
QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: @border@; border-radius: 4px; min-height: 32px; margin: 2px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: @border@; border-radius: 4px; min-width: 32px; margin: 2px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }
QProgressBar { background: @raised@; border: 1px solid @border@; border-radius: 4px; min-height: 12px; max-height: 12px; }
QProgressBar::chunk { background: @accent@; border-radius: 3px; }
QToolTip { background: @raised@; color: @text@; border: 1px solid @border@; padding: 4px 8px; }
QDialog { background: @base@; }
)");
  sheet.replace(QStringLiteral("@base@"), colors.base.name());
  sheet.replace(QStringLiteral("@raised@"), colors.raised.name());
  sheet.replace(QStringLiteral("@text@"), colors.text.name());
  sheet.replace(QStringLiteral("@secondary@"), colors.secondary.name());
  sheet.replace(QStringLiteral("@accent@"), colors.accent.name());
  sheet.replace(QStringLiteral("@border@"), colors.border.name());
  return sheet;
}
