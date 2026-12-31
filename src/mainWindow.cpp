#include "mainWindow.h"

#include "accountView.h"
#include "appVersion.h"
#include "captionButton.h"
#include "cleanStart.h"
#include "communityServerFeed.h"
#include "communityServers.h"
#include "edgeGrain.h"
#include "fatal.h"
#include "gameCatalog.h"
#include "gameLoginDialog.h"
#include "gameLoginStore.h"
#include "gamePage.h"
#include "icons.h"
#include "installSheet.h"
#include "libraryPane.h"
#include "settingsPage.h"
#include "settingsPane.h"
#include "sessionHealing.h"
#include "sessionLayout.h"
#include "sessionProcesses.h"
#include "sessionsPage.h"
#include "signInDialog.h"
#include "thwargLauncherImport.h"
#include "updateOffer.h"
#include "turbineLauncher.h"
#include "updateSheet.h"
#include "userMenuButton.h"
#include "windowControls.h"

#include <QElapsedTimer>
#include <QMessageBox>
#include <algorithm>
#include <memory>
#include <QAbstractScrollArea>
#include <QDesktopServices>
#include <QFrame>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QNetworkAccessManager>
#include <QLocale>
#include <QProcess>
#include <QSaveFile>
#include <QUrl>
#include <QPushButton>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QSvgWidget>
#include <QSysInfo>
#include <QVBoxLayout>
#include <QWinEventNotifier>
#include <QWindow>

#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>

namespace {

constexpr int minimumSidebarWidth = 300;
constexpr int maximumSidebarWidth = 420;
constexpr int defaultSidebarWidth = 360;
constexpr int headerHeight = 84;
constexpr int resizeBorder = 6;
const QString signedOutName = QStringLiteral("Sign in");
constexpr const char* defaultServiceAddress = "https://ammolite.unseencolor.com:1996";

QUrl serviceUrl(const QSettings& settings)
{
  return validatedServiceUrl(settings.value(QStringLiteral("ammolite/url"), QString::fromLatin1(defaultServiceAddress)).toString());
}

QString libraryRootFrom(const QSettings& settings)
{
  const QString root = settings.value(QStringLiteral("library/root"), defaultLibraryRoot()).toString();
  const QString problem = libraryRootProblem(root);
  if (!problem.isEmpty()) {
    fatal(QStringLiteral("%1 (%2)").arg(problem, QDir::toNativeSeparators(settings.fileName())));
  }
  return root;
}

}

SplitHandle::SplitHandle(QWidget* parent)
  : QWidget(parent)
{
  setFixedWidth(5);
  setCursor(Qt::SizeHorCursor);
}

void SplitHandle::setLineColor(const QColor& color)
{
  lineColor = color;
  update();
}

void SplitHandle::paintEvent(QPaintEvent*)
{
  QPainter painter(this);
  painter.fillRect(rect(), palette().window());
  painter.fillRect(QRect(0, 0, 1, height()), lineColor);
}

void SplitHandle::mouseMoveEvent(QMouseEvent* event)
{
  if (event->buttons() & Qt::LeftButton) {
    emit dragged(event->globalPosition().toPoint().x());
  }
}

