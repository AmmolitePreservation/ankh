#include "pluginsPane.h"

#include "gameCatalog.h"
#include "pluginRowDelegate.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSet>
#include <QStyle>
#include <QVBoxLayout>

namespace {

constexpr int helpWidth = 380;
constexpr int helpMargin = 18;
constexpr int categoryRow = -1;

QLabel* makeLabel(const QString& text, const char* property, QWidget* parent)
{
  auto* label = new QLabel(text, parent);
  if (property != nullptr) {
    label->setProperty(property, true);
  }
  label->setWordWrap(true);
  return label;
}

bool isRequired(const Package& package)
{
  return package.role == QLatin1String("requiredPlugin");
}

QString dot()
{
  return QString(QChar(0x00B7));
}

void setSecondary(QLabel* label, bool isSecondary)
{
  label->setProperty("secondary", isSecondary);
  label->style()->unpolish(label);
  label->style()->polish(label);
}

}

PluginsPane::PluginsPane(QWidget* parent)
  : QWidget(parent),
    notice(makeLabel(QString(), "secondary", this)),
    allBox(new QCheckBox(QStringLiteral("All plugins"), this)),
    list(new QListWidget(this)),
    applyButton(new QPushButton(QStringLiteral("Apply changes"), this)),
    resetButton(new QPushButton(QStringLiteral("Reset"), this)),
    helpTitle(makeLabel(QString(), "statusTitle", this)),
    helpRole(makeLabel(QString(), "secondary", this)),
    helpDescription(makeLabel(QString(), nullptr, this)),
    helpScreenshot(new QLabel(this))
{
  list->setObjectName(QStringLiteral("pluginList"));
  list->setSelectionMode(QAbstractItemView::SingleSelection);
  list->setFocusPolicy(Qt::StrongFocus);
  list->setAccessibleName(QStringLiteral("Plugins"));
  list->setItemDelegate(new PluginRowDelegate(list));
  list->setResizeMode(QListView::Adjust);
  list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  allBox->setObjectName(QStringLiteral("allPlugins"));
  applyButton->setObjectName(QStringLiteral("primary"));
  applyButton->setAccessibleName(QStringLiteral("Apply plugin changes"));
  resetButton->setAccessibleName(QStringLiteral("Reset plugin choices"));
  helpDescription->setTextInteractionFlags(Qt::TextSelectableByMouse);
  helpScreenshot->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  helpScreenshot->setWordWrap(true);
  helpScreenshot->setProperty("secondary", true);

  auto* buttons = new QHBoxLayout;
  buttons->setSpacing(8);
  buttons->addStretch(1);
  buttons->addWidget(resetButton);
  buttons->addWidget(applyButton);

  auto* left = new QVBoxLayout;
  left->setSpacing(8);
  left->addWidget(notice);
  left->addWidget(allBox);
  left->addWidget(list, 1);
  left->addLayout(buttons);

  help = new QFrame(this);
  help->setObjectName(QStringLiteral("helpBox"));
  help->setFixedWidth(helpWidth);
  auto* helpLayout = new QVBoxLayout(help);
  helpLayout->setContentsMargins(helpMargin, 16, helpMargin, 16);
  helpLayout->setSpacing(10);
  helpLayout->addWidget(helpTitle);
  helpLayout->addWidget(helpRole);
  helpLayout->addWidget(helpDescription);
  helpLayout->addWidget(helpScreenshot);
  helpLayout->addStretch(1);

  auto* layout = new QHBoxLayout(this);
  layout->setContentsMargins(30, 14, 30, 16);
  layout->setSpacing(24);
  layout->addLayout(left, 1);
  layout->addWidget(help, 0);

  connect(list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* current) {
    showHelp(packageOf(current));
    // The selected row is as high as its whole text.
    list->doItemsLayout();
  });
  connect(list, &QListWidget::itemChanged, this, [this](QListWidgetItem* item) {
    if (isRebuilding) {
      return;
    }
    if (item->data(Qt::UserRole).toInt() == categoryRow) {
      tickAll(item->text(), item->checkState() == Qt::Checked);
      return;
    }
    followNeeds(item);
    refreshRows();
    refreshButtons();
    emit choiceChanged();
  });
  connect(allBox, &QCheckBox::clicked, this, [this](bool isTicked) { tickAll(QString(), isTicked); });
  connect(resetButton, &QPushButton::clicked, this, [this] {
    rebuild(selectedName());
    emit choiceChanged();
  });
  connect(applyButton, &QPushButton::clicked, this, [this] { emit applyRequested(stagedOptionalPlugins()); });
  refreshButtons();
  showHelp(nullptr);
}

