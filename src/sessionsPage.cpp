#include "sessionsPage.h"

#include "sessionProcesses.h"

#include "darkTitleBar.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QPainter>
#include <QSpinBox>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTextLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {

const QString ownAccountLabel = QStringLiteral("Your Ammolite account");
const int cellMargin = 6;

// Lays the text out in lines no wider than width, breaking between words where it can and inside a word, such as a
// 32-letter login, where it must; returns the height of the lines.
qreal layOutWrapped(QTextLayout& layout, qreal width)
{
  QTextOption option;
  option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
  layout.setTextOption(option);
  layout.beginLayout();
  qreal height = 0;
  for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
    line.setLineWidth(width);
    line.setPosition(QPointF(0, height));
    height += line.height();
  }
  layout.endLayout();
  return height;
}

// Shows every cell's whole text, wrapped to its column, so no column cuts off a long login, character or state.
class WrappingDelegate : public QStyledItemDelegate {
public:
  explicit WrappingDelegate(QTableWidget* table) : QStyledItemDelegate(table), table(table) {}

  void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
  {
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    const QString text = item.text;
    item.text.clear();
    const QWidget* widget = item.widget;
    (widget != nullptr ? widget->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &item, painter, widget);
    const QRectF area = textArea(item);
    QTextLayout layout(text, item.font);
    const qreal height = layOutWrapped(layout, area.width());
    painter->save();
    painter->setPen(item.palette.color(item.state & QStyle::State_Selected ? QPalette::HighlightedText : QPalette::Text));
    layout.draw(painter, QPointF(area.left(), area.top() + (area.height() - height) / 2));
    painter->restore();
  }

  QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
  {
    const int width = table->columnWidth(index.column());
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    item.widget = table;
    item.rect = QRect(0, 0, width, table->rowHeight(index.row()));
    QTextLayout layout(item.text, option.font);
    const qreal height = layOutWrapped(layout, textArea(item).width());
    return QSize(width, int(std::ceil(height)) + 2 * cellMargin);
  }

private:
  static QRectF textArea(const QStyleOptionViewItem& item)
  {
    QRectF area = QRectF(item.rect).adjusted(cellMargin, cellMargin, -cellMargin, -cellMargin);
    if (item.features & QStyleOptionViewItem::HasCheckIndicator) {
      const QStyle* style = item.widget != nullptr ? item.widget->style() : QApplication::style();
      area.setLeft(style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, item.widget).right() + 1 + cellMargin);
    }
    return area;
  }

  QTableWidget* table;
};

QLabel* makeLabel(const QString& text, const char* role, QWidget* parent)
{
  auto* label = new QLabel(text, parent);
  if (role != nullptr) {
    label->setProperty(role, true);
  }
  label->setWordWrap(true);
  return label;
}