MainWindow::MainWindow()
  : settings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("AmmolitePreservation"), QStringLiteral("Ankh")),
    client(new AmmoliteClient(serviceUrl(settings), QString::fromLatin1(appVersion), this)),
    tokenStore(QStringLiteral("Ankh/AmmolitePreservation/apiToken")),
    signInDialog(new SignInDialog(this)),
    windowControls(new WindowControls(this)),
    edgeGrain(new EdgeGrain(this)),
    sidebar(new QWidget(this)),
    handle(new SplitHandle(this)),
    wordmarkImage(new QSvgWidget(QStringLiteral(":/ankhWordmarkGold.svg"), this)),
    leftStack(new QStackedWidget(this)),
    mainStack(new QStackedWidget(this)),
    libraryPane(new LibraryPane(settings, this)),
    settingsPane(new SettingsPane(this)),
    gamePage(new GamePage(this)),
    settingsPage(new SettingsPage(serviceUrl(settings).toString(), libraryRootFrom(settings),
      settings.value(QStringLiteral("plugins/showResearch"), false).toBool(), this)),
    libraryNavigation(new QPushButton(QStringLiteral("Library"), this)),
    settingsButton(new QPushButton(QStringLiteral("Settings"), this)),
    activityButton(new QPushButton(QStringLiteral("Activity"), this)),
    userMenuButton(new UserMenuButton(signedOutName, this)),
    signInAction(new QAction(QStringLiteral("Sign in"), this)),
    signOutAction(new QAction(QStringLiteral("Sign out"), this))
{
  setWindowTitle(QStringLiteral("Ankh"));
  setWindowIcon(QIcon(QStringLiteral(":/ankh.ico")));
  setMinimumSize(1180, 760);
  desiredSize = settings.value(QStringLiteral("window/size"), QSize(1600, 1000)).toSize();
  resize(desiredSize);
  winId();

  sidebar->setObjectName(QStringLiteral("sidebar"));
  auto* sidebarHeader = new QWidget(sidebar);
  sidebarHeader->setObjectName(QStringLiteral("sidebarHeader"));
  sidebarHeader->setFixedHeight(headerHeight);
  wordmarkImage->setFixedSize(198, 51);
  wordmarkImage->setAccessibleName(QStringLiteral("Ankh"));
  auto* sidebarHeaderLayout = new QHBoxLayout(sidebarHeader);
  sidebarHeaderLayout->setContentsMargins(26, 0, 20, 0);
  sidebarHeaderLayout->addWidget(wordmarkImage);
  sidebarHeaderLayout->addStretch(1);

  leftStack->addWidget(libraryPane);
  leftStack->addWidget(settingsPane);

  settingsButton->setProperty("footer", true);
  settingsButton->setIconSize(QSize(22, 22));
  activityButton->setIconSize(QSize(22, 22));
  activityButton->setProperty("footer", true);
  activityButton->setEnabled(false);
  activityButton->setToolTip(QStringLiteral("Activity is not built yet."));
  auto* foot = new QWidget(sidebar);
  foot->setObjectName(QStringLiteral("sidebarFoot"));
  foot->setFixedHeight(100);
  auto* footDivider = new QFrame(foot);
  footDivider->setObjectName(QStringLiteral("divider"));
  footDivider->setFixedHeight(1);
  auto* footLine = new QHBoxLayout;
  footLine->setContentsMargins(24, 0, 24, 0);
  footLine->addWidget(footDivider);
  auto* footRow = new QHBoxLayout;
  footRow->setContentsMargins(26, 0, 24, 0);
  footRow->setSpacing(56);
  footRow->addWidget(settingsButton);
  footRow->addWidget(activityButton);
  footRow->addStretch(1);
  auto* footLayout = new QVBoxLayout(foot);
  footLayout->setContentsMargins(0, 0, 0, 0);
  footLayout->setSpacing(0);
  footLayout->addLayout(footLine);
  footLayout->addLayout(footRow, 1);

  auto* sidebarLayout = new QVBoxLayout(sidebar);
  sidebarLayout->setContentsMargins(0, 0, 0, 0);
  sidebarLayout->setSpacing(0);
  sidebarLayout->addWidget(sidebarHeader);
  sidebarLayout->addWidget(leftStack, 1);
  sidebarLayout->addWidget(foot);

  sessionsPage = new SessionsPage(this);
  sessionsNavigation = new QPushButton(QStringLiteral("Sessions"), this);
  sessionsNavigation->setProperty("navigation", true);
  sessionsNavigation->setCheckable(true);
  sessionsNavigation->setFixedHeight(headerHeight - 16);
  libraryNavigation->setProperty("navigation", true);
  libraryNavigation->setCheckable(true);
  libraryNavigation->setChecked(true);
  libraryNavigation->setFixedHeight(headerHeight - 16);
  auto* mainHeader = new QWidget(this);
  mainHeader->setObjectName(QStringLiteral("header"));
  mainHeader->setFixedHeight(headerHeight);
  auto* mainHeaderLayout = new QHBoxLayout(mainHeader);
  mainHeaderLayout->setContentsMargins(22, 10, 22, 6);
  mainHeaderLayout->setSpacing(8);
  mainHeaderLayout->addWidget(libraryNavigation);
  mainHeaderLayout->addWidget(sessionsNavigation);
  mainHeaderLayout->addStretch(1);
  mainHeaderLayout->addWidget(userMenuButton, 0, Qt::AlignBottom);

  auto* emptyLibrary = new QLabel(QStringLiteral("Select a game"), this);
  emptyLibrary->setProperty("secondary", true);
  emptyLibrary->setAlignment(Qt::AlignCenter);
  mainStack->addWidget(emptyLibrary);
  mainStack->addWidget(gamePage);
  mainStack->addWidget(settingsPage);
  mainStack->addWidget(sessionsPage);

  auto* mainColumn = new QVBoxLayout;
  mainColumn->setContentsMargins(0, 0, 0, 0);
  mainColumn->setSpacing(0);
  mainColumn->addWidget(mainHeader);
  mainColumn->addWidget(mainStack, 1);

  auto* layout = new QHBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addWidget(sidebar);
  layout->addWidget(handle);
  layout->addLayout(mainColumn, 1);

  setSidebarWidth(settings.value(QStringLiteral("window/sidebarWidth"), defaultSidebarWidth).toInt());
  applyPalette();
  placeWindowControls();

  auto* userMenu = new QMenu(userMenuButton);
  signOutAction->setVisible(false);
  userMenu->addAction(signInAction);
  userMenu->addAction(signOutAction);
  userMenu->addSeparator();
  connect(signInAction, &QAction::triggered, this, [this] { openSignIn(QString(), false); });
  connect(signOutAction, &QAction::triggered, client, &AmmoliteClient::signOut);
  connect(userMenu->addAction(QStringLiteral("Settings")), &QAction::triggered, this, [this] { showSettings(0); });
  connect(userMenu->addAction(QStringLiteral("Attributions")), &QAction::triggered, this, [this] { showSettings(3); });
  connect(userMenuButton, &QPushButton::clicked, this, [this, userMenu] {
    userMenu->exec(userMenuButton->mapToGlobal(QPoint(userMenuButton->width() - userMenu->sizeHint().width(), userMenuButton->height())));
  });

  connect(windowControls, &WindowControls::minimizeRequested, this, &QWidget::showMinimized);
  connect(windowControls, &WindowControls::maximizeRequested, this, [this] {
    if (isMaximized()) {
      showNormal();
    } else {
      showMaximized();
    }
  });
  connect(windowControls, &WindowControls::closeRequested, this, &QWidget::close);
  connect(windowControls, &WindowControls::resized, this, &MainWindow::placeWindowControls);
  connect(handle, &SplitHandle::dragged, this, [this](int globalX) {
    setSidebarWidth(globalX - mapToGlobal(QPoint(0, 0)).x());
  });
  connect(libraryNavigation, &QPushButton::clicked, this, &MainWindow::showLibrary);
  connect(sessionsNavigation, &QPushButton::clicked, this, &MainWindow::showSessions);
  {
    QString problem;
    const std::optional<QList<SessionProfile>> saved = readSessionProfiles(settings.value(QStringLiteral("sessions/profiles")).toByteArray(), problem);
    if (!saved) {
      fatal(QStringLiteral("Ankh's saved session profiles cannot be read: %1.").arg(problem));
    }
    sessionProfiles = *saved;
  }
  sessionsPage->setSecondsApart(settings.value(QStringLiteral("sessions/secondsApart"), 4).toInt());
  sessionsPage->setProfiles(sessionProfiles, settings.value(QStringLiteral("sessions/selected")).toString());
  connect(sessionsPage, &SessionsPage::profilesEdited, this, &MainWindow::saveSessionProfiles);
  connect(sessionsPage, &SessionsPage::profileSelected, this, [this](const QString& name) {
    settings.setValue(QStringLiteral("sessions/selected"), name);
    refreshSessionStates();
  });
  connect(sessionsPage, &SessionsPage::secondsApartChanged, this, [this](int seconds) {
    settings.setValue(QStringLiteral("sessions/secondsApart"), seconds);
  });
  connect(sessionsPage, &SessionsPage::arrangedChanged, this, [this](const QString& profileName, bool isArranged) {
    QList<SessionProfile> edited = sessionProfiles;
    for (SessionProfile& profile : edited) {
      if (profile.name == profileName) {
        profile.isArranged = isArranged;
      }
    }
    saveSessionProfiles(edited, profileName);
  });
  connect(sessionsPage, &SessionsPage::smallScreenChanged, this, [this](const QString& profileName, const QString& screen) {
    QList<SessionProfile> edited = sessionProfiles;
    for (SessionProfile& profile : edited) {
      if (profile.name == profileName) {
        profile.smallScreen = screen;
      }
    }
    saveSessionProfiles(edited, profileName);
  });
  connect(sessionsPage, &SessionsPage::keptRunningChanged, this, [this](const QString& profileName, bool isKeptRunning) {
    QList<SessionProfile> edited = sessionProfiles;
    for (SessionProfile& profile : edited) {
      if (profile.name == profileName) {
        profile.isKeptRunning = isKeptRunning;
      }
    }
    saveSessionProfiles(edited, profileName);
  });
  connect(sessionsPage, &SessionsPage::limitOverrideChanged, this, [this](const QString& server, bool isOverridden) {
    QStringList overridden = settings.value(QStringLiteral("sessions/limitOverrides")).toStringList();
    overridden.removeAll(server);
    if (isOverridden) {
      overridden.append(server);
    }
    settings.setValue(QStringLiteral("sessions/limitOverrides"), overridden);
  });
  connect(sessionsPage, &SessionsPage::importRequested, this,
    [this] { importThwargLauncher(ThwargLauncherReason::button); });
  listenForImportRequests();
  connect(sessionsPage, &SessionsPage::copyTicked, this, [this](const QString& profileName, int copyIndex, bool isTicked) {
    for (SessionProfile& profile : sessionProfiles) {
      if (profile.name == profileName) {
        profile.copies[copyIndex].isTicked = isTicked;
      }
    }
    settings.setValue(QStringLiteral("sessions/profiles"), writeSessionProfiles(sessionProfiles));
  });
  connect(sessionsPage, &SessionsPage::startRequested, this, &MainWindow::startSessionProfile);
  connect(sessionsPage, &SessionsPage::stopAllRequested, this, &MainWindow::stopSessionProfile);
  connect(sessionsPage, &SessionsPage::bringToFrontRequested, this, &MainWindow::bringSessionCopyToFront);
  sessionTimer.setInterval(2000);
  connect(&sessionTimer, &QTimer::timeout, this, [this] {
    healSessions();
    askSessions();
    refreshSessionStates();
  });
  sessionClock.start();
  startQueueTimer.setInterval(500);
  arrangeTimer.setInterval(200);
  connect(&arrangeTimer, &QTimer::timeout, this, &MainWindow::arrangeSessionWindows);
  arrangeTimer.start();
  connect(&startQueueTimer, &QTimer::timeout, this, &MainWindow::advanceStartQueue);
  sessionTimer.start();
  connect(settingsButton, &QPushButton::clicked, this, [this] { showSettings(0); });
  connect(settingsPane, &SettingsPane::sectionSelected, settingsPage, &SettingsPage::showSection);
  connect(settingsPage, &SettingsPage::updateCheckRequested, this, &MainWindow::checkManifest);
  connect(settingsPage, &SettingsPage::libraryRootChangeRequested, this, &MainWindow::chooseLibraryRoot);
  gamePage->setResearchPluginsShown(settings.value(QStringLiteral("plugins/showResearch"), false).toBool());
  connect(settingsPage, &SettingsPage::researchPluginsShownChanged, this, [this](bool isShown) {
    settings.setValue(QStringLiteral("plugins/showResearch"), isShown);
    gamePage->setResearchPluginsShown(isShown);
  });
  connect(gamePage, &GamePage::installRequested, this, &MainWindow::startInstall);
  connect(gamePage, &GamePage::updateRequested, this, &MainWindow::startUpdate);
  connect(gamePage, &GamePage::pluginsApplyRequested, this, &MainWindow::startPluginChange);
  connect(gamePage, &GamePage::launchRequested, this, &MainWindow::startLaunch);
  connect(gamePage, &GamePage::manageLoginsRequested, this, [this](const Game& game) {
    if (!game.isAttached && gamePage->isCommunityServerChosen()) {
      GameLoginDialog dialog(game, gamePage->selectedRealm(), this);
      dialog.exec();
      refreshCommunityChoices();
      return;
    }
    GameLoginDialog dialog(game, this);
    dialog.exec();
    refreshAttachedChoices();
  });
  connect(gamePage, &GamePage::realmChosen, this, [this](const Game& game, const QString& world) {
    if (game.isAttached) {
      settings.setValue(QStringLiteral("attached/%1/world").arg(game.id), world);
      return;
    }
    settings.setValue(QStringLiteral("community/%1/server").arg(game.id), world);
    refreshCommunityChoices();
  });
  connect(gamePage, &GamePage::accountChosen, this, [this](const Game& game, const QString& username) {
    if (game.isAttached) {
      settings.setValue(QStringLiteral("attached/%1/account").arg(game.id), username);
      return;
    }
    settings.setValue(QStringLiteral("community/%1/accounts/%2").arg(game.id,
      QString::fromLatin1(QUrl::toPercentEncoding(gamePage->selectedRealm()))), username);
  });
  communityFeed = new CommunityServerFeed(new QNetworkAccessManager(this), this);
  connect(communityFeed, &CommunityServerFeed::changed, this, [this] {
    refreshCommunityChoices();
    if (sessionsNavigation->isChecked()) {
      refreshSessionChoices();
    }
  });
  connect(gamePage, &GamePage::communityRefreshRequested, this, [this](const Game& game) {
    const CommunityServerSource* source = communityServerSourceFor(game.title, game.variant);
    if (source != nullptr) {
      communityFeed->refresh(*source);
      refreshCommunityChoices();
    }
  });
  launcher = new TurbineLauncher(new QNetworkAccessManager(this), this);
  connect(launcher, &TurbineLauncher::worldsListed, this, [this](const QList<TurbineWorld>& worlds) {
    QStringList names;
    for (const TurbineWorld& world : worlds) {
      names.append(world.name);
    }
    attachedWorlds.insert(listingWorldsGameId, names);
    listingWorldsGameId.clear();
    refreshAttachedChoices();
  });
  connect(launcher, &TurbineLauncher::statusChanged, gamePage, [this](const QString& text) {
    if (shownGame.id == launchingGameId) {
      gamePage->showLaunchStatus(text);
    }
  });
  connect(launcher, &TurbineLauncher::failed, this, [this](const QString& message) {
    if (!listingWorldsGameId.isEmpty()) {
      attachedWorldProblems.insert(listingWorldsGameId, QStringLiteral("Could not list the worlds: %1").arg(message));
      listingWorldsGameId.clear();
      refreshAttachedChoices();
      return;
    }
    const QString gameId = launchingGameId;
    launchingGameId.clear();
    installNotes.insert(gameId, QStringLiteral("Could not start the game: %1").arg(message));
    if (shownGame.id == gameId) {
      gamePage->showLaunchStatus(QString());
      refreshInstallState();
    }
  });
  connect(launcher, &TurbineLauncher::launchReady, this, [this](const QString& executable, const QStringList& arguments) {
    const QString gameId = launchingGameId;
    launchingGameId.clear();
    const Receipt* receipt = receiptFor(shownGame);
    if (shownGame.id != gameId || receipt == nullptr) {
      return;
    }
    const QString program = QDir(receipt->folder).filePath(shownGame.executable);
    QString note;
    if (QFileInfo(program).fileName().compare(executable, Qt::CaseInsensitive) != 0) {
      note = QStringLiteral("The game's launcher names the client %1, but the edition's executable is %2.").arg(executable, QFileInfo(program).fileName());
    } else if (qint64 processID = 0; !QProcess::startDetached(program, arguments, receipt->folder, &processID)) {
      note = QStringLiteral("Could not start %1.").arg(QDir::toNativeSeparators(program));
    } else {
      letGameTakeForeground(processID);
      note = QStringLiteral("Started %1 as %2 on %3.").arg(shownGame.title, gamePage->selectedAccount(), gamePage->selectedRealm());
    }
    installNotes.insert(gameId, note);
    gamePage->showLaunchStatus(QString());
    refreshInstallState();
  });
  connect(gamePage, &GamePage::screenshotWanted, this, [this](const Package& package) {
    client->loadScreenshot(package.name, *package.screenshot,
      QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)).filePath(QStringLiteral("screenshots")));
  });
  connect(client, &AmmoliteClient::screenshotLoaded, gamePage,
    [this](const QString& packageName, const QString&, const QByteArray& image) { gamePage->showScreenshot(packageName, image); });
  connect(client, &AmmoliteClient::screenshotFailed, gamePage, &GamePage::showScreenshotProblem);
  connect(gamePage, &GamePage::updateCheckRequested, this, &MainWindow::checkManifest);
  connect(gamePage, &GamePage::cancelRequested, this, [this] {
    if (installJob != nullptr) {
      installJob->cancel();
    }
  });
  connect(libraryPane, &LibraryPane::gameSelected, this, [this](const Game& game) {
    hasSelectedGame = true;
    if (game.id == shownGame.id) {
      shownGame = game;
      gamePage->refreshGame(game);
    } else {
      shownGame = game;
      gamePage->showGame(game);
    }
    refreshInstallState();
    settings.setValue(QStringLiteral("library/selected"), game.id);
    if (leftStack->currentWidget() == libraryPane) {
      showLibrary();
    }
  });
  connect(libraryPane, &LibraryPane::actionRequested, this, [this] {
    if (libraryAction == LibraryAction::signIn) {
      openSignIn(QString(), false);
    } else {
      libraryPane->showMessage(QStringLiteral("Loading the collection..."), QString());
      client->loadMe();
    }
  });

  AccountView* accountView = settingsPage->accountView();
  connect(accountView, &AccountView::signInRequested, this, [this] { openSignIn(QString(), false); });
  connect(accountView, &AccountView::createAccountRequested, this, [this] { openSignIn(QString(), true); });
  connect(accountView, &AccountView::signOutRequested, client, &AmmoliteClient::signOut);
  connect(signInDialog, &SignInDialog::signInRequested, this, [this](const QString& username, const QString& password) {
    client->signIn(username, password, QStringLiteral("Ankh on %1").arg(QSysInfo::machineHostName()));
  });
  connect(signInDialog, &SignInDialog::createAccountRequested, this,
    [this](const QString& inviteCode, const QString& username, const QString& password, const QString& confirmation) {
      client->registerAccount(inviteCode, username, password, confirmation, QStringLiteral("Ankh on %1").arg(QSysInfo::machineHostName()));
    });
  connect(client, &AmmoliteClient::signedIn, this, [this](const SignedInUser& user, const QString& token) {
    tokenStore.save(token);
    signInDialog->reset();
    signInDialog->accept();
    enterSignedInState(user);
  });
  connect(client, &AmmoliteClient::signInFailed, signInDialog, &SignInDialog::showFailure);
  connect(client, &AmmoliteClient::registerFailed, signInDialog, &SignInDialog::showFailure);
  connect(client, &AmmoliteClient::signedOut, this, [this](const QString& warning) {
    tokenStore.remove();
    enterSignedOutState(warning);
  });
  connect(client, &AmmoliteClient::sessionExpired, this, [this] {
    tokenStore.remove();
    const QString note = QStringLiteral("Your sign-in has ended. Sign in again.");
    enterSignedOutState(note);
    openSignIn(note, false);
  });
  connect(client, &AmmoliteClient::meLoaded, this, &MainWindow::enterSignedInState);
  connect(client, &AmmoliteClient::manifestLoaded, this, &MainWindow::applyManifest);
  connect(client, &AmmoliteClient::manifestUnchanged, this, [this] {
    settingsPage->setUpdateStatus(updateStatus);
    if (openSheet != nullptr) {
      openSheet->setChecking(false, QString());
    }
  });
  connect(client, &AmmoliteClient::requestFailed, this, [this](const QString& what, const QString& message) {
    if (what == QStringLiteral("manifest")) {
      updateStatus = QStringLiteral("Could not check for updates: %1").arg(message);
      settingsPage->setUpdateStatus(updateStatus);
      if (openSheet != nullptr) {
        openSheet->setChecking(false, message);
      }
      if (!signOutAction->isVisible() || hasCollection) {
        return;
      }
    }
    showCollectionProblem(QStringLiteral("Could not load the collection: %1").arg(message));
  });
  connect(windowControls->updateButton(), &QAbstractButton::clicked, this, &MainWindow::openUpdateSheet);

  updateTimer.setInterval(15 * 60 * 1000);
  connect(&updateTimer, &QTimer::timeout, this, &MainWindow::checkManifest);
  updateTimer.start();
  rescanLibrary();

  const std::optional<QString> token = tokenStore.load();
  if (token) {
    client->setToken(*token);
    libraryPane->showMessage(QStringLiteral("Signing in..."), QString());
    client->loadMe();
  } else {
    enterSignedOutState(QString());
    QTimer::singleShot(0, this, [this] { openSignIn(QString(), false); });
  }
}