const Package* PluginsPane::packageOf(QListWidgetItem* item) const
{
  if (item == nullptr || item->data(Qt::UserRole).toInt() == categoryRow) {
    return nullptr;
  }
  return &plugins.at(item->data(Qt::UserRole).toInt());
}

QString PluginsPane::selectedName() const
{
  const Package* selected = packageOf(list->currentItem());
  return selected != nullptr ? selected->name : QString();
}

bool PluginsPane::isListed(const Package& package) const
{
  return showResearch || isRequired(package) || package.category != researchCategory;
}

void PluginsPane::showPlugins(const QList<Package>& newPlugins, bool newIsInstalled, const QStringList& newInstalledNames,
  const QString& newBusyReason, bool newShowResearch)
{
  QStringList signature;
  for (const Package& package : newPlugins) {
    signature.append(QStringLiteral("%1/%2/%3/%4/%5/%6").arg(package.name, package.latest ? package.latest->version : QString(),
      package.description, package.screenshot ? package.screenshot->sha256 : QString(), package.category, package.needs.join(QLatin1Char(','))));
  }
  signature.append(newShowResearch ? QStringLiteral("research") : QStringLiteral("no research"));
  signature.append(newIsInstalled ? QStringLiteral("installed") : QStringLiteral("not installed"));
  signature.append(newInstalledNames.join(QLatin1Char(',')));
  signature.append(newBusyReason);
  const QString joined = signature.join(QLatin1Char('|'));
  const QString keepSelected = selectedName();
  const QStringList staged = stagedOptionalPlugins();
  const QStringList installed = installedOptionalPlugins();
  const QSet<QString> ticked = QSet<QString>(staged.cbegin(), staged.cend()) - QSet<QString>(installed.cbegin(), installed.cend());
  const QSet<QString> unticked = QSet<QString>(installed.cbegin(), installed.cend()) - QSet<QString>(staged.cbegin(), staged.cend());
  const bool isSameInstall = isInstalled == newIsInstalled && installedNames == newInstalledNames;
  plugins = newPlugins;
  isInstalled = newIsInstalled;
  installedNames = newInstalledNames;
  busyReason = newBusyReason;
  showResearch = newShowResearch;
  if (joined == shownSignature) {
    return;
  }
  shownSignature = joined;
  rebuild(keepSelected);
  if (isSameInstall) {
    restoreChoices(ticked, unticked);
  }
}

// What the player has ticked and not applied yet stays over a new version on the site, a game that starts or ends, and an
// install that failed.
void PluginsPane::restoreChoices(const QSet<QString>& ticked, const QSet<QString>& unticked)
{
  isRebuilding = true;
  for (int row = 0; row < list->count(); ++row) {
    QListWidgetItem* item = list->item(row);
    const Package* package = packageOf(item);
    if (package == nullptr || isRequired(*package) || !package->latest) {
      continue;
    }
    if (ticked.contains(package->name)) {
      item->setCheckState(Qt::Checked);
    } else if (unticked.contains(package->name)) {
      item->setCheckState(Qt::Unchecked);
    }
  }
  refreshRows();
  isRebuilding = false;
  refreshButtons();
}

QString PluginsPane::whatItDoes(const Package& package) const
{
  QStringList needed;
  for (const Package& other : plugins) {
    if (package.needs.contains(other.name) && !isRequired(other)) {
      needed.append(other.label);
    }
  }
  const QString description = package.description.isEmpty() ? QStringLiteral("No description yet.") : package.description;
  return needed.isEmpty() ? description : QStringLiteral("%1 Installed together with %2.").arg(description, needed.join(QStringLiteral(", ")));
}

void PluginsPane::rebuild(const QString& keepSelected)
{
  isRebuilding = true;
  list->clear();
  QListWidgetItem* firstPlugin = nullptr;
  QListWidgetItem* keptPlugin = nullptr;
  for (const QString& category : pluginCategories) {
    bool hasHeading = false;
    for (int index = 0; index < plugins.size(); ++index) {
      const Package& package = plugins.at(index);
      if (package.category != category || !isListed(package)) {
        continue;
      }
      if (!hasHeading) {
        auto* heading = new QListWidgetItem(category, list);
        heading->setData(Qt::UserRole, categoryRow);
        heading->setData(PluginRowDelegate::isCategoryRole, true);
        heading->setFlags(Qt::ItemIsEnabled);
        hasHeading = true;
      }
      auto* item = new QListWidgetItem(list);
      item->setData(Qt::UserRole, index);
      item->setData(PluginRowDelegate::descriptionRole, whatItDoes(package));
      Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
      if (busyReason.isEmpty() && package.latest.has_value() && !isRequired(package)) {
        flags |= Qt::ItemIsUserCheckable;
      }
      item->setFlags(flags);
      const bool isChecked = isRequired(package) || installedNames.contains(package.name);
      item->setCheckState(isChecked ? Qt::Checked : Qt::Unchecked);
      if (firstPlugin == nullptr) {
        firstPlugin = item;
      }
      if (package.name == keepSelected) {
        keptPlugin = item;
      }
    }
  }
  refreshRows();
  isRebuilding = false;
  refreshButtons();
  if (firstPlugin == nullptr) {
    showHelp(nullptr);
  } else {
    list->setCurrentItem(keptPlugin != nullptr ? keptPlugin : firstPlugin);
  }
}