// Asks for one copy: a game, a server of it, a login for that server and, where the game takes one, a character.
std::optional<SessionCopy> askForCopy(const QList<SessionGameChoice>& choices, QWidget* parent)
{
  QDialog dialog(parent);
  dialog.setWindowTitle(QStringLiteral("Add a copy"));
  dialog.setMinimumWidth(520);
  auto* game = new QComboBox(&dialog);
  auto* server = new QComboBox(&dialog);
  auto* account = new QComboBox(&dialog);
  auto* character = new QLineEdit(&dialog);
  auto* problem = makeLabel(QString(), "secondary", &dialog);
  game->setAccessibleName(QStringLiteral("Copy game"));
  server->setAccessibleName(QStringLiteral("Copy server"));
  account->setAccessibleName(QStringLiteral("Copy account"));
  character->setAccessibleName(QStringLiteral("Copy character"));
  character->setPlaceholderText(QStringLiteral("Stop at character select"));
  for (const SessionGameChoice& choice : choices) {
    game->addItem(choice.label, choice.gameID);
  }
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Add"));
  auto* form = new QFormLayout;
  form->addRow(QStringLiteral("Game"), game);
  form->addRow(QStringLiteral("Server"), server);
  form->addRow(QStringLiteral("Login"), account);
  form->addRow(QStringLiteral("Character"), character);
  auto* layout = new QVBoxLayout(&dialog);
  layout->addLayout(form);
  layout->addWidget(problem);
  layout->addWidget(buttons);
  const auto chosenGame = [&]() -> const SessionGameChoice* {
    return game->currentIndex() < 0 ? nullptr : &choices[game->currentIndex()];
  };
  const auto chosenServer = [&]() -> const SessionServerChoice* {
    const SessionGameChoice* gameChoice = chosenGame();
    return gameChoice == nullptr || server->currentIndex() < 0 ? nullptr : &gameChoice->servers[server->currentIndex()];
  };
  const auto check = [&] {
    const SessionServerChoice* serverChoice = chosenServer();
    QString text;
    if (serverChoice == nullptr) {
      text = choices.isEmpty() ? QStringLiteral("Install a game first; copies start installed games.") : QStringLiteral("Choose a server.");
    } else if (account->count() == 0) {
      text = QStringLiteral("No login is saved for %1 yet. Save one on the game's page under Manage accounts.").arg(serverChoice->name);
    } else {
      text = sessionCharacterProblem(character->text());
    }
    problem->setText(text);
    buttons->button(QDialogButtonBox::Ok)->setEnabled(text.isEmpty());
  };
  const auto fillAccounts = [&] {
    account->clear();
    const SessionServerChoice* serverChoice = chosenServer();
    if (serverChoice != nullptr) {
      for (const QString& name : serverChoice->accounts) {
        account->addItem(name.isEmpty() ? ownAccountLabel : name, name);
      }
    }
    check();
  };
  const auto fillServers = [&] {
    server->clear();
    const SessionGameChoice* gameChoice = chosenGame();
    if (gameChoice != nullptr) {
      for (const SessionServerChoice& serverChoice : gameChoice->servers) {
        server->addItem(serverChoice.name);
      }
      character->setEnabled(gameChoice->takesCharacter);
      if (!gameChoice->takesCharacter) {
        character->clear();
        character->setPlaceholderText(QStringLiteral("This game stops at character select"));
      } else {
        character->setPlaceholderText(QStringLiteral("Stop at character select"));
      }
    }
    fillAccounts();
  };
  QObject::connect(game, &QComboBox::currentIndexChanged, &dialog, fillServers);
  QObject::connect(server, &QComboBox::currentIndexChanged, &dialog, fillAccounts);
  QObject::connect(character, &QLineEdit::textChanged, &dialog, check);
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  fillServers();
  applyDarkTitleBar(&dialog);
  if (dialog.exec() != QDialog::Accepted) {
    return std::nullopt;
  }
  return SessionCopy{chosenGame()->gameID, chosenServer()->name, account->currentData().toString(), character->text()};
}

}