void MainWindow::openSignIn(const QString& note, bool isCreatingAccount)
{
  if (signInDialog->isVisible()) {
    return;
  }
  if (isCreatingAccount) {
    signInDialog->showCreateAccount();
  } else {
    signInDialog->showSignIn(note);
  }
  signInDialog->open();
}

void MainWindow::enterSignedInState(const SignedInUser& user)
{
  settingsPage->accountView()->showSignedIn(user);
  userMenuButton->setUserName(user.username);
  signInAction->setVisible(false);
  signOutAction->setVisible(true);
  libraryPane->showMessage(QStringLiteral("Loading the collection..."), QString());
  hasCollection = false;
  manifestEtag.clear();
  checkManifest();
}

void MainWindow::enterSignedOutState(const QString& note)
{
  client->setToken(QString());
  settingsPage->accountView()->showSignedOut(note);
  userMenuButton->setUserName(signedOutName);
  signInAction->setVisible(true);
  signOutAction->setVisible(false);
  hasSelectedGame = false;
  hasCollection = false;
  shownGame = Game{};
  worlds.clear();
  packages.clear();
  attachedGames.clear();
  manifestEtag.clear();
  gamePage->setPackages({});
  libraryAction = LibraryAction::signIn;
  QTimer::singleShot(0, this, &MainWindow::checkManifest);
  libraryPane->showMessage(note.isEmpty() ? QStringLiteral("Sign in to see the collection.") : note, QStringLiteral("Sign in"));
  if (leftStack->currentWidget() == libraryPane) {
    showLibrary();
  }
}

void MainWindow::checkManifest()
{
  settingsPage->setUpdateStatus(QStringLiteral("Checking for updates..."));
  client->loadManifest(manifestEtag);
}

void MainWindow::applyManifest(const Manifest& manifest, const QByteArray& etag)
{
  manifestEtag = etag;
  QString checkProblem = manifest.ankhProblem;
  if (!manifest.ankh) {
    updateStatus = QStringLiteral("Could not check for updates: %1").arg(manifest.ankhProblem);
  } else {
    const ReleaseCheck check = checkRelease(*manifest.ankh, QString::fromLatin1(appVersion));
    checkProblem = check.problem;
    if (!check.problem.isEmpty()) {
      updateStatus = QStringLiteral("Could not check for updates: %1").arg(check.problem);
    } else if (check.update) {
      pendingOffer = *check.update;
      if (openSheet != nullptr) {
        openSheet->setOffer(pendingOffer);
      }
      windowControls->updateButton()->setToolTip(QStringLiteral("Update available: %1").arg(pendingOffer.version));
      windowControls->updateButton()->setVisible(true);
      updateStatus = QStringLiteral("Update available: %1").arg(pendingOffer.version);
    } else {
      windowControls->updateButton()->setVisible(false);
      updateStatus = QStringLiteral("Ankh is up to date.");
    }
  }
  settingsPage->setUpdateStatus(updateStatus);
  if (openSheet != nullptr) {
    openSheet->setChecking(false, checkProblem);
  }
  if (manifest.hasCollection) {
    showCollection(manifest);
  } else if (!manifest.collectionProblem.isEmpty() && !hasCollection) {
    showCollectionProblem(QStringLiteral("Could not load the collection: the server's answer was not understood: %1.")
      .arg(manifest.collectionProblem));
  }
}

void MainWindow::showCollection(const Manifest& manifest)
{
  worlds = manifest.worlds;
  packages = manifest.packages;
  attachedGames = manifest.attachedGames;
  rebuildGames();
}

void MainWindow::rebuildGames()
{
  QList<Game> games;
  for (const World& world : worlds) {
    Game game = gameFromWorld(world);
    game.isInstalled = receiptFor(game) != nullptr;
    games.append(game);
  }
  for (const AttachedGame& attached : attachedGames) {
    Game game = gameFromAttached(attached);
    game.isInstalled = receiptFor(game) != nullptr;
    games.append(game);
  }
  gamePage->setPackages(packages);
  libraryPane->showGames(games);
  if (!hasCollection) {
    libraryPane->selectGame(settings.value(QStringLiteral("library/selected")).toString());
  }
  hasCollection = true;
  refreshInstallState();
}

const Receipt* MainWindow::receiptFor(const Game& game) const
{
  if (game.isAttached) {
    return receiptForAttached(libraryScan.receipts, game.title, game.variant);
  }
  for (const Package& package : packagesFor(game, packages)) {
    if (package.role == QLatin1String("client")) {
      return receiptForClient(libraryScan.receipts, package.name);
    }
  }
  return nullptr;
}

QString MainWindow::libraryRoot() const
{
  return libraryRootFrom(settings);
}

QStringList MainWindow::rememberedInstalls() const
{
  return settings.value(QStringLiteral("library/installs")).toStringList();
}

// Every install folder is remembered, so a game put somewhere else, or installed before the library folder
// changed, is still known after a restart.
void MainWindow::rememberInstalls(const QStringList& folders)
{
  QStringList remembered = rememberedInstalls();
  for (const QString& folder : folders) {
    if (!remembered.contains(folder, Qt::CaseInsensitive)) {
      remembered.append(folder);
    }
  }
  settings.setValue(QStringLiteral("library/installs"), remembered);
}

void MainWindow::rescanLibrary()
{
  QStringList remembered;
  for (const QString& folder : rememberedInstalls()) {
    if (QFile::exists(receiptPath(folder))) {
      remembered.append(folder);
    }
  }
  if (remembered != rememberedInstalls()) {
    settings.setValue(QStringLiteral("library/installs"), remembered);
  }
  libraryScan = scanLibrary(libraryRoot(), remembered);
  settingsPage->setLibraryProblems(libraryScan.problems);
  if (hasCollection) {
    rebuildGames();
  }
}

void MainWindow::refreshPluginState()
{
  const Receipt* receipt = receiptFor(shownGame);
  QStringList installedNames;
  if (receipt != nullptr) {
    for (const InstalledPackage& plugin : receipt->plugins) {
      installedNames.append(plugin.name);
    }
  }
  gamePage->setPluginState(receipt != nullptr, installedNames,
    installJob != nullptr ? QStringLiteral("Plugins cannot change while an install runs. Try again when it finishes.") : QString());
}

void MainWindow::refreshInstallState()
{
  if (shownGame.id.isEmpty()) {
    return;
  }
  refreshPluginState();
  refreshAttachedChoices();
  refreshCommunityChoices();
  if (installJob != nullptr) {
    if (shownGame.id == installingGameId) {
      gamePage->setInstallState(InstallState::installing, installStepText);
      gamePage->showInstallProgress(installStepText, installDone, installTotal);
    } else {
      gamePage->setInstallState(InstallState::busyElsewhere, QStringLiteral("Installing %1 first. One install runs at a time.").arg(installingLabel));
    }
    return;
  }
  const Receipt* receipt = receiptFor(shownGame);
  if (receipt != nullptr) {
    QString problem;
    const std::optional<InstallPlan> update = planUpdate(shownGame, packages, *receipt, problem);
    if (update) {
      QStringList changes;
      for (const Package& package : update->fetch) {
        changes.append(package.label);
      }
      for (const QString& name : update->removed) {
        changes.append(QStringLiteral("%1 removed").arg(name));
      }
      const qsizetype mostNamed = 3;
      if (changes.size() > mostNamed + 1) {
        const qsizetype others = changes.size() - mostNamed;
        changes = changes.mid(0, mostNamed);
        changes.append(QStringLiteral("%1 more").arg(others));
      }
      gamePage->setInstallState(InstallState::updateAvailable,
        statusLine(installNotes.value(shownGame.id), QStringLiteral("Update available: %1").arg(changes.join(QStringLiteral(", ")))));
    } else {
      gamePage->setInstalled(installNotes.value(shownGame.id), problem);
    }
    return;
  }
  QString problem;
  if (shownGame.isAttached) {
    bool hasRequiredPlugin = false;
    for (const Package& package : packagesFor(shownGame, packages)) {
      if (package.role == QLatin1String("requiredPlugin") && !package.latest) {
        problem = QStringLiteral("The required plugin %1 has no version published yet.").arg(package.label);
      }
      hasRequiredPlugin = hasRequiredPlugin || package.role == QLatin1String("requiredPlugin");
    }
    if (!hasRequiredPlugin) {
      problem = QStringLiteral("No plugins are published for %1 %2 yet.").arg(shownGame.title, shownGame.edition);
    }
    if (!problem.isEmpty()) {
      gamePage->setInstallState(InstallState::unavailable, problem);
      return;
    }
  } else if (!planInstall(shownGame, packages, libraryRoot(), problem)) {
    gamePage->setInstallState(InstallState::unavailable, problem);
    return;
  }
  gamePage->setInstallState(InstallState::notInstalled, installNotes.value(shownGame.id));
}