// A plugin is ticked with the ones it needs, and unticked with the ones that need it.
void PluginsPane::followNeeds(QListWidgetItem* changed)
{
  const Package* package = packageOf(changed);
  if (package == nullptr) {
    return;
  }
  const bool wasRebuilding = isRebuilding;
  isRebuilding = true;
  const bool isTicked = changed->checkState() == Qt::Checked;
  const QStringList needed = withNeeded({package->name}, plugins);
  for (int row = 0; row < list->count(); ++row) {
    QListWidgetItem* item = list->item(row);
    const Package* other = packageOf(item);
    if (other == nullptr || isRequired(*other)) {
      continue;
    }
    if (isTicked && needed.contains(other->name)) {
      item->setCheckState(Qt::Checked);
    } else if (!isTicked && withNeeded({other->name}, plugins).contains(package->name)) {
      item->setCheckState(Qt::Unchecked);
    }
  }
  isRebuilding = wasRebuilding;
}

void PluginsPane::refreshRows()
{
  const bool wasRebuilding = isRebuilding;
  isRebuilding = true;
  for (int row = 0; row < list->count(); ++row) {
    QListWidgetItem* item = list->item(row);
    if (packageOf(item) == nullptr) {
      continue;
    }
    const Package& package = *packageOf(item);
    const bool isChecked = item->checkState() == Qt::Checked;
    const bool wasInstalled = installedNames.contains(package.name);
    QString state;
    if (!package.latest) {
      state = QStringLiteral("Not available yet");
    } else if (isRequired(package)) {
      state = QStringLiteral("Required");
    } else if (isChecked != (isInstalled && wasInstalled)) {
      state = isChecked ? QStringLiteral("Will be installed") : QStringLiteral("Will be removed");
    } else if (wasInstalled) {
      state = QStringLiteral("Installed");
    }
    item->setData(PluginRowDelegate::stateRole, state);
    // The first line is the row's name; a screen reader reads all of it.
    item->setText(QStringList({package.label, state, item->data(PluginRowDelegate::descriptionRole).toString()}).join(QLatin1Char('\n')));
  }
  refreshGroupBoxes();
  isRebuilding = wasRebuilding;
}

void PluginsPane::tickAll(const QString& category, bool isTicked)
{
  const bool wasRebuilding = isRebuilding;
  isRebuilding = true;
  for (int row = 0; row < list->count(); ++row) {
    QListWidgetItem* item = list->item(row);
    const Package* package = packageOf(item);
    const Qt::CheckState wanted = isTicked ? Qt::Checked : Qt::Unchecked;
    if (package == nullptr || (item->flags() & Qt::ItemIsUserCheckable) == 0 || (!category.isEmpty() && package->category != category)
        || item->checkState() == wanted) {
      continue;
    }
    item->setCheckState(wanted);
    followNeeds(item);
  }
  isRebuilding = wasRebuilding;
  refreshRows();
  refreshButtons();
  emit choiceChanged();
}

// Ticked when all of theirs are, half ticked when some are; without a box where there is nothing to choose.
void PluginsPane::refreshGroupBoxes()
{
  struct Group {
    int choices = 0;
    int ticked = 0;
    Qt::CheckState state() const { return ticked == 0 ? Qt::Unchecked : ticked == choices ? Qt::Checked : Qt::PartiallyChecked; }
  };
  QHash<QString, Group> groups;
  Group all;
  for (int row = 0; row < list->count(); ++row) {
    const QListWidgetItem* item = list->item(row);
    const Package* package = packageOf(list->item(row));
    if (package != nullptr && (item->flags() & Qt::ItemIsUserCheckable) != 0) {
      const int ticked = item->checkState() == Qt::Checked ? 1 : 0;
      for (Group* group : {&groups[package->category], &all}) {
        group->choices++;
        group->ticked += ticked;
      }
    }
  }
  for (int row = 0; row < list->count(); ++row) {
    QListWidgetItem* item = list->item(row);
    if (item->data(Qt::UserRole).toInt() != categoryRow) {
      continue;
    }
    const Group group = groups.value(item->text());
    if (group.choices == 0) {
      item->setFlags(Qt::ItemIsEnabled);
      item->setData(Qt::CheckStateRole, QVariant());
    } else {
      item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
      item->setCheckState(group.state());
    }
  }
  allBox->setVisible(all.choices > 0);
  allBox->setTristate(all.state() == Qt::PartiallyChecked);
  allBox->setCheckState(all.state());
}

