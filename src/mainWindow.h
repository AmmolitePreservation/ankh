#pragma once

#include "ammoliteClient.h"
#include "credentialStore.h"
#include "gameCatalog.h"
#include "installJob.h"
#include "installLibrary.h"
#include "palette.h"
#include "sessionProcesses.h"
#include "sessionProfiles.h"
#include "sessionReport.h"
#include "updateOffer.h"

#include <QElapsedTimer>
#include <QMap>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QWidget>

class EdgeGrain;
class GamePage;
class LibraryPane;
class QAction;
class QPushButton;
class QStackedWidget;
class QSvgWidget;
class SettingsPage;
class SettingsPane;
class SessionsPage;
class QProcessEnvironment;
class SignInDialog;
class UpdateSheet;
class UserMenuButton;
class WindowControls;

class SplitHandle : public QWidget {
  Q_OBJECT

public:
  explicit SplitHandle(QWidget* parent = nullptr);

  void setLineColor(const QColor& color);

signals:
  void dragged(int globalX);

protected:
  void paintEvent(QPaintEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;

private:
  QColor lineColor;
};

class MainWindow : public QWidget {
  Q_OBJECT

public:
  MainWindow();

protected:
  bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void changeEvent(QEvent* event) override;
  void closeEvent(QCloseEvent* event) override;

private:
  void applyPalette();
  void showLibrary();
  void showSettings(int section);
  void enterSignedInState(const SignedInUser& user);
  void enterSignedOutState(const QString& note);
  void checkManifest();
  void applyManifest(const Manifest& manifest, const QByteArray& etag);
  void showCollection(const Manifest& manifest);
  void showCollectionProblem(const QString& message);
  void openSignIn(const QString& note, bool isCreatingAccount);
  void setSidebarWidth(int width);
  void placeWindowControls();
  void openUpdateSheet();
  QString libraryRoot() const;
  QStringList rememberedInstalls() const;
  void rememberInstalls(const QStringList& folders);
  void rescanLibrary();
  void rebuildGames();
  const Receipt* receiptFor(const Game& game) const;
  void refreshInstallState();
  void startInstall(const Game& game);
  void startUpdate(const Game& game);
  void startAttach(const Game& game);
  void refreshAttachedChoices();
  void refreshCommunityChoices();
  void writeCommunityFile(const Game& game, const struct CommunityServerSource& source);
  void startCommunityGame(const Game& game, const QString& server, const QString& username);
  void startLaunch(const Game& game, const QString& world, const QString& username);
  void startMuseumGame(const Game& game);
  void startMuseumProcess(const Game& game, const QString& program, const QString& launchGrant);
  void startPluginChange(const Game& game, const QStringList& optionalPluginNames);
  QProcessEnvironment museumEnvironment(const Game& game, const QString& launchGrant) const;
  void showSessions();
  void saveSessionProfiles(const QList<SessionProfile>& profiles, const QString& selected);
  QList<Game> installedMuseumGames() const;
  QMap<QString, int> communityClientLimits(const Game& game) const;
  void refreshSessionChoices();
  // The installed game ThwargLauncher starts copies of, and its community servers.
  std::optional<Game> thwargLauncherGame() const;
  // The button asks first; an import by itself, or asked for from a game, says on the page what it did.
  enum class ThwargLauncherReason { button, noProfiles, game };
  void importThwargLauncher(ThwargLauncherReason reason);
  void listenForImportRequests();
  bool hasTriedImport = false;
  void refreshSessionStates();
  void startSessionProfile(const QString& profileName, bool isOnlyTicked);
  struct RunningCopy;
  void startSessionCopy(int startID);
  void healSessions();
  void askSessions();
  void advanceStartQueue();
  void arrangeSessionWindows();
  void placeSessionWindow(RunningCopy& running, const QRect& place, bool isSmall);
  void bringNextToFront(int step);
  void stopSessionProfile(const QString& profileName);
  QString describeCopy(const SessionCopy& copy) const;
  void bringSessionCopyToFront(const QString& profileName, int copyIndex);
  void refreshPluginState();
  void runPlan(const Game& game, const InstallPlan& plan);
  void finishInstall(const QString& note);
  void chooseLibraryRoot();
  long hitTest(const QPoint& position) const;