SessionsPage::SessionsPage(QWidget* parent)
  : QWidget(parent),
    profileList(new QComboBox(this)),
    newButton(new QPushButton(QStringLiteral("New"), this)),
    renameButton(new QPushButton(QStringLiteral("Rename"), this)),
    deleteButton(new QPushButton(QStringLiteral("Delete"), this)),
    importButton(new QPushButton(QStringLiteral("Import from ThwargLauncher"), this)),
    copyTable(new QTableWidget(0, 5, this)),
    addButton(new QPushButton(QStringLiteral("Add copy"), this)),
    removeButton(new QPushButton(QStringLiteral("Remove copy"), this)),
    frontButton(new QPushButton(QStringLiteral("Bring to front"), this)),
    secondsApartBox(new QSpinBox(this)),
    arrangedBox(new QCheckBox(QStringLiteral("Share the screen: one game large, the others small beside it"), this)),
    smallScreenRow(new QWidget(this)),
    smallScreenBox(new QComboBox(smallScreenRow)),
    keptRunningBox(new QCheckBox(QStringLiteral("Start a copy again when it crashes, stops answering or loses its server"), this)),
    startTickedButton(new QPushButton(QStringLiteral("Start ticked"), this)),
    startButton(new QPushButton(QStringLiteral("Start all"), this)),
    stopButton(new QPushButton(QStringLiteral("Stop all"), this)),
    limitArea(new QWidget(this)),
    limitLayout(new QVBoxLayout(limitArea)),
    note(makeLabel(QString(), "secondary", this))
{
  auto* heading = makeLabel(QStringLiteral("Sessions"), "heading", this);
  auto* explanation = makeLabel(QStringLiteral("A profile is a set of copies of your installed games that start together, each on "
    "its own server with its own login, and if the game can, straight into the world as a character. Tick some of them to start only those."), "secondary", this);
  profileList->setAccessibleName(QStringLiteral("Profile"));
  newButton->setAccessibleName(QStringLiteral("New profile"));
  renameButton->setAccessibleName(QStringLiteral("Rename profile"));
  deleteButton->setAccessibleName(QStringLiteral("Delete profile"));
  copyTable->setAccessibleName(QStringLiteral("Copies"));
  copyTable->setHorizontalHeaderLabels({QStringLiteral("Game"), QStringLiteral("Server"), QStringLiteral("Login"),
    QStringLiteral("Character"), QStringLiteral("State")});
  copyTable->setItemDelegate(new WrappingDelegate(copyTable));
  copyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  copyTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  copyTable->verticalHeader()->hide();
  connect(copyTable->horizontalHeader(), &QHeaderView::sectionResized, copyTable, [this] { copyTable->resizeRowsToContents(); });
  copyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
  copyTable->setSelectionMode(QAbstractItemView::SingleSelection);
  copyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  secondsApartBox->setAccessibleName(QStringLiteral("Seconds apart"));
  secondsApartBox->setRange(1, 120);
  secondsApartBox->setSuffix(QStringLiteral(" s apart"));
  arrangedBox->setToolTip(QStringLiteral("Click a small game, or press Ctrl+Alt+Page Down or Page Up, and it trades places with the "
    "large one. The games go on drawing at full size, so nothing in them changes."));
  keptRunningBox->setToolTip(QStringLiteral("A copy you close stays closed. A game that has not answered for two minutes is ended "
    "first. After three times in ten minutes Ankh leaves a copy alone."));
  smallScreenBox->setAccessibleName(QStringLiteral("Screen of the small games"));
  auto* smallScreenLayout = new QHBoxLayout(smallScreenRow);
  smallScreenLayout->setContentsMargins(28, 0, 0, 0);
  smallScreenLayout->setSpacing(8);
  smallScreenLayout->addWidget(new QLabel(QStringLiteral("Small ones"), smallScreenRow));
  smallScreenLayout->addWidget(smallScreenBox);
  smallScreenLayout->addStretch(1);
  startButton->setObjectName(QStringLiteral("primary"));
  limitLayout->setContentsMargins(0, 0, 0, 0);
  limitLayout->setSpacing(4);

  auto* profileRow = new QHBoxLayout;
  profileRow->setSpacing(8);
  profileRow->addWidget(new QLabel(QStringLiteral("Profile"), this));
  profileRow->addWidget(profileList, 1);
  profileRow->addWidget(newButton);
  profileRow->addWidget(renameButton);
  profileRow->addWidget(deleteButton);
  profileRow->addWidget(importButton);
  importButton->hide();
  auto* copyRow = new QHBoxLayout;
  copyRow->setSpacing(8);
  copyRow->addWidget(addButton);
  copyRow->addWidget(removeButton);
  copyRow->addWidget(frontButton);
  copyRow->addStretch(1);
  auto* startRow = new QHBoxLayout;
  startRow->setSpacing(8);
  startRow->addWidget(new QLabel(QStringLiteral("Start copies"), this));
  startRow->addWidget(secondsApartBox);
  startRow->addStretch(1);
  startRow->addWidget(stopButton);
  startRow->addWidget(startTickedButton);
  startRow->addWidget(startButton);
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(28, 20, 28, 20);
  layout->setSpacing(12);
  layout->addWidget(heading);
  layout->addWidget(explanation);
  layout->addLayout(profileRow);
  layout->addWidget(copyTable, 1);
  layout->addLayout(copyRow);
  layout->addWidget(limitArea);
  layout->addWidget(arrangedBox);
  layout->addWidget(smallScreenRow);
  layout->addWidget(keptRunningBox);
  layout->addLayout(startRow);
  layout->addWidget(note);

  connect(profileList, &QComboBox::currentIndexChanged, this, [this] {
    showSelectedProfile();
    emit profileSelected(selectedProfile());
  });
  connect(newButton, &QPushButton::clicked, this, &SessionsPage::newProfile);
  connect(renameButton, &QPushButton::clicked, this, &SessionsPage::renameProfile);
  connect(deleteButton, &QPushButton::clicked, this, &SessionsPage::deleteProfile);
  connect(importButton, &QPushButton::clicked, this, &SessionsPage::importRequested);
  connect(addButton, &QPushButton::clicked, this, &SessionsPage::addCopy);
  connect(removeButton, &QPushButton::clicked, this, &SessionsPage::removeCopy);
  connect(copyTable, &QTableWidget::itemSelectionChanged, this, &SessionsPage::updateButtons);
  connect(frontButton, &QPushButton::clicked, this, [this] {
    emit bringToFrontRequested(selectedProfile(), copyTable->currentRow());
  });
  connect(startButton, &QPushButton::clicked, this, [this] { emit startRequested(selectedProfile(), false); });
  connect(startTickedButton, &QPushButton::clicked, this, [this] { emit startRequested(selectedProfile(), true); });
  connect(copyTable, &QTableWidget::cellChanged, this, [this](int row, int column) {
    if (column == 0) {
      takeTick(row);
    }
  });
  connect(stopButton, &QPushButton::clicked, this, [this] { emit stopAllRequested(selectedProfile()); });
  connect(secondsApartBox, &QSpinBox::valueChanged, this, &SessionsPage::secondsApartChanged);
  connect(arrangedBox, &QCheckBox::toggled, this, [this](bool isChecked) { emit arrangedChanged(selectedProfile(), isChecked); });
  connect(smallScreenBox, &QComboBox::activated, this, [this] { emit smallScreenChanged(selectedProfile(), smallScreenBox->currentData().toString()); });
  connect(keptRunningBox, &QCheckBox::toggled, this, [this](bool isChecked) { emit keptRunningChanged(selectedProfile(), isChecked); });
  updateButtons();
}

