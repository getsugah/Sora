#include "appimage.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtEndian>

namespace {
QByteArray head(const QString &path, int size) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(size) : QByteArray();
}

// Début de l'archive : fin de la table des sections de l'exécutable ELF64.
qint64 payloadOffset(const QString &path) {
    const auto h = head(path, 64);
    if (h.size() < 64 || h[4] != 2 || h[5] != 1) return -1;  // ELF64 petit-boutiste
    const auto shoff = qFromLittleEndian<quint64>(h.constData() + 0x28);
    const auto entry = qFromLittleEndian<quint16>(h.constData() + 0x3A);
    const auto count = qFromLittleEndian<quint16>(h.constData() + 0x3C);
    const qint64 offset = qint64(shoff + quint64(entry) * count);
    return offset > 0 && offset < QFileInfo(path).size() ? offset : -1;
}

bool extract(const QString &image, qint64 offset, const QString &dest, const QStringList &patterns) {
    QProcess p;
    p.start("unsquashfs", QStringList{"-n", "-f", "-o", QString::number(offset), "-d", dest, image} + patterns);
    return p.waitForFinished(20000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}

QString applicationsDir() {
    return QDir::home().filePath("Applications");
}
QString entriesDir() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/applications";
}
}

bool AppImage::detect(const QString &path) {
    const auto h = head(path, 11);
    return h.size() == 11 && h.startsWith("\x7f" "ELF") && h.mid(8, 3) == QByteArray("AI\x02", 3);
}

QString AppImage::run(const QString &path, bool allow) {
    QFile file(path);
    if (!QFileInfo(path).isExecutable()) {
        if (!allow) return "Ce programme n’est pas autorisé à s’exécuter.";
        if (!file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser))
            return "Impossible de rendre ce programme exécutable.";
    }
    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("QT_WAYLAND_SHELL_INTEGRATION");
    QProcess p;
    p.setProgram(path);
    p.setProcessEnvironment(env);
    p.setWorkingDirectory(QFileInfo(path).absolutePath());
    return p.startDetached() ? QString() : "Le programme n’a pas pu démarrer.";
}

QString AppImage::integrate(const QString &path, QString *name) {
    if (!detect(path)) return "Ce fichier n’est pas un AppImage reconnu.";
    const qint64 offset = payloadOffset(path);
    if (offset < 0) return "Structure de l’AppImage illisible.";
    QTemporaryDir work;
    if (!work.isValid()) return "Dossier temporaire indisponible.";
    const QString root = work.filePath("x");
    if (!extract(path, offset, root, {"*.desktop", ".DirIcon"}))
        return "Lecture de l’AppImage impossible (unsquashfs).";
    const auto desktops = QDir(root).entryInfoList({"*.desktop"}, QDir::Files);
    if (desktops.isEmpty()) return "Cet AppImage ne contient pas de fiche d’application.";
    const QString id = desktops.first().completeBaseName();
    if (!QRegularExpression("^[A-Za-z0-9._-]+$").match(id).hasMatch()) return "Identifiant d’application invalide.";

    // Icône : .DirIcon, ou le fichier qu'il désigne s'il s'agit d'un lien.
    QString icon = root + "/.DirIcon";
    const QFileInfo dirIcon(icon);
    if (dirIcon.isSymLink()) {
        const auto target = QFileInfo(dirIcon.symLinkTarget()).fileName();
        if (!target.isEmpty() && extract(path, offset, root, {target})) icon = root + "/" + target;
    }

    QFile source(desktops.first().absoluteFilePath());
    if (!source.open(QIODevice::ReadOnly | QIODevice::Text)) return "Fiche d’application illisible.";
    QStringList kept;
    QString exec;
    bool group = false;
    for (const auto &line : QString::fromUtf8(source.readAll()).split('\n')) {
        const auto t = line.trimmed();
        if (t.startsWith('[')) { group = t == "[Desktop Entry]"; continue; }
        if (!group || t.isEmpty() || t.startsWith('#')) continue;
        const auto key = t.section('=', 0, 0).trimmed();
        const auto value = t.section('=', 1).trimmed();
        if (key == "Exec") { exec = value; continue; }
        if (key == "Name" && name) *name = value;
        if (key == "TryExec" || key == "Icon" || key == "Actions" || key.startsWith("X-AppImage")) continue;
        kept << t;
    }
    if (exec.isEmpty()) return "La fiche de l’AppImage n’indique pas de commande.";

    // Copie rangée dans ~/Applications.
    QDir().mkpath(applicationsDir());
    const QString dest = QDir(applicationsDir()).filePath(QFileInfo(path).fileName());
    if (QRegularExpression(R"(["`$\\])").match(dest).hasMatch()) return "Nom de fichier non pris en charge.";
    if (QFileInfo(path).canonicalFilePath() != QFileInfo(dest).canonicalFilePath()) {
        QFile::remove(dest);
        if (!QFile::copy(path, dest)) return "Copie vers ~/Applications impossible.";
    }
    QFile copy(dest);
    copy.setPermissions(copy.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);

    // Version précédente de la même application : retirée de ~/Applications.
    const QString entryPath = entriesDir() + "/" + id + ".desktop";
    QFile previous(entryPath);
    if (previous.open(QIODevice::ReadOnly | QIODevice::Text)) {
        for (const auto &line : QString::fromUtf8(previous.readAll()).split('\n')) {
            if (!line.startsWith("X-AppImage-Path=")) continue;
            const QString old = line.section('=', 1);
            if (old != dest && QFileInfo(old).absolutePath() == applicationsDir() && detect(old)) QFile::remove(old);
        }
    }

    QString iconValue = "application-x-executable";
    if (QFileInfo(icon).isFile() && !QFileInfo(icon).isSymLink()) {
        const auto mime = QMimeDatabase().mimeTypeForFile(icon, QMimeDatabase::MatchContent).name();
        const QString ext = mime == "image/svg+xml" ? "svg" : mime == "image/png" ? "png" : QString();
        if (!ext.isEmpty()) {
            const QString icons = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/icons/sora-appimages";
            QDir().mkpath(icons);
            const QString saved = icons + "/" + id + "." + ext;
            QFile::remove(saved);
            if (QFile::copy(icon, saved)) iconValue = saved;
        }
    }

    // Exec : chemin entre guillemets, arguments d'origine conservés (%U…).
    const QString args = exec.section(QRegularExpression("\\s+"), 1);
    QString quoted = dest;
    quoted.replace("%", "%%");
    QDir().mkpath(entriesDir());
    QSaveFile out(entryPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) return "Écriture de la fiche impossible.";
    QStringList lines{"[Desktop Entry]"};
    lines << kept << "Exec=\"" + quoted + "\"" + (args.isEmpty() ? "" : " " + args)
          << "Icon=" + iconValue << "X-AppImage-Path=" + dest << "";
    out.write(lines.join('\n').toUtf8());
    return out.commit() ? QString() : "Écriture de la fiche impossible.";
}