  enum class LibraryAction { signIn, retry };

  QSettings settings;
  AmmoliteClient* client;
  CredentialStore tokenStore;
  SignInDialog* signInDialog;
  WindowControls* windowControls;
  EdgeGrain* edgeGrain;
  QWidget* sidebar;
  SplitHandle* handle;
  QSvgWidget* wordmarkImage;
  QStackedWidget* leftStack;
  QStackedWidget* mainStack;
  LibraryPane* libraryPane;
  SettingsPane* settingsPane;
  GamePage* gamePage;
  SettingsPage* settingsPage;
  QPushButton* libraryNavigation;
  QPushButton* settingsButton;
  QPushButton* activityButton;
  UserMenuButton* userMenuButton;
  QAction* signInAction;
  QAction* signOutAction;
  QTimer updateTimer;
  QByteArray manifestEtag;
  QString updateStatus;
  UpdateOffer pendingOffer;
  UpdateSheet* openSheet = nullptr;
  LibraryAction libraryAction = LibraryAction::signIn;
  bool hasSelectedGame = false;
  bool hasCollection = false;
  QList<World> worlds;
  QList<Package> packages;
  QList<AttachedGame> attachedGames;
  LibraryScan libraryScan;
  // A copy a profile started or is about to start; processID is 0 until it runs, and state says why when it does not.
  struct RunningCopy {
    int startID;
    QString profile;
    SessionCopy copy;
    qint64 processID = 0;
    QString state;
    // From the start of the game on; null when it was gone before Ankh could look.
    std::shared_ptr<WatchedProcess> process;
    // When its window stopped answering, and when Ankh started it again, by sessionClock's milliseconds.
    std::optional<qint64> silentSince;
    QList<qint64> restartedAt;
    // What the game last said; std::nullopt before it has, and of one that does not.
    std::optional<SessionReport> report;
    // It has been in the world since it started, and since when it is back at the sign-in screen with nobody at it.
    bool wasInWorld = false;
    std::optional<qint64> droppedSince;
    // Why Ankh ended it, until it is started again.
    QString endReason;
    // Where Ankh has put its window; empty for over its monitor, where it puts itself.
    QRect place;
  };
  SessionsPage* sessionsPage = nullptr;
  QPushButton* sessionsNavigation = nullptr;
  QList<SessionProfile> sessionProfiles;
  QList<RunningCopy> runningCopies;
  int nextStartID = 1;
  QElapsedTimer sessionClock;
  // The copies waiting to start, in order, and the one before them with the time it was started.
  QList<int> startQueue;
  QTimer startQueueTimer;
  // The games that share a screen, the large one first (updatePlaces), and what is looked at to follow the one in front.
  QList<int> arrangedPlaces;
  // The large one's, when the small ones are on another.
  QString largeScreen;
  QTimer arrangeTimer;
  std::optional<int> lastStarted;
  qint64 lastStartedAt = 0;
  QTimer sessionTimer;
  static constexpr int stopWaitSeconds = 30;
  static constexpr int restartDelaySeconds = 10;
  static constexpr int signInWaitSeconds = 60;
  static constexpr int firstReportSeconds = 10;
  static constexpr int nextGameHotkey = 1;
  static constexpr int previousGameHotkey = 2;
  inline static const QString closingState = QStringLiteral("Closing");
  inline static const QString forcedState = QStringLiteral("Ended by Ankh");
  Game shownGame{};
  InstallJob* installJob = nullptr;
  class TurbineLauncher* launcher = nullptr;
  class CommunityServerFeed* communityFeed = nullptr;
  QMap<QString, QStringList> attachedWorlds;
  QMap<QString, QString> attachedWorldProblems;
  QString launchingGameId;
  QString listingWorldsGameId;
  QString installingGameId;
  QString installingLabel;
  QString installStepText;
  qint64 installDone = 0;
  qint64 installTotal = 0;
  QMap<QString, QString> installNotes;
  QSize desiredSize;
  bool isSizeApplied = false;
  bool isMaximizePressed = false;
};