void MainWindow::startAttach(const Game& game)
{
  const QString chosen = QFileDialog::getExistingDirectory(this,
    QStringLiteral("Your %1 folder (the one that holds %2)").arg(game.title, QDir::toNativeSeparators(game.executable)),
    settings.value(QStringLiteral("library/lastAttachFolder")).toString());
  if (chosen.isEmpty()) {
    return;
  }
  settings.setValue(QStringLiteral("library/lastAttachFolder"), QFileInfo(chosen).absolutePath());
  QString problem;
  const std::optional<InstallPlan> plan = planAttach(game, packages, chosen, problem, gamePage->chosenOptionalPlugins());
  if (!plan) {
    installNotes.insert(game.id, problem);
    refreshInstallState();
    return;
  }
  runPlan(game, *plan);
}

void MainWindow::startInstall(const Game& game)
{
  if (game.isAttached) {
    startAttach(game);
    return;
  }
  QString problem;
  const std::optional<InstallPlan> plan = planInstall(game, packages, libraryRoot(), problem, gamePage->chosenOptionalPlugins());
  if (!plan) {
    gamePage->setInstallState(InstallState::unavailable, problem);
    return;
  }
  runPlan(game, *plan);
}

void MainWindow::refreshAttachedChoices()
{
  if (!shownGame.isAttached) {
    return;
  }
  if (shownGame.startsThroughSteam()) {
    gamePage->showSteamStart();
    return;
  }
  const Receipt* receipt = receiptFor(shownGame);
  if (receipt == nullptr) {
    gamePage->setAttachedWorlds({}, QString(), QStringLiteral("Add the plugins first"));
    gamePage->setLocalLogins({}, QString());
    return;
  }
  if (!attachedWorlds.contains(shownGame.id) && !attachedWorldProblems.contains(shownGame.id) && listingWorldsGameId.isEmpty()
      && launchingGameId.isEmpty()) {
    listingWorldsGameId = shownGame.id;
    launcher->listWorlds(receipt->folder, shownGame.launcherConfig);
  }
  const QString problem = attachedWorldProblems.value(shownGame.id);
  gamePage->setAttachedWorlds(attachedWorlds.value(shownGame.id), settings.value(QStringLiteral("attached/%1/world").arg(shownGame.id)).toString(),
    problem.isEmpty() && !attachedWorlds.contains(shownGame.id) ? QStringLiteral("Asking the game for its worlds...") : problem);
  gamePage->setLocalLogins(GameLoginStore(shownGame.title, shownGame.variant).usernames(),
    settings.value(QStringLiteral("attached/%1/account").arg(shownGame.id)).toString());
}

void MainWindow::refreshCommunityChoices()
{
  if (shownGame.id.isEmpty() || shownGame.isAttached) {
    return;
  }
  const CommunityServerSource* source = communityServerSourceFor(shownGame.title, shownGame.variant);
  if (source == nullptr || receiptFor(shownGame) == nullptr) {
    return;
  }
  if (communityFeed->isStale(*source)) {
    communityFeed->refresh(*source);
  }
  writeCommunityFile(shownGame, *source);
  const QByteArray document = communityFeed->document(*source);
  QStringList names;
  if (!document.isEmpty()) {
    for (const CommunityServer& server : parseCommunityServers(document, source->emulator).servers) {
      if (server.name.compare(shownGame.worldName, Qt::CaseInsensitive) != 0) {
        names.append(server.name);
      }
    }
  }
  const QString fetched = QLocale().toString(communityFeed->fetchedAt(*source), QLocale::ShortFormat);
  const QString problem = communityFeed->lastProblem(*source);
  QString note;
  if (document.isEmpty()) {
    note = !problem.isEmpty() ? QStringLiteral("Could not fetch the community server list: %1.").arg(problem)
      : QStringLiteral("Fetching the community server list...");
  } else if (!problem.isEmpty()) {
    note = QStringLiteral("Could not refresh the community server list: %1. Showing the copy from %2.").arg(problem, fetched);
  } else {
    note = QStringLiteral("%1 community servers, from the community's list as of %2.").arg(names.size()).arg(fetched);
  }
  gamePage->setCommunityServers(names, settings.value(QStringLiteral("community/%1/server").arg(shownGame.id)).toString(), note);
  if (gamePage->isCommunityServerChosen()) {
    const QString server = gamePage->selectedRealm();
    gamePage->setLocalLogins(GameLoginStore(shownGame.title, shownGame.variant, server).usernames(),
      settings.value(QStringLiteral("community/%1/accounts/%2").arg(shownGame.id, QString::fromLatin1(QUrl::toPercentEncoding(server)))).toString());
  }
}

// The game's login plugin reads the list from its own folder; a game started without Ankh then knows the same servers.
void MainWindow::writeCommunityFile(const Game& game, const CommunityServerSource& source)
{
  const Receipt* receipt = receiptFor(game);
  const QByteArray document = communityFeed->document(source);
  if (receipt == nullptr || document.isEmpty()) {
    return;
  }
  const QString path = QDir(receipt->folder).filePath(QStringLiteral("ankh-plugins/") + source.fileName);
  QFile existing(path);
  if (existing.exists() && existing.open(QIODevice::ReadOnly) && existing.readAll() == document) {
    return;
  }
  existing.close();
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly) || file.write(document) != document.size() || !file.commit()) {
    installNotes.insert(game.id, QStringLiteral("Could not write the community server list to %1 (%2).")
      .arg(QDir::toNativeSeparators(path), file.errorString()));
  }
}

void MainWindow::startCommunityGame(const Game& game, const QString& server, const QString& username)
{
  const CommunityServerSource* source = communityServerSourceFor(game.title, game.variant);
  const Receipt* receipt = receiptFor(game);
  if (source == nullptr || receipt == nullptr || username.isEmpty()) {
    return;
  }
  QString note;
  const QString program = installedProgramPath(*receipt, game.executable, note);
  if (program.isEmpty()) {
    installNotes.insert(game.id, note);
    refreshInstallState();
    return;
  }
  if (!GameLoginStore(game.title, game.variant, server).password(username)) {
    installNotes.insert(game.id, QStringLiteral("The login %1 on %2 is no longer saved. Add it again under Manage accounts.").arg(username, server));
    refreshInstallState();
    return;
  }
  writeCommunityFile(game, *source);
  QProcess gameProcess;
  gameProcess.setProgram(program);
  gameProcess.setArguments(game.arguments);
  gameProcess.setWorkingDirectory(QFileInfo(program).absolutePath());
  // The game's login plugin opens its sign-in on this server and signs in with the password saved for this account,
  // which it reads from the same Credential Manager entry; the password stays off the command line.
  QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
  environment.insert(signInServerVariable, server);
  environment.insert(serverNameVariable, server);
  environment.insert(QStringLiteral("ankhPluginsSignInAccount"), username);
  gameProcess.setProcessEnvironment(environment);
  qint64 processID = 0;
  if (gameProcess.startDetached(&processID)) {
    letGameTakeForeground(processID);
    installNotes.insert(game.id, QStringLiteral("Started %1 on %2 as %3.").arg(game.title, server, username));
  } else {
    installNotes.insert(game.id, QStringLiteral("Could not start %1.").arg(QDir::toNativeSeparators(program)));
  }
  refreshInstallState();
}

void MainWindow::startMuseumGame(const Game& game)
{
  const Receipt* receipt = receiptFor(game);
  if (receipt == nullptr) {
    return;
  }
  QString note;
  const QString program = installedProgramPath(*receipt, game.executable, note);
  if (program.isEmpty()) {
    installNotes.insert(game.id, note);
    refreshInstallState();
    return;
  }
  if (!game.givesCredential) {
    startMuseumProcess(game, program, QString());
    return;
  }
  installNotes.insert(game.id, QStringLiteral("Starting %1...").arg(game.title));
  refreshInstallState();
  client->requestLaunchGrant(game.serverID,
    [this, game, program](const QString& launchGrant) { startMuseumProcess(game, program, launchGrant); },
    [this, game](const QString& message) {
      installNotes.insert(game.id, QStringLiteral("Could not start %1: %2").arg(game.title, message));
      refreshInstallState();
    });
}

void MainWindow::startMuseumProcess(const Game& game, const QString& program, const QString& launchGrant)
{
  QProcess gameProcess;
  gameProcess.setProgram(program);
  gameProcess.setArguments(game.arguments);
  gameProcess.setWorkingDirectory(QFileInfo(program).absolutePath());
  gameProcess.setProcessEnvironment(museumEnvironment(game, launchGrant));
  qint64 processID = 0;
  QString note;
  if (gameProcess.startDetached(&processID)) {
    letGameTakeForeground(processID);
    note = QStringLiteral("Started %1 on %2.").arg(game.title, game.worldName);
  } else {
    note = QStringLiteral("Could not start %1.").arg(QDir::toNativeSeparators(program));
  }
  installNotes.insert(game.id, note);
  refreshInstallState();
}

QProcessEnvironment MainWindow::museumEnvironment(const Game& game, const QString& launchGrant) const
{
  QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
  if (game.givesCredential) {
    // The game's login plugin takes both out of its environment and asks the site for the player's account with the
    // grant, which is good only for this world's credential and only for a few minutes.
    environment.insert(QStringLiteral("ankhPluginsCredentialURL"), credentialUrl(client->baseUrl(), game).toString());
    environment.insert(QStringLiteral("ankhPluginsCredentialToken"), launchGrant);
  }
  if (!game.address.isEmpty()) {
    environment.insert(QStringLiteral("ankhPluginsServerAddress"), game.address);
  }
  environment.insert(serverNameVariable, game.worldName);
  return environment;
}

void MainWindow::showSessions()
{
  libraryNavigation->setChecked(false);
  sessionsNavigation->setChecked(true);
  leftStack->setCurrentWidget(libraryPane);
  refreshSessionChoices();
  refreshSessionStates();
  mainStack->setCurrentWidget(sessionsPage);
}

void MainWindow::saveSessionProfiles(const QList<SessionProfile>& profiles, const QString& selected)
{
  sessionProfiles = profiles;
  settings.setValue(QStringLiteral("sessions/profiles"), writeSessionProfiles(profiles));
  settings.setValue(QStringLiteral("sessions/selected"), selected);
  sessionsPage->setProfiles(sessionProfiles, selected);
  refreshSessionStates();
}

QList<Game> MainWindow::installedMuseumGames() const
{
  QList<Game> games;
  for (const World& world : worlds) {
    Game game = gameFromWorld(world);
    if (!game.executable.isEmpty() && receiptFor(game) != nullptr) {
      games.append(game);
    }
  }
  return games;
}

QMap<QString, int> MainWindow::communityClientLimits(const Game& game) const
{
  QMap<QString, int> limits;
  const CommunityServerSource* source = communityServerSourceFor(game.title, game.variant);
  if (source == nullptr) {
    return limits;
  }
  for (const CommunityServer& server : parseCommunityServers(communityFeed->document(*source), source->emulator).servers) {
    if (server.clientLimit) {
      limits.insert(server.name, *server.clientLimit);
    }
  }
  return limits;
}

void MainWindow::refreshSessionChoices()
{
  QList<SessionGameChoice> choices;
  for (const Game& game : installedMuseumGames()) {
    SessionGameChoice choice{game.id, QStringLiteral("%1 (%2)").arg(game.title, game.worldName), game.title, takesCharacter(game.title, game.variant), {}};
    choice.servers.append(SessionServerChoice{game.worldName, true, {QString()}, std::nullopt});
    const CommunityServerSource* source = communityServerSourceFor(game.title, game.variant);
    if (source != nullptr) {
      if (communityFeed->isStale(*source)) {
        communityFeed->refresh(*source);
      }
      for (const CommunityServer& server : parseCommunityServers(communityFeed->document(*source), source->emulator).servers) {
        choice.servers.append(SessionServerChoice{server.name, false, GameLoginStore(game.title, game.variant, server.name).usernames(),
          server.clientLimit});
      }
    }
    choices.append(choice);
  }
  sessionsPage->setChoices(choices);
  sessionsPage->setImportOffered(thwargLauncherGame() && QDir(thwargLauncherFolder()).exists(QStringLiteral("Accounts.txt")));
  if (sessionProfiles.isEmpty() && !hasTriedImport) {
    importThwargLauncher(ThwargLauncherReason::noProfiles);
  }
}

