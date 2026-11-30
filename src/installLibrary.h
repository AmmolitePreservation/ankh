#pragma once

#include "ammoliteClient.h"

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <optional>

struct InstalledPackage {
  QString name;
  QString version;
  QString sha256;
};

struct OwnedFile {
  QString package;
  qint64 byteSize;
  quint32 crc32;
  bool isWriteOnce;
};

struct Receipt {
  QString folder;
  InstalledPackage client;
  QList<InstalledPackage> plugins;
  QMap<QString, OwnedFile> files;
  // Set for plugins attached to the player's own copy of a game: there is no client package, and the folder is theirs.
  QString attachedGame;
  QString attachedVariant;

  bool isAttached() const { return !attachedGame.isEmpty(); }
};

struct LibraryScan {
  QList<Receipt> receipts;
  QStringList problems;
};

QString defaultLibraryRoot();
QString libraryRootProblem(const QString& root);
QString installFolderNameFor(const Package& client);
// The full path of the one installed file with that name, whatever folder of the install a package put it in. Empty,
// with the problem, when the install holds none or more than one.
QString installedProgramPath(const Receipt& receipt, const QString& fileName, QString& problem);
QString receiptPath(const QString& folder);
QString writeReceipt(const Receipt& receipt);
std::optional<Receipt> readReceipt(const QString& folder, QString& problem);
LibraryScan scanLibrary(const QString& root, const QStringList& rememberedFolders);
const Receipt* receiptForClient(const QList<Receipt>& receipts, const QString& clientName);
const Receipt* receiptForAttached(const QList<Receipt>& receipts, const QString& game, const QString& variant);
// A note left by the last install, update or start comes before the game's own state, so an update on offer or a
// problem with the install never hides why the last attempt failed.
QString statusLine(const QString& note, const QString& state);