QStringList PluginsPane::stagedOptionalPlugins() const
{
  QStringList names;
  for (int row = 0; row < list->count(); ++row) {
    const Package* package = packageOf(list->item(row));
    if (package != nullptr && !isRequired(*package) && list->item(row)->checkState() == Qt::Checked) {
      names.append(package->name);
    }
  }
  for (const Package& package : plugins) {
    if (!isListed(package) && installedNames.contains(package.name)) {
      names.append(package.name);
    }
  }
  return names;
}

QStringList PluginsPane::installedOptionalPlugins() const
{
  QStringList names;
  for (const Package& package : plugins) {
    if (!isRequired(package) && installedNames.contains(package.name)) {
      names.append(package.name);
    }
  }
  return names;
}

QStringList PluginsPane::chosenOptionalPlugins() const
{
  return stagedOptionalPlugins();
}

void PluginsPane::refreshButtons()
{
  const QStringList staged = stagedOptionalPlugins();
  const QStringList installed = installedOptionalPlugins();
  const bool hasChanges = QSet<QString>(staged.cbegin(), staged.cend()) != QSet<QString>(installed.cbegin(), installed.cend());
  applyButton->setVisible(isInstalled);
  resetButton->setVisible(true);
  applyButton->setEnabled(isInstalled && hasChanges && busyReason.isEmpty());
  applyButton->setToolTip(busyReason);
  resetButton->setEnabled(busyReason.isEmpty() && (isInstalled ? hasChanges : !staged.isEmpty()));
  notice->setText(plugins.isEmpty() ? QStringLiteral("This edition has no plugins.") : busyReason);
  notice->setVisible(!notice->text().isEmpty());
}

void PluginsPane::showHelp(const Package* package)
{
  help->setVisible(package != nullptr && package->screenshot.has_value());
  if (package == nullptr) {
    helpTitle->setText(QStringLiteral("Plugins"));
    helpRole->clear();
    helpDescription->setText(QStringLiteral("Select a plugin to see what it does."));
    setSecondary(helpDescription, true);
    helpScreenshot->clear();
    helpScreenshot->setVisible(false);
    return;
  }
  helpTitle->setText(package->label);
  const QString role = QStringLiteral("%1  %2  %3").arg(
    isRequired(*package) ? QStringLiteral("Required plugin") : QStringLiteral("Optional plugin"), dot(), package->category);
  helpRole->setText(role);
  helpDescription->setText(whatItDoes(*package));
  setSecondary(helpDescription, package->description.isEmpty());
  if (!package->screenshot) {
    helpScreenshot->clear();
    helpScreenshot->setVisible(false);
    return;
  }
  helpScreenshot->setVisible(true);
  if (screenshots.contains(package->name)) {
    helpScreenshot->setWordWrap(false);
    helpScreenshot->setPixmap(screenshots.value(package->name));
    return;
  }
  helpScreenshot->setPixmap(QPixmap());
  helpScreenshot->setWordWrap(true);
  if (screenshotProblems.contains(package->name)) {
    helpScreenshot->setText(QStringLiteral("The screenshot could not be loaded: %1").arg(screenshotProblems.value(package->name)));
    return;
  }
  helpScreenshot->setText(QStringLiteral("Loading screenshot..."));
  if (!screenshotRequested.value(package->name)) {
    screenshotRequested.insert(package->name, true);
    emit screenshotWanted(*package);
  }
}

void PluginsPane::showScreenshot(const QString& packageName, const QByteArray& image)
{
  QPixmap pixmap;
  if (!pixmap.loadFromData(image)) {
    showScreenshotProblem(packageName, QStringLiteral("the image could not be read"));
    return;
  }
  const qreal ratio = devicePixelRatioF();
  QPixmap scaled = pixmap.scaledToWidth(qRound((helpWidth - 2 * helpMargin) * ratio), Qt::SmoothTransformation);
  scaled.setDevicePixelRatio(ratio);
  screenshots.insert(packageName, scaled);
  const Package* shown = packageOf(list->currentItem());
  if (shown != nullptr && shown->name == packageName) {
    showHelp(shown);
  }
}

void PluginsPane::showScreenshotProblem(const QString& packageName, const QString& message)
{
  screenshotProblems.insert(packageName, message);
  const Package* shown = packageOf(list->currentItem());
  if (shown != nullptr && shown->name == packageName) {
    showHelp(shown);
  }
}