// /tf import in a game sets the event.
void MainWindow::listenForImportRequests()
{
  const HANDLE event = CreateEventW(nullptr, FALSE, FALSE, L"Local\\ankhImportThwargLauncher");
  if (event == nullptr) {
    fatal(QStringLiteral("Windows could not make the event games ask for an import with: error %1.").arg(GetLastError()));
  }
  auto* notifier = new QWinEventNotifier(event, this);
  connect(notifier, &QWinEventNotifier::activated, this, [this] { importThwargLauncher(ThwargLauncherReason::game); });
  connect(notifier, &QObject::destroyed, this, [event] { CloseHandle(event); });
}

std::optional<Game> MainWindow::thwargLauncherGame() const
{
  for (const Game& game : installedMuseumGames()) {
    if (game.title == QStringLiteral("Asheron's Call") && communityServerSourceFor(game.title, game.variant) != nullptr) {
      return game;
    }
  }
  return std::nullopt;
}

void MainWindow::importThwargLauncher(ThwargLauncherReason reason)
{
  const std::optional<Game> game = thwargLauncherGame();
  const QDir folder(thwargLauncherFolder());
  if (!game || !folder.exists(QStringLiteral("Accounts.txt"))) {
    if (reason == ThwargLauncherReason::game) {
      sessionsPage->setNote(game ? QStringLiteral("ThwargLauncher has no accounts on this computer to import.")
        : QStringLiteral("Install Asheron's Call for the community servers in Ankh before importing from ThwargLauncher."));
    }
    return;
  }
  const CommunityServerSource* source = communityServerSourceFor(game->title, game->variant);
  QStringList servers;
  for (const CommunityServer& server : parseCommunityServers(communityFeed->document(*source), source->emulator).servers) {
    servers.append(server.name);
  }
  if (servers.isEmpty()) {
    if (reason != ThwargLauncherReason::noProfiles) {
      sessionsPage->setNote(QStringLiteral("The list of community servers has not been fetched yet; import again in a moment."));
    }
    return;
  }
  hasTriedImport = true;
  const auto contentsOf = [](const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
  };
  QMap<QString, QByteArray> files;
  const QDir profileFolder(folder.absoluteFilePath(QStringLiteral("Profiles")));
  for (const QFileInfo& file : profileFolder.entryInfoList({QStringLiteral("*.txt")}, QDir::Files)) {
    files.insert(file.completeBaseName(), contentsOf(file.absoluteFilePath()));
  }
  const ThwargLauncherImport taken = readThwargLauncher(contentsOf(folder.absoluteFilePath(QStringLiteral("Accounts.txt"))), files, game->id, servers);
  const QString title = QStringLiteral("Import from ThwargLauncher");
  if (taken.profiles.isEmpty()) {
    const QStringList lines = QStringList{QStringLiteral("ThwargLauncher has no profile with a server and an account ticked that Ankh can start.")}
      + taken.notes;
    if (reason == ThwargLauncherReason::button) {
      QMessageBox::information(this, title, lines.join(QLatin1Char('\n')));
    } else {
      sessionsPage->setNote(lines.join(QLatin1Char('\n')));
    }
    return;
  }
  QStringList names;
  for (const SessionProfile& profile : taken.profiles) {
    names.append(QStringLiteral("%1 (%2 %3)").arg(profile.name).arg(profile.copies.size())
      .arg(profile.copies.size() == 1 ? QStringLiteral("copy") : QStringLiteral("copies")));
  }
  QString text = QStringLiteral("Take over these profiles, and the %1 %2 they sign in with?\n\n%3\n\nA profile of the same name gets these copies instead of its own. The passwords go into Windows "
    "Credential Manager, for your Windows account only. ThwargLauncher and its files stay as they are.").arg(taken.logins.size())
    .arg(taken.logins.size() == 1 ? QStringLiteral("login") : QStringLiteral("logins"), names.join(QLatin1Char('\n')));
  if (!taken.notes.isEmpty()) {
    text += QStringLiteral("\n\n") + taken.notes.join(QLatin1Char('\n'));
  }
  if (reason == ThwargLauncherReason::button && QMessageBox::question(this, title, text) != QMessageBox::Yes) {
    return;
  }
  for (const ThwargLauncherImport::Login& login : taken.logins) {
    GameLoginStore(game->title, game->variant, login.server).save(login.account, login.password);
  }
  const QString selected = sessionsPage->selectedProfile();
  saveSessionProfiles(withTakenProfiles(sessionProfiles, taken.profiles), selected.isEmpty() ? taken.profiles.first().name : selected);
  refreshSessionChoices();
  if (reason != ThwargLauncherReason::button) {
    sessionsPage->setNote((QStringList{QStringLiteral("Imported from ThwargLauncher: %1. The passwords are in Windows Credential Manager.")
      .arg(names.join(QStringLiteral(", ")))} + taken.notes).join(QLatin1Char('\n')));
  }
}

void MainWindow::refreshSessionStates()
{
  const QString profileName = sessionsPage->selectedProfile();
  const auto profile = std::find_if(sessionProfiles.begin(), sessionProfiles.end(),
    [&](const SessionProfile& candidate) { return candidate.name == profileName; });
  if (profile == sessionProfiles.end()) {
    sessionsPage->setCopyStatuses({});
    sessionsPage->setLimits({}, {});
    return;
  }
  QList<bool> isClaimed(runningCopies.size(), false);
  QStringList statuses;
  for (const SessionCopy& copy : profile->copies) {
    QString status = QStringLiteral("Not running");
    for (int index = 0; index < runningCopies.size(); index++) {
      const RunningCopy& running = runningCopies[index];
      if (isClaimed[index] || running.profile != profile->name || running.copy.gameID != copy.gameID || running.copy.server != copy.server
          || running.copy.account != copy.account || running.copy.character != copy.character) {
        continue;
      }
      isClaimed[index] = true;
      if (running.processID == 0) {
        status = running.state;
      } else if (isProcessRunning(running.processID)) {
        status = (running.state == closingState ? QStringLiteral("Closing (process %1)") : QStringLiteral("Running (process %1)")).arg(running.processID);
        const QString told = running.report && running.state != closingState ? describeSession(*running.report) : QString();
        if (!told.isEmpty()) {
          status = QStringLiteral("%1 (process %2)").arg(told).arg(running.processID);
        }
        if (running.silentSince) {
          status = QStringLiteral("Not answering for %1 s (process %2)").arg((sessionClock.elapsed() - *running.silentSince) / 1000).arg(running.processID);
        }
      } else if (running.state == forcedState) {
        status = QStringLiteral("Ended: it did not close, so Ankh ended it");
      } else {
        status = running.state.isEmpty() ? QStringLiteral("Ended") : running.state;
      }
      break;
    }
    statuses.append(status);
  }
  sessionsPage->setCopyStatuses(statuses);
  QMap<QString, int> limits;
  for (const Game& game : installedMuseumGames()) {
    const QMap<QString, int> gameLimits = communityClientLimits(game);
    for (const SessionCopy& copy : profile->copies) {
      if (copy.gameID == game.id && gameLimits.contains(copy.server)) {
        limits.insert(copy.server, gameLimits.value(copy.server));
      }
    }
  }
  sessionsPage->setLimits(limits, settings.value(QStringLiteral("sessions/limitOverrides")).toStringList());
}

void MainWindow::startSessionProfile(const QString& profileName, bool isOnlyTicked)
{
  const auto profile = std::find_if(sessionProfiles.begin(), sessionProfiles.end(),
    [&](const SessionProfile& candidate) { return candidate.name == profileName; });
  if (profile == sessionProfiles.end()) {
    return;
  }
  runningCopies.erase(std::remove_if(runningCopies.begin(), runningCopies.end(), [](const RunningCopy& running) {
    return running.processID == 0 ? !running.state.startsWith(QLatin1String("Starting")) && !running.state.startsWith(QLatin1String("Waiting"))
      : !isProcessRunning(running.processID);
  }), runningCopies.end());
  QList<bool> isLeftOut;
  QList<bool> isClaimed(runningCopies.size(), false);
  QMap<QString, int> runningPerServer;
  for (const RunningCopy& running : runningCopies) {
    if (running.processID == 0) {
      runningPerServer[running.copy.server] = runningPerServer.value(running.copy.server) + 1;
    }
  }
  QMap<QString, int> runningPerGame;
  for (const Game& game : installedMuseumGames()) {
    QString problem;
    const QString program = installedProgramPath(*receiptFor(game), game.executable, problem);
    if (program.isEmpty()) {
      continue;
    }
    const QList<qint64> processIDs = processesOf(program);
    runningPerGame.insert(game.id, int(processIDs.size()));
    for (qint64 processID : processIDs) {
      const auto environment = readProcessEnvironment(processID, serverVariables);
      const QString server = environment ? serverOfProcess(*environment) : QString();
      if (!server.isEmpty()) {
        runningPerServer[server] = runningPerServer.value(server) + 1;
      }
    }
  }
  for (const SessionCopy& copy : profile->copies) {
    bool isCopyRunning = false;
    for (int index = 0; index < runningCopies.size(); index++) {
      const RunningCopy& running = runningCopies[index];
      if (!isClaimed[index] && running.profile == profile->name && running.copy.gameID == copy.gameID && running.copy.server == copy.server
          && running.copy.account == copy.account && running.copy.character == copy.character) {
        isClaimed[index] = true;
        isCopyRunning = true;
        break;
      }
    }
    isLeftOut.append(isCopyRunning || (isOnlyTicked && !copy.isTicked));
  }
  QMap<QString, int> limits;
  for (const Game& game : installedMuseumGames()) {
    const QMap<QString, int> gameLimits = communityClientLimits(game);
    for (auto limit = gameLimits.begin(); limit != gameLimits.end(); ++limit) {
      limits.insert(limit.key(), limit.value());
    }
  }
  const SessionStartPlan plan = planSessionStart(*profile, isLeftOut, runningPerServer, limits,
    settings.value(QStringLiteral("sessions/limitOverrides")).toStringList());
  QStringList singleCopyGames;
  QMap<QString, QString> multiboxHints;
  for (const Game& game : installedMuseumGames()) {
    const Receipt* receipt = receiptFor(game);
    for (const Package& package : packagesFor(game, packages)) {
      // A game whose client refuses a second copy has a multibox plugin among its optional ones, and runs one copy at a
      // time until the player turns it on.
      const bool isMultiboxOff = package.role == QLatin1String("optionalPlugin") && package.name.endsWith(QLatin1String("-multibox"))
        && std::none_of(receipt->plugins.begin(), receipt->plugins.end(), [&](const InstalledPackage& plugin) { return plugin.name == package.name; });
      if (isMultiboxOff) {
        singleCopyGames.append(game.id);
        multiboxHints.insert(game.id, QStringLiteral("%1 runs one copy at a time unless its %2 plugin is on. Turn it on in the game's Plugins "
          "tab, then start again.").arg(game.title, package.label));
      }
    }
  }
  const QStringList overrun = gamesOverOneCopy(*profile, plan, runningPerGame, singleCopyGames);
  if (!overrun.isEmpty()) {
    QStringList hints;
    for (const QString& gameID : overrun) {
      hints.append(multiboxHints.value(gameID));
    }
    sessionsPage->setNote(hints.join(QLatin1Char(' ')));
    return;
  }
  for (int index : plan.heldByLimit) {
    const SessionCopy& copy = profile->copies[index];
    runningCopies.append(RunningCopy{nextStartID++, profile->name, copy, 0,
      QStringLiteral("Held back: %1 allows %2 at once").arg(copy.server).arg(limits.value(copy.server))});
  }
  const int secondsApart = sessionsPage->secondsApart();
  for (int index : plan.starting) {
    const int startID = nextStartID++;
    runningCopies.append(RunningCopy{startID, profile->name, profile->copies[index], 0, QStringLiteral("Waiting to start")});
    startQueue.append(startID);
  }
  advanceStartQueue();
  sessionsPage->setNote(plan.starting.isEmpty() ? (isOnlyTicked ? QStringLiteral("Every ticked copy of %1 is already running or held back.")
    : QStringLiteral("Every copy of %1 is already running or held back.")).arg(profile->name)
    : QStringLiteral("Starting %1 of %2's copies, at least %3 seconds apart, each once the one before is signed in.").arg(plan.starting.size())
      .arg(profile->name).arg(secondsApart));
  refreshSessionStates();
}

