#pragma once

#include "gameCatalog.h"
#include "gameLoginStore.h"

#include <QDialog>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// The logins kept on this computer for an attached game, or for one community server of a museum game: add one,
// replace its password, or remove it. Passwords are typed, saved to Windows Credential Manager, and never shown again.
class GameLoginDialog : public QDialog {
  Q_OBJECT

public:
  GameLoginDialog(const Game& game, QWidget* parent = nullptr);
  // A community server's logins follow the game's own sign-in rules, since the game reads the same entries.
  GameLoginDialog(const Game& game, const QString& server, QWidget* parent = nullptr);

protected:
  void showEvent(QShowEvent* event) override;

private:
  void refreshList();
  void save();
  void removeSelected();

  void build(const QString& heading, const QString& explanation);

  GameLoginStore store;
  bool isCommunityServer = false;
  QListWidget* list;
  QLineEdit* username;
  QLineEdit* password;
  QPushButton* saveButton;
  QPushButton* removeButton;
  QLabel* note;
};
