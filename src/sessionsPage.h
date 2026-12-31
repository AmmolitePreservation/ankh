#pragma once

#include "sessionProfiles.h"

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QVBoxLayout;

// A server a copy can sign in to: the game's own world, where the player's own account signs in, or a community
// server with the logins saved for it.
struct SessionServerChoice {
  QString name;
  bool isWorld = false;
  QStringList accounts;
  std::optional<int> clientLimit;
};

struct SessionGameChoice {
  QString gameID;
  QString label;
  QString title;
  bool takesCharacter = false;
  QList<SessionServerChoice> servers;
};

// The Sessions page: profiles, each a named set of copies of installed games that start together, with each copy's state.
class SessionsPage : public QWidget {
  Q_OBJECT

public:
  explicit SessionsPage(QWidget* parent = nullptr);

  void setProfiles(const QList<SessionProfile>& profiles, const QString& selected);
  void setChoices(const QList<SessionGameChoice>& choices);
  void setCopyStatuses(const QStringList& statuses);
  void setLimits(const QMap<QString, int>& limits, const QStringList& overriddenServers);
  void setNote(const QString& note);
  void setSecondsApart(int seconds);
  // ThwargLauncher's files are there to take over.
  void setImportOffered(bool isOffered);
  QString selectedProfile() const;
  int secondsApart() const;

signals:
  void profilesEdited(const QList<SessionProfile>& profiles, const QString& selected);
  void profileSelected(const QString& name);
  void startRequested(const QString& profileName, bool isOnlyTicked);
  void copyTicked(const QString& profileName, int copyIndex, bool isTicked);
  void stopAllRequested(const QString& profileName);
  void bringToFrontRequested(const QString& profileName, int copyIndex);
  void limitOverrideChanged(const QString& server, bool isOverridden);
  void secondsApartChanged(int seconds);
  void keptRunningChanged(const QString& profileName, bool isKeptRunning);
  void arrangedChanged(const QString& profileName, bool isArranged);
  void smallScreenChanged(const QString& profileName, const QString& screen);
  void importRequested();

private:
  void showSelectedProfile();
  void newProfile();
  void renameProfile();
  void deleteProfile();
  void addCopy();
  void removeCopy();
  void takeTick(int row);
  void updateButtons();
  void showSmallScreens();
  int selectedIndex() const;
  QString copyGameLabel(const SessionCopy& copy) const;

  QList<SessionProfile> profiles;
  QList<SessionGameChoice> choices;
  QStringList copyStatuses;
  QMap<QString, int> shownLimits;
  QStringList shownOverrides;
  QComboBox* profileList;
  QPushButton* newButton;
  QPushButton* renameButton;
  QPushButton* deleteButton;
  QPushButton* importButton;
  QTableWidget* copyTable;
  QPushButton* addButton;
  QPushButton* removeButton;
  QPushButton* frontButton;
  QSpinBox* secondsApartBox;
  QCheckBox* arrangedBox;
  QWidget* smallScreenRow;
  QComboBox* smallScreenBox;
  QCheckBox* keptRunningBox;
  QPushButton* startTickedButton;
  QPushButton* startButton;
  QPushButton* stopButton;
  QWidget* limitArea;
  QVBoxLayout* limitLayout;
  QLabel* note;
};