void MainWindow::askSessions()
{
  for (const RunningCopy& running : runningCopies) {
    if (running.process == nullptr || !running.process->isRunning()) {
      continue;
    }
    const qint64 processID = running.processID;
    askSession(processID, this, [this, processID](const std::optional<SessionReport>& report) {
      for (RunningCopy& entry : runningCopies) {
        // A game busy loading does not answer; what it said last stands.
        if (entry.processID == processID && report) {
          entry.report = report;
          entry.wasInWorld = entry.wasInWorld || isInWorld(*report);
          const bool isDropped = entry.wasInWorld && !isPastSignIn(*report) && report->screen != QLatin1String("unknown") &&
            processInFront() != processID;
          if (!isDropped) {
            entry.droppedSince.reset();
          } else if (!entry.droppedSince) {
            entry.droppedSince = sessionClock.elapsed();
          }
        }
      }
    });
  }
}

// A game whose display plugin has no such command, or whose picture cannot shrink, stays where it is and is not asked again.
void MainWindow::placeSessionWindow(RunningCopy& running, const QRect& place, bool isSmall)
{
  if (running.place == place) {
    return;
  }
  running.place = place;
  const QByteArray command = place.isEmpty() ? QByteArray("place monitor") : QStringLiteral("place %1 %2 %3 %4%5").arg(place.x()).arg(place.y())
    .arg(place.width()).arg(place.height()).arg(isSmall ? QStringLiteral(" small") : QString()).toLatin1();
  const QString label = describeCopy(running.copy);
  sendToGame(running.processID, command, this, [this, label](const QByteArray& answer) {
    if (!answer.startsWith("ok")) {
      sessionsPage->setNote(QStringLiteral("%1 keeps the whole screen: %2").arg(label, answer.isEmpty() ? QStringLiteral("it did not answer.")
        : QString::fromLatin1(answer.mid(answer.indexOf(' ') + 1).trimmed())));
    }
  });
}

// The running games of the arranged profiles share the screen the first of them is on; the one the player brings to the front
// becomes the large one. A game takes its place once it is past its start, when its window is there.
void MainWindow::arrangeSessionWindows()
{
  QList<int> running;
  int inFront = 0;
  const qint64 frontProcess = processInFront();
  for (RunningCopy& copy : runningCopies) {
    if (copy.process == nullptr || !copy.process->isRunning() || !copy.report) {
      continue;
    }
    const bool isArranged = std::any_of(sessionProfiles.begin(), sessionProfiles.end(),
      [&copy](const SessionProfile& profile) { return profile.name == copy.profile && profile.isArranged; });
    if (!isArranged) {
      placeSessionWindow(copy, QRect(), false);
      continue;
    }
    if (copy.report->screen == QLatin1String("starting")) {
      continue;
    }
    running.append(copy.startID);
    inFront = copy.processID == frontProcess ? copy.startID : inFront;
  }
  const bool wasArranged = !arrangedPlaces.isEmpty();
  updatePlaces(arrangedPlaces, running, inFront);
  if (arrangedPlaces.isEmpty() == wasArranged) {
    const HWND window = reinterpret_cast<HWND>(winId());
    if (wasArranged) {
      UnregisterHotKey(window, nextGameHotkey);
      UnregisterHotKey(window, previousGameHotkey);
    } else if (!RegisterHotKey(window, nextGameHotkey, MOD_CONTROL | MOD_ALT, VK_NEXT)
               || !RegisterHotKey(window, previousGameHotkey, MOD_CONTROL | MOD_ALT, VK_PRIOR)) {
      sessionsPage->setNote(QStringLiteral("Another program has Ctrl+Alt+Page Down or Page Up, so only a click changes the large game."));
    }
  }
  if (arrangedPlaces.isEmpty()) {
    largeScreen.clear();
    return;
  }
  const auto copyOf = [this](int startID) {
    return std::find_if(runningCopies.begin(), runningCopies.end(), [startID](const RunningCopy& copy) { return copy.startID == startID; });
  };
  const RunningCopy& large = *copyOf(arrangedPlaces.first());
  const QString largeNow = screenOf(large.processID);
  if (largeNow.isEmpty()) {
    return;
  }
  const auto profile = std::find_if(sessionProfiles.begin(), sessionProfiles.end(),
    [&large](const SessionProfile& candidate) { return candidate.name == large.profile; });
  const QList<ScreenArea> screens = connectedScreens();
  const auto screenNamed = [&screens](const QString& name) {
    const auto found = std::find_if(screens.begin(), screens.end(), [&name](const ScreenArea& screen) { return screen.name == name; });
    return found == screens.end() ? ScreenArea{} : *found;
  };
  const QRect smallArea = screenNamed(profile->smallScreen).free;
  // A game that has just become the large one is still on the small ones' screen.
  if (smallArea.isEmpty() || largeNow != profile->smallScreen) {
    largeScreen = largeNow;
  } else if (largeScreen.isEmpty()) {
    const auto other = std::find_if(screens.begin(), screens.end(), [&profile](const ScreenArea& screen) { return screen.name != profile->smallScreen; });
    largeScreen = other == screens.end() ? largeNow : other->name;
  }
  const bool isApart = !smallArea.isEmpty() && largeScreen != profile->smallScreen;
  const ScreenArea screen = screenNamed(largeScreen);
  const QList<QRect> places = isApart ? arrangeSessionsApart(screen.free, smallArea, screen.whole.size(), int(arrangedPlaces.size()))
    : arrangeSessions(screen.free, int(arrangedPlaces.size()));
  for (int index = 0; index < places.size(); index++) {
    placeSessionWindow(*copyOf(arrangedPlaces[index]), places[index], index > 0);
  }
}

// The next or previous of the games sharing the screen, in the order the profile lists them, comes to the front, and with
// that to the large place.
void MainWindow::bringNextToFront(int step)
{
  QList<int> order = arrangedPlaces;
  std::sort(order.begin(), order.end());
  if (order.size() < 2) {
    return;
  }
  const qsizetype next = (order.indexOf(arrangedPlaces.first()) + step + order.size()) % order.size();
  for (const RunningCopy& running : runningCopies) {
    if (running.startID == order[next]) {
      bringProcessToFront(running.processID);
    }
  }
}

// Starts the next copy once the one before it is signed in, so a server has one sign-in at a time to deal with: a game that
// does not say where it stands is given the time between copies alone, and one that hangs at its sign-in a minute.
void MainWindow::advanceStartQueue()
{
  const qint64 now = sessionClock.elapsed();
  if (lastStarted && now - lastStartedAt < sessionsPage->secondsApart() * 1000) {
    startQueueTimer.start();
    return;
  }
  const auto before = std::find_if(runningCopies.begin(), runningCopies.end(),
    [this](const RunningCopy& running) { return lastStarted && running.startID == *lastStarted; });
  const bool isBeforeRunning = before != runningCopies.end() && before->process != nullptr && before->process->isRunning();
  const bool isBeforeSigningIn = isBeforeRunning && before->report && before->report->screen != QLatin1String("unknown") && !isPastSignIn(*before->report);
  // A game takes a few seconds until it can say anything.
  const bool isBeforeUnheard = isBeforeRunning && !before->report && now - lastStartedAt < firstReportSeconds * 1000;
  if (isBeforeUnheard || (isBeforeSigningIn && now - lastStartedAt < signInWaitSeconds * 1000)) {
    startQueueTimer.start();
    return;
  }
  // One that Stop all has taken off the list since is passed over.
  while (!startQueue.isEmpty()) {
    const int startID = startQueue.takeFirst();
    if (std::any_of(runningCopies.begin(), runningCopies.end(), [startID](const RunningCopy& running) { return running.startID == startID; })) {
      lastStarted = startID;
      lastStartedAt = now;
      startSessionCopy(startID);
      break;
    }
  }
  if (startQueue.isEmpty()) {
    startQueueTimer.stop();
  } else {
    startQueueTimer.start();
  }
}

// The copies of the profiles that are kept running: a frozen one is ended, and one that crashed or was ended starts again.
void MainWindow::healSessions()
{
  const qint64 now = sessionClock.elapsed();
  for (RunningCopy& running : runningCopies) {
    if (running.process == nullptr || running.state == closingState || running.state == forcedState) {
      continue;
    }
    const bool isRunning = running.process->isRunning();
    if (!isRunning || isProcessAnswering(running.processID)) {
      running.silentSince.reset();
    } else if (!running.silentSince) {
      running.silentSince = now;
    }
    const bool isKeptRunning = std::any_of(sessionProfiles.begin(), sessionProfiles.end(),
      [&running](const SessionProfile& profile) { return profile.name == running.profile && profile.isKeptRunning; });
    if (!isKeptRunning) {
      continue;
    }
    CopyHealth health;
    health.isRunning = isRunning;
    health.exitCode = running.process->exitCode().value_or(0);
    health.silentSeconds = running.silentSince ? (now - *running.silentSince) / 1000 : 0;
    health.unheardSeconds = running.report && isInWorld(*running.report) ? running.report->unheardSeconds.value_or(0) : 0;
    health.droppedSeconds = running.droppedSince ? (now - *running.droppedSince) / 1000 : 0;
    for (qint64 at : running.restartedAt) {
      health.restartsAgo.append((now - at) / 1000);
    }
    switch (healingFor(health)) {
    case Healing::leaveAlone:
      break;
    case Healing::end:
      running.endReason = describeEnding(health);
      endProcess(running.processID);
      break;
    case Healing::startAgain: {
      running.state = QStringLiteral("Waiting to start again: it %1").arg(running.endReason.isEmpty() ? describeEnd(health.exitCode)
        : running.endReason);
      running.restartedAt.append(now);
      running.processID = 0;
      running.process.reset();
      const int startID = running.startID;
      QTimer::singleShot(restartDelaySeconds * 1000, this, [this, startID] { startSessionCopy(startID); });
      break;
    }
    case Healing::giveUp:
      running.state = QStringLiteral("Left alone: it %1, for the %2th time in %3 minutes")
        .arg(running.endReason.isEmpty() ? describeEnd(health.exitCode) : running.endReason).arg(restartsAllowed + 1).arg(restartWindowSeconds / 60);
      running.process.reset();
      break;
    }
  }
}