void SessionsPage::setProfiles(const QList<SessionProfile>& newProfiles, const QString& selected)
{
  profiles = newProfiles;
  const QSignalBlocker blocker(profileList);
  profileList->clear();
  for (const SessionProfile& profile : profiles) {
    profileList->addItem(profile.name);
  }
  const int index = profileList->findText(selected);
  profileList->setCurrentIndex(index >= 0 ? index : (profiles.isEmpty() ? -1 : 0));
  showSelectedProfile();
}

void SessionsPage::setChoices(const QList<SessionGameChoice>& newChoices)
{
  choices = newChoices;
  showSelectedProfile();
}

void SessionsPage::setCopyStatuses(const QStringList& statuses)
{
  copyStatuses = statuses;
  for (int row = 0; row < copyTable->rowCount(); row++) {
    auto* item = copyTable->item(row, 4);
    if (item != nullptr) {
      item->setText(row < copyStatuses.size() ? copyStatuses[row] : QString());
      item->setToolTip(item->text());
    }
  }
}

void SessionsPage::setLimits(const QMap<QString, int>& limits, const QStringList& overriddenServers)
{
  if (limits == shownLimits && overriddenServers == shownOverrides) {
    return;
  }
  shownLimits = limits;
  shownOverrides = overriddenServers;
  while (QLayoutItem* item = limitLayout->takeAt(0)) {
    delete item->widget();
    delete item;
  }
  for (auto limit = limits.begin(); limit != limits.end(); ++limit) {
    const QString server = limit.key();
    limitLayout->addWidget(makeLabel(QStringLiteral("%1 allows %2 %3 at once, from the community's server list.").arg(server)
      .arg(limit.value()).arg(limit.value() == 1 ? QStringLiteral("copy") : QStringLiteral("copies")), nullptr, limitArea));
    auto* override = new QCheckBox(QStringLiteral("Let me start more copies than %1 allows").arg(server), limitArea);
    override->setAccessibleName(QStringLiteral("Override %1 limit").arg(server));
    override->setChecked(overriddenServers.contains(server));
    limitLayout->addWidget(override);
    auto* nudge = makeLabel(QStringLiteral("This server's owners asked players to run at most %1 %2 at once. Ankh will let you run "
      "more, but the server may refuse or ban accounts that go over.").arg(limit.value())
      .arg(limit.value() == 1 ? QStringLiteral("copy") : QStringLiteral("copies")), "secondary", limitArea);
    nudge->setVisible(override->isChecked());
    limitLayout->addWidget(nudge);
    connect(override, &QCheckBox::toggled, this, [this, server, nudge](bool isChecked) {
      nudge->setVisible(isChecked);
      emit limitOverrideChanged(server, isChecked);
    });
  }
  limitArea->setVisible(!limits.isEmpty());
}

