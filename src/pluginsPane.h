#pragma once

#include "ammoliteClient.h"

#include <QHash>
#include <QPixmap>
#include <QSet>
#include <QStringList>
#include <QWidget>

class QFrame;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QCheckBox;
class QPushButton;

// The Plugins tab: every plugin of the game's edition as a checkbox row that says what it does, the selected one in full,
// under its category. A plugin with a screenshot shows it in a help box beside the list. A category's box and the one above the list tick all
// of theirs. Checking a box only stages a choice; the Apply button asks for it to happen.
class PluginsPane : public QWidget {
  Q_OBJECT

public:
  explicit PluginsPane(QWidget* parent = nullptr);

  // plugins are the edition's packages other than the client. installedNames is empty and isInstalled false before the
  // game is installed, when the choices go with the Install button instead of Apply. busyReason, if not empty, says why
  // nothing can be changed now. Optional research plugins are listed only with showResearch; one that is installed
  // stays installed while it is not listed.
  void showPlugins(const QList<Package>& plugins, bool isInstalled, const QStringList& installedNames, const QString& busyReason,
    bool showResearch);
  QStringList chosenOptionalPlugins() const;
  void showScreenshot(const QString& packageName, const QByteArray& image);
  void showScreenshotProblem(const QString& packageName, const QString& message);

signals:
  void applyRequested(const QStringList& optionalPluginNames);
  void choiceChanged();
  void screenshotWanted(const Package& package);

private:
  void rebuild(const QString& keepSelected);
  void restoreChoices(const QSet<QString>& ticked, const QSet<QString>& unticked);
  void followNeeds(QListWidgetItem* changed);
  // Ticks or unticks every plugin the player may choose, of one category or of all when it is empty.
  void tickAll(const QString& category, bool isTicked);
  void refreshGroupBoxes();
  void refreshRows();
  void refreshButtons();
  void showHelp(const Package* package);
  // Its description and the plugins it brings along.
  QString whatItDoes(const Package& package) const;
  const Package* packageOf(QListWidgetItem* item) const;
  QString selectedName() const;
  QStringList stagedOptionalPlugins() const;
  QStringList installedOptionalPlugins() const;
  bool isListed(const Package& package) const;

  QList<Package> plugins;
  bool showResearch = false;
  bool isInstalled = false;
  QStringList installedNames;
  QString busyReason;
  QString shownSignature;
  QHash<QString, QPixmap> screenshots;
  QHash<QString, QString> screenshotProblems;
  QHash<QString, bool> screenshotRequested;
  bool isRebuilding = false;
  QLabel* notice;
  QCheckBox* allBox;
  QListWidget* list;
  QPushButton* applyButton;
  QPushButton* resetButton;
  QFrame* help;
  QLabel* helpTitle;
  QLabel* helpRole;
  QLabel* helpDescription;
  QLabel* helpScreenshot;
};