void MainWindow::startSessionCopy(int startID)
{
  const auto running = std::find_if(runningCopies.begin(), runningCopies.end(), [&](const RunningCopy& copy) { return copy.startID == startID; });
  if (running == runningCopies.end()) {
    return;
  }
  const SessionCopy copy = running->copy;
  const auto fail = [this, startID](const QString& reason) {
    for (RunningCopy& entry : runningCopies) {
      if (entry.startID == startID) {
        entry.state = QStringLiteral("Could not start: %1").arg(reason);
      }
    }
    refreshSessionStates();
  };
  const QList<Game> games = installedMuseumGames();
  const auto game = std::find_if(games.begin(), games.end(), [&](const Game& candidate) { return candidate.id == copy.gameID; });
  if (game == games.end()) {
    fail(QStringLiteral("the game is not installed"));
    return;
  }
  QString note;
  const QString program = installedProgramPath(*receiptFor(*game), game->executable, note);
  if (program.isEmpty()) {
    fail(note);
    return;
  }
  running->state = QStringLiteral("Starting");
  refreshSessionStates();
  const QStringList arguments = game->arguments + characterArguments(game->title, game->variant, copy.character);
  const auto launch = [this, startID, program, arguments](const QProcessEnvironment& environment) {
    QProcess gameProcess;
    gameProcess.setProgram(program);
    gameProcess.setArguments(arguments);
    gameProcess.setWorkingDirectory(QFileInfo(program).absolutePath());
    gameProcess.setProcessEnvironment(environment);
    qint64 processID = 0;
    const bool isStarted = gameProcess.startDetached(&processID);
    for (RunningCopy& entry : runningCopies) {
      if (entry.startID == startID) {
        entry.processID = isStarted ? processID : 0;
        entry.process = isStarted ? WatchedProcess::watch(processID) : nullptr;
        entry.silentSince.reset();
        entry.report.reset();
        entry.wasInWorld = false;
        entry.droppedSince.reset();
        entry.endReason.clear();
        entry.place = QRect();
        entry.state = isStarted ? QString() : QStringLiteral("Could not start %1").arg(QDir::toNativeSeparators(program));
      }
    }
    refreshSessionStates();
  };
  if (copy.server == game->worldName && copy.account.isEmpty()) {
    if (!game->givesCredential) {
      launch(museumEnvironment(*game, QString()));
      return;
    }
    const Game world = *game;
    client->requestLaunchGrant(world.serverID,
      [this, world, launch](const QString& launchGrant) { launch(museumEnvironment(world, launchGrant)); }, fail);
    return;
  }
  const CommunityServerSource* source = communityServerSourceFor(game->title, game->variant);
  if (source == nullptr) {
    fail(QStringLiteral("%1 has no community servers").arg(game->title));
    return;
  }
  if (!GameLoginStore(game->title, game->variant, copy.server).password(copy.account)) {
    fail(QStringLiteral("the login %1 on %2 is no longer saved").arg(copy.account, copy.server));
    return;
  }
  writeCommunityFile(*game, *source);
  // The game's login plugin opens its sign-in on this server and signs in with the password saved for this account,
  // which it reads from the same Credential Manager entry; the password stays off the command line.
  QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
  environment.insert(signInServerVariable, copy.server);
  environment.insert(serverNameVariable, copy.server);
  environment.insert(QStringLiteral("ankhPluginsSignInAccount"), copy.account);
  launch(environment);
}

void MainWindow::stopSessionProfile(const QString& profileName)
{
  QList<int> closing;
  for (const RunningCopy& running : runningCopies) {
    if (running.profile == profileName && running.processID != 0 && running.state != closingState && isProcessRunning(running.processID)) {
      closing.append(running.startID);
    }
  }
  if (!closing.isEmpty() && QMessageBox::question(this, QStringLiteral("Stop all"), QStringLiteral("Close the %1 running %2 of %3? Each is "
      "asked to close as a player would close it, and any still open after %4 seconds is ended. A character still in the world "
      "stays there until the server lets it go.").arg(closing.size()).arg(closing.size() == 1 ? QStringLiteral("copy") : QStringLiteral("copies"))
      .arg(profileName).arg(stopWaitSeconds)) != QMessageBox::Yes) {
    return;
  }
  runningCopies.erase(std::remove_if(runningCopies.begin(), runningCopies.end(), [&](const RunningCopy& running) {
    return running.profile == profileName && running.processID == 0;
  }), runningCopies.end());
  for (RunningCopy& running : runningCopies) {
    if (closing.contains(running.startID)) {
      running.state = closingState;
      requestProcessClose(running.processID);
    }
  }
  sessionsPage->setNote(closing.isEmpty() ? QStringLiteral("Nothing of %1 is running.").arg(profileName)
    : QStringLiteral("Closing %1's copies...").arg(profileName));
  refreshSessionStates();
  if (closing.isEmpty()) {
    return;
  }
  auto* poll = new QTimer(this);
  auto waited = std::make_shared<QElapsedTimer>();
  waited->start();
  connect(poll, &QTimer::timeout, this, [this, poll, waited, closing, profileName] {
    const auto stillOpen = [this](int startID) {
      for (const RunningCopy& running : runningCopies) {
        if (running.startID == startID) {
          return isProcessRunning(running.processID);
        }
      }
      return false;
    };
    if (std::any_of(closing.begin(), closing.end(), stillOpen) && waited->elapsed() < stopWaitSeconds * 1000) {
      return;
    }
    poll->stop();
    poll->deleteLater();
    QStringList ended;
    QStringList refused;
    for (RunningCopy& running : runningCopies) {
      if (!closing.contains(running.startID)) {
        continue;
      }
      if (!isProcessRunning(running.processID)) {
        running.state.clear();
      } else if (endProcess(running.processID)) {
        running.state = forcedState;
        ended.append(describeCopy(running.copy));
      } else {
        refused.append(describeCopy(running.copy));
      }
    }
    QStringList note = {QStringLiteral("Stopped %1.").arg(profileName)};
    if (ended.isEmpty() && refused.isEmpty()) {
      note.append(QStringLiteral("Every copy closed."));
    }
    if (!ended.isEmpty()) {
      note.append(QStringLiteral("Ended because %1 did not close within %2 seconds: %3.").arg(ended.size() == 1 ? QStringLiteral("it") : QStringLiteral("they"))
        .arg(stopWaitSeconds).arg(ended.join(QStringLiteral("; "))));
    }
    if (!refused.isEmpty()) {
      note.append(QStringLiteral("Windows would not end: %1.").arg(refused.join(QStringLiteral("; "))));
    }
    sessionsPage->setNote(note.join(QLatin1Char(' ')));
    refreshSessionStates();
  });
  poll->start(1000);
}

QString MainWindow::describeCopy(const SessionCopy& copy) const
{
  QStringList parts = {copy.server, copy.account.isEmpty() ? QStringLiteral("your Ammolite account") : copy.account};
  if (!copy.character.isEmpty()) {
    parts.append(copy.character);
  }
  return parts.join(QStringLiteral(", "));
}

void MainWindow::bringSessionCopyToFront(const QString& profileName, int copyIndex)
{
  const auto profile = std::find_if(sessionProfiles.begin(), sessionProfiles.end(),
    [&](const SessionProfile& candidate) { return candidate.name == profileName; });
  if (profile == sessionProfiles.end() || copyIndex < 0 || copyIndex >= profile->copies.size()) {
    return;
  }
  const SessionCopy& copy = profile->copies[copyIndex];
  int skipped = 0;
  for (int index = 0; index < copyIndex; index++) {
    const SessionCopy& earlier = profile->copies[index];
    if (earlier.gameID == copy.gameID && earlier.server == copy.server && earlier.account == copy.account && earlier.character == copy.character) {
      skipped++;
    }
  }
  for (const RunningCopy& running : runningCopies) {
    if (running.profile != profileName || running.copy.gameID != copy.gameID || running.copy.server != copy.server
        || running.copy.account != copy.account || running.copy.character != copy.character) {
      continue;
    }
    if (skipped-- > 0) {
      continue;
    }
    if (running.processID == 0 || !isProcessRunning(running.processID) || !bringProcessToFront(running.processID)) {
      sessionsPage->setNote(QStringLiteral("That copy has no window to bring to the front."));
    }
    return;
  }
  sessionsPage->setNote(QStringLiteral("That copy is not running."));
}

void MainWindow::startLaunch(const Game& game, const QString& world, const QString& username)
{
  if (!game.isAttached && gamePage->isCommunityServerChosen()) {
    startCommunityGame(game, world, username);
    return;
  }
  if (!game.isAttached) {
    startMuseumGame(game);
    return;
  }
  if (game.startsThroughSteam()) {
    if (receiptFor(game) == nullptr) {
      return;
    }
    installNotes.insert(game.id, QDesktopServices::openUrl(steamStartUrl(game))
      ? QStringLiteral("Asked Steam to start %1.").arg(game.title)
      : QStringLiteral("Could not ask Steam to start %1. Is Steam installed?").arg(game.title));
    refreshInstallState();
    return;
  }
  const Receipt* receipt = receiptFor(game);
  if (receipt == nullptr || !launchingGameId.isEmpty() || world.isEmpty() || username.isEmpty()) {
    return;
  }
  const std::optional<QString> password = GameLoginStore(game.title, game.variant).password(username);
  if (!password) {
    installNotes.insert(game.id, QStringLiteral("The login %1 is no longer saved. Add it again under Manage accounts.").arg(username));
    refreshAttachedChoices();
    refreshInstallState();
    return;
  }
  installNotes.remove(game.id);
  launchingGameId = game.id;
  gamePage->showLaunchStatus(QStringLiteral("Starting..."));
  launcher->prepareLaunch(receipt->folder, game.launcherConfig, world, username, *password, QStringLiteral("English"));
}

void MainWindow::startPluginChange(const Game& game, const QStringList& optionalPluginNames)
{
  const Receipt* receipt = receiptFor(game);
  if (receipt == nullptr) {
    return;
  }
  QString problem;
  const std::optional<InstallPlan> plan = planPluginChange(game, packages, *receipt, optionalPluginNames, problem);
  if (!plan) {
    gamePage->setInstalled(problem.isEmpty() ? QStringLiteral("Nothing to change.") : problem, QString());
    return;
  }
  runPlan(game, *plan);
}

void MainWindow::startUpdate(const Game& game)
{
  const Receipt* receipt = receiptFor(game);
  if (receipt == nullptr) {
    return;
  }
  QString problem;
  const std::optional<InstallPlan> plan = planUpdate(game, packages, *receipt, problem);
  if (!plan) {
    gamePage->setInstalled(problem, QString());
    return;
  }
  runPlan(game, *plan);
}