void SessionsPage::setNote(const QString& text)
{
  note->setText(text);
}

void SessionsPage::setSecondsApart(int seconds)
{
  const QSignalBlocker blocker(secondsApartBox);
  secondsApartBox->setValue(seconds);
}

void SessionsPage::setImportOffered(bool isOffered)
{
  importButton->setVisible(isOffered);
}

QString SessionsPage::selectedProfile() const
{
  return profileList->currentText();
}

int SessionsPage::secondsApart() const
{
  return secondsApartBox->value();
}

int SessionsPage::selectedIndex() const
{
  return profileList->currentIndex();
}

QString SessionsPage::copyGameLabel(const SessionCopy& copy) const
{
  for (const SessionGameChoice& choice : choices) {
    if (choice.gameID == copy.gameID) {
      return QStringLiteral("%1 (%2)").arg(choice.title, copy.server);
    }
  }
  return QStringLiteral("%1 (not installed)").arg(copy.gameID);
}

void SessionsPage::showSelectedProfile()
{
  const QSignalBlocker tableBlocker(copyTable);
  copyTable->setRowCount(0);
  const int index = selectedIndex();
  if (index >= 0) {
    const SessionProfile& profile = profiles[index];
    copyTable->setRowCount(profile.copies.size());
    for (int row = 0; row < profile.copies.size(); row++) {
      const SessionCopy& copy = profile.copies[row];
      const QStringList cells = {copyGameLabel(copy), copy.server, copy.account.isEmpty() ? ownAccountLabel : copy.account,
        copy.character.isEmpty() ? QStringLiteral("Character select") : copy.character,
        row < copyStatuses.size() ? copyStatuses[row] : QString()};
      for (int column = 0; column < cells.size(); column++) {
        auto* cell = new QTableWidgetItem(cells[column]);
        cell->setToolTip(cells[column]);
        if (column == 0) {
          cell->setCheckState(copy.isTicked ? Qt::Checked : Qt::Unchecked);
        }
        copyTable->setItem(row, column, cell);
      }
    }
  }
  updateButtons();
}

// The table is not rebuilt here: the item whose change this is would be deleted under it.
void SessionsPage::takeTick(int row)
{
  SessionCopy& copy = profiles[selectedIndex()].copies[row];
  const bool isTicked = copyTable->item(row, 0)->checkState() == Qt::Checked;
  if (copy.isTicked == isTicked) {
    return;
  }
  copy.isTicked = isTicked;
  updateButtons();
  emit copyTicked(selectedProfile(), row, isTicked);
}

void SessionsPage::updateButtons()
{
  const bool hasProfile = selectedIndex() >= 0;
  const QSignalBlocker blocker(keptRunningBox);
  const QSignalBlocker arrangedBlocker(arrangedBox);
  arrangedBox->setEnabled(hasProfile);
  arrangedBox->setChecked(hasProfile && profiles[selectedIndex()].isArranged);
  showSmallScreens();
  keptRunningBox->setEnabled(hasProfile);
  keptRunningBox->setChecked(hasProfile && profiles[selectedIndex()].isKeptRunning);
  const bool hasCopies = hasProfile && !profiles[selectedIndex()].copies.isEmpty();
  const bool hasRow = hasProfile && copyTable->currentRow() >= 0 && !copyTable->selectedItems().isEmpty();
  renameButton->setEnabled(hasProfile);
  deleteButton->setEnabled(hasProfile);
  addButton->setEnabled(hasProfile);
  removeButton->setEnabled(hasRow);
  frontButton->setEnabled(hasRow);
  const qsizetype tickedCount = !hasProfile ? 0 : std::count_if(profiles[selectedIndex()].copies.begin(), profiles[selectedIndex()].copies.end(),
    [](const SessionCopy& copy) { return copy.isTicked; });
  startTickedButton->setText(tickedCount == 0 ? QStringLiteral("Start ticked") : QStringLiteral("Start %1 ticked").arg(tickedCount));
  startTickedButton->setEnabled(tickedCount > 0);
  startButton->setEnabled(hasCopies);
  stopButton->setEnabled(hasCopies);
}