void MainWindow::runPlan(const Game& game, const InstallPlan& startingPlan)
{
  if (installJob != nullptr) {
    gamePage->setInstalled(QStringLiteral("%1 is being installed. Try again when it is done.").arg(installingLabel), QString());
    return;
  }
  std::optional<InstallPlan> plan = startingPlan;
  InstallSheet sheet(game, *plan, this);
  QStringList optionalPluginNames;
  for (const Package& plugin : plan->plugins) {
    if (plugin.role == QLatin1String("optionalPlugin")) {
      optionalPluginNames.append(plugin.name);
    }
  }
  connect(&sheet, &InstallSheet::destinationChosen, this, [this, &sheet, &plan, &game, optionalPluginNames](const QString& parentFolder) {
    QString replanProblem;
    plan = planInstall(game, packages, parentFolder, replanProblem, optionalPluginNames);
    if (!plan) {
      fatal(QStringLiteral("The install plan changed with its folder: %1").arg(replanProblem));
    }
    sheet.showPlan(*plan);
  });
  if (sheet.exec() != QDialog::Accepted) {
    return;
  }
  installNotes.remove(game.id);
  installingGameId = game.id;
  installingLabel = QStringLiteral("%1 %2").arg(game.title, game.edition);
  installStepText = QStringLiteral("Starting...");
  installDone = 0;
  installTotal = 0;
  installJob = new InstallJob(*plan, client->baseUrl(), client->token(), QString::fromLatin1(appVersion), this);
  connect(installJob, &InstallJob::statusChanged, this, [this](const QString& text) {
    installStepText = text;
    installDone = 0;
    installTotal = 0;
    if (shownGame.id == installingGameId) {
      gamePage->showInstallProgress(text, 0, 0);
    }
  });
  connect(installJob, &InstallJob::progressChanged, this, [this](qint64 done, qint64 total) {
    installDone = done;
    installTotal = total;
    if (shownGame.id == installingGameId) {
      gamePage->showInstallProgress(installStepText, done, total);
    }
  });
  connect(installJob, &InstallJob::finished, this, [this, isUpdate = plan->isUpdate(), isPluginChange = plan->isPluginChange, isAttach = plan->isAttach](const Receipt& receipt, const ApplySummary& summary) {
    rememberInstalls({receipt.folder});
    if (!isUpdate) {
      finishInstall(QString());
      return;
    }
    QString note = isAttach ? QStringLiteral("Plugins added: %1 files written").arg(summary.written)
      : isPluginChange ? QStringLiteral("Plugins changed: %1 written, %2 deleted").arg(summary.written).arg(summary.deleted)
      : receipt.isAttached() ? QStringLiteral("Plugins updated: %1 written, %2 deleted").arg(summary.written).arg(summary.deleted)
      : QStringLiteral("Updated to %1: %2 written, %3 deleted").arg(receipt.client.version).arg(summary.written).arg(summary.deleted);
    if (!summary.replaced.isEmpty()) {
      QStringList named = summary.replaced.mid(0, 3);
      if (summary.replaced.size() > 3) {
        named.append(QStringLiteral("%1 more").arg(summary.replaced.size() - 3));
      }
      note += QStringLiteral(", replaced files that were already there: %1").arg(named.join(QStringLiteral(", ")));
    }
    if (!summary.kept.isEmpty()) {
      QStringList named = summary.kept.mid(0, 3);
      if (summary.kept.size() > 3) {
        named.append(QStringLiteral("%1 more").arg(summary.kept.size() - 3));
      }
      note += QStringLiteral(", kept as you had them: %1").arg(named.join(QStringLiteral(", ")));
    }
    finishInstall(note + QLatin1Char('.'));
  });
  connect(installJob, &InstallJob::failed, this, &MainWindow::finishInstall);
  connect(installJob, &InstallJob::cancelled, this, [this] {
    finishInstall(QStringLiteral("The install was cancelled. Finished downloads are kept for next time."));
  });
  installJob->start();
  refreshInstallState();
}

void MainWindow::finishInstall(const QString& note)
{
  installJob->deleteLater();
  installJob = nullptr;
  if (note.isEmpty()) {
    installNotes.remove(installingGameId);
  } else {
    installNotes.insert(installingGameId, note);
  }
  installingGameId.clear();
  installingLabel.clear();
  rescanLibrary();
  refreshInstallState();
}

void MainWindow::chooseLibraryRoot()
{
  const QString chosen = QFileDialog::getExistingDirectory(this, QStringLiteral("Game library folder"), libraryRoot());
  if (chosen.isEmpty()) {
    return;
  }
  QStringList known;
  for (const Receipt& receipt : libraryScan.receipts) {
    known.append(receipt.folder);
  }
  rememberInstalls(known);
  settings.setValue(QStringLiteral("library/root"), QDir::toNativeSeparators(chosen));
  settingsPage->setLibraryRoot(libraryRoot());
  rescanLibrary();
  refreshInstallState();
}

void MainWindow::showCollectionProblem(const QString& message)
{
  hasSelectedGame = false;
  libraryAction = LibraryAction::retry;
  libraryPane->showMessage(message, QStringLiteral("Retry"));
  if (leftStack->currentWidget() == libraryPane) {
    showLibrary();
  }
}

void MainWindow::applyPalette()
{
  const Palette& colors = ankhPalette();
  QPalette applicationPalette = qApp->palette();
  applicationPalette.setColor(QPalette::Link, colors.accent);
  applicationPalette.setColor(QPalette::LinkVisited, colors.accent);
  qApp->setPalette(applicationPalette);
  qApp->setStyleSheet(buildStyleSheet(colors));
  handle->setLineColor(colors.border.lighter(130));
  windowControls->applyPalette(colors);
  libraryPane->applyPalette(colors);
  gamePage->applyPalette(colors);
  userMenuButton->setColors(colors.text, colors.secondary, colors.border);
  settingsButton->setIcon(makeIcon(IconKind::settings, 24, colors.text));
  activityButton->setIcon(makeIcon(IconKind::activity, 24, colors.text));
  QPalette handlePalette = handle->palette();
  handlePalette.setColor(QPalette::Window, colors.base);
  handle->setPalette(handlePalette);
}
void MainWindow::showLibrary()
{
  libraryNavigation->setChecked(true);
  sessionsNavigation->setChecked(false);
  leftStack->setCurrentWidget(libraryPane);
  mainStack->setCurrentIndex(hasSelectedGame ? 1 : 0);
}

void MainWindow::showSettings(int section)
{
  libraryNavigation->setChecked(false);
  sessionsNavigation->setChecked(false);
  leftStack->setCurrentWidget(settingsPane);
  settingsPane->selectSection(section);
  settingsPage->showSection(section);
  mainStack->setCurrentWidget(settingsPage);
}

void MainWindow::setSidebarWidth(int width)
{
  const int clamped = qBound(minimumSidebarWidth, width, maximumSidebarWidth);
  sidebar->setFixedWidth(clamped);
  settings.setValue(QStringLiteral("window/sidebarWidth"), clamped);
}

void MainWindow::placeWindowControls()
{
  edgeGrain->setGeometry(rect());
  edgeGrain->raise();
  windowControls->move(width() - windowControls->width(), 0);
  windowControls->raise();
}

void MainWindow::openUpdateSheet()
{
  UpdateSheet sheet(pendingOffer, QString::fromLatin1(appVersion), this);
  if (installJob != nullptr) {
    sheet.holdFor(QStringLiteral("The install of %1").arg(installingLabel));
  }
  openSheet = &sheet;
  // The offer shown is as old as the last periodic check: ask again now, so Update installs the newest release.
  sheet.setChecking(true, QString());
  checkManifest();
  sheet.exec();
  openSheet = nullptr;
}

long MainWindow::hitTest(const QPoint& position) const
{
  if (!isMaximized()) {
    const bool onLeft = position.x() < resizeBorder;
    const bool onRight = position.x() >= width() - resizeBorder;
    const bool onTop = position.y() < resizeBorder;
    const bool onBottom = position.y() >= height() - resizeBorder;
    if (onTop && onLeft) return HTTOPLEFT;
    if (onTop && onRight) return HTTOPRIGHT;
    if (onBottom && onLeft) return HTBOTTOMLEFT;
    if (onBottom && onRight) return HTBOTTOMRIGHT;
    if (onLeft) return HTLEFT;
    if (onRight) return HTRIGHT;
    if (onTop) return HTTOP;
    if (onBottom) return HTBOTTOM;
  }
  if (position.y() < headerHeight) {
    const QWidget* child = childAt(position);
    if (child == windowControls->maximizeButton()) {
      return HTMAXBUTTON;
    }
    if (child == handle) {
      return HTCLIENT;
    }
    for (const QWidget* widget = child; widget != nullptr; widget = widget->parentWidget()) {
      if (qobject_cast<const QAbstractButton*>(widget) || qobject_cast<const QLineEdit*>(widget) || qobject_cast<const QAbstractScrollArea*>(widget)) {
        return HTCLIENT;
      }
    }
    return HTCAPTION;
  }
  return HTCLIENT;
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
  if (eventType != "windows_generic_MSG") {
    return QWidget::nativeEvent(eventType, message, result);
  }
  MSG* msg = static_cast<MSG*>(message);
  switch (msg->message) {
  case WM_HOTKEY:
    if (msg->wParam == nextGameHotkey || msg->wParam == previousGameHotkey) {
      bringNextToFront(msg->wParam == nextGameHotkey ? 1 : -1);
      *result = 0;
      return true;
    }
    break;
  case WM_NCCALCSIZE:
    if (msg->wParam) {
      if (IsZoomed(msg->hwnd)) {
        auto* parameters = reinterpret_cast<NCCALCSIZE_PARAMS*>(msg->lParam);
        const UINT dpi = GetDpiForWindow(msg->hwnd);
        const int frameX = GetSystemMetricsForDpi(SM_CXFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
        const int frameY = GetSystemMetricsForDpi(SM_CYFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
        parameters->rgrc[0].left += frameX;
        parameters->rgrc[0].right -= frameX;
        parameters->rgrc[0].top += frameY;
        parameters->rgrc[0].bottom -= frameY;
      }
      *result = 0;
      return true;
    }
    break;
  case WM_NCHITTEST: {
    POINT point{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
    ScreenToClient(msg->hwnd, &point);
    const qreal ratio = devicePixelRatioF();
    *result = hitTest(QPoint(qRound(point.x / ratio), qRound(point.y / ratio)));
    return true;
  }
  case WM_NCMOUSEMOVE:
    if (msg->wParam == HTMAXBUTTON) {
      windowControls->maximizeButton()->setNonClientState(true, isMaximizePressed);
      TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT, msg->hwnd, 0};
      TrackMouseEvent(&track);
    } else {
      windowControls->maximizeButton()->setNonClientState(false, false);
    }
    break;
  case WM_NCMOUSELEAVE:
    isMaximizePressed = false;
    windowControls->maximizeButton()->setNonClientState(false, false);
    break;
  case WM_NCLBUTTONDOWN:
    if (msg->wParam == HTMAXBUTTON) {
      isMaximizePressed = true;
      windowControls->maximizeButton()->setNonClientState(true, true);
      *result = 0;
      return true;
    }
    break;
  case WM_NCLBUTTONUP:
    if (msg->wParam == HTMAXBUTTON) {
      isMaximizePressed = false;
      windowControls->maximizeButton()->setNonClientState(true, false);
      if (isMaximized()) {
        showNormal();
      } else {
        showMaximized();
      }
      *result = 0;
      return true;
    }
    break;
  }
  return QWidget::nativeEvent(eventType, message, result);
}

void MainWindow::showEvent(QShowEvent* event)
{
  QWidget::showEvent(event);
  const MARGINS margins{1, 1, 1, 1};
  DwmExtendFrameIntoClientArea(reinterpret_cast<HWND>(winId()), &margins);
  SetWindowPos(reinterpret_cast<HWND>(winId()), nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  if (!isSizeApplied) {
    isSizeApplied = true;
    resize(desiredSize);
  }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
  QWidget::resizeEvent(event);
  placeWindowControls();
}

void MainWindow::changeEvent(QEvent* event)
{
  QWidget::changeEvent(event);
  if (event->type() == QEvent::WindowStateChange) {
    windowControls->setMaximized(isMaximized());
  }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
  if (!isMaximized() && !isMinimized()) {
    settings.setValue(QStringLiteral("window/size"), size());
  }
  QWidget::closeEvent(event);
}