// Asked for only where there is a choice, or where a chosen screen is not connected at the moment.
void SessionsPage::showSmallScreens()
{
  const SessionProfile* const profile = selectedIndex() < 0 ? nullptr : &profiles[selectedIndex()];
  const QList<ScreenArea> screens = connectedScreens();
  smallScreenRow->setVisible(profile != nullptr && profile->isArranged && (screens.size() > 1 || !profile->smallScreen.isEmpty()));
  smallScreenBox->clear();
  smallScreenBox->addItem(QStringLiteral("Beside the large one"), QString());
  for (const ScreenArea& screen : screens) {
    smallScreenBox->addItem(QStringLiteral("On %1 (%2 x %3)").arg(screen.name).arg(screen.whole.width()).arg(screen.whole.height()), screen.name);
  }
  if (profile == nullptr) {
    return;
  }
  if (smallScreenBox->findData(profile->smallScreen) < 0) {
    smallScreenBox->addItem(QStringLiteral("On %1 (not connected)").arg(profile->smallScreen), profile->smallScreen);
  }
  smallScreenBox->setCurrentIndex(smallScreenBox->findData(profile->smallScreen));
}

void SessionsPage::newProfile()
{
  bool isOk = false;
  const QString name = QInputDialog::getText(this, QStringLiteral("New profile"), QStringLiteral("Name"), QLineEdit::Normal, QString(), &isOk);
  if (!isOk) {
    return;
  }
  const SessionProfile profile{name, {}};
  const QString problem = sessionProfileProblem(profile, profiles);
  if (!problem.isEmpty()) {
    QMessageBox::warning(this, QStringLiteral("New profile"), problem);
    return;
  }
  QList<SessionProfile> edited = profiles;
  edited.append(profile);
  emit profilesEdited(edited, name);
}

void SessionsPage::renameProfile()
{
  const int index = selectedIndex();
  bool isOk = false;
  const QString name = QInputDialog::getText(this, QStringLiteral("Rename profile"), QStringLiteral("Name"), QLineEdit::Normal,
    profiles[index].name, &isOk);
  if (!isOk || name == profiles[index].name) {
    return;
  }
  QList<SessionProfile> others = profiles;
  SessionProfile profile = others.takeAt(index);
  profile.name = name;
  const QString problem = sessionProfileProblem(profile, others);
  if (!problem.isEmpty()) {
    QMessageBox::warning(this, QStringLiteral("Rename profile"), problem);
    return;
  }
  QList<SessionProfile> edited = profiles;
  edited[index] = profile;
  emit profilesEdited(edited, name);
}

void SessionsPage::deleteProfile()
{
  const int index = selectedIndex();
  if (QMessageBox::question(this, QStringLiteral("Delete profile"), QStringLiteral("Delete the profile %1? Copies it started keep running.")
      .arg(profiles[index].name)) != QMessageBox::Yes) {
    return;
  }
  QList<SessionProfile> edited = profiles;
  edited.removeAt(index);
  emit profilesEdited(edited, edited.isEmpty() ? QString() : edited.first().name);
}

void SessionsPage::addCopy()
{
  const std::optional<SessionCopy> copy = askForCopy(choices, this);
  if (!copy) {
    return;
  }
  QList<SessionProfile> edited = profiles;
  edited[selectedIndex()].copies.append(*copy);
  emit profilesEdited(edited, selectedProfile());
}

void SessionsPage::removeCopy()
{
  QList<SessionProfile> edited = profiles;
  edited[selectedIndex()].copies.removeAt(copyTable->currentRow());
  emit profilesEdited(edited, selectedProfile());
}
