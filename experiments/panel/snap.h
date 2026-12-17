// Dispositions depuis la fenêtre : le pointeur posé sur le bouton agrandir (décoration Sora)
// appelle offer() ; un script KWin éphémère renvoie la position du pointeur et la fenêtre
// dessous (at) ; le shell affiche SnapMenu.qml sous le pointeur ; le choix est appliqué
// par le tuilage rapide de KWin (moitiés, quarts), qui garde la taille d'origine pour
// la restauration, ou par l'agrandissement.
#pragma once
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QObject>
#include <QPoint>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <QtDBus>

class Snap : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Snap")
    Q_PROPERTY(bool open READ isOpen NOTIFY changed)
public:
    Snap() {
        closer.setSingleShot(true);
        closer.setInterval(400);
        connect(&closer, &QTimer::timeout, this, &Snap::close);
    }
    bool isOpen() const { return shown; }
    QPoint point() const { return where; }
    static QStringList zones() {
        return {"Left", "Right", "TopLeft", "TopRight", "BottomLeft", "BottomRight", "Maximize"};
    }
    // Lance un script KWin le temps d'un appel. KWin décharge un script en différé : un nom
    // neuf à chaque fois (même nom refusé tant que l'ancien existe), le précédent déchargé.
    static void runScript(const QString &base, const QString &code) {
        static QMap<QString, int> runs;
        const int n = ++runs[base];
        const auto name = QStringLiteral("%1-%2").arg(base).arg(n);
        const auto dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
        const auto path = QDir(dir.isEmpty() ? QDir::tempPath() : dir).filePath(base + ".js");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
        file.write(code.toUtf8());
        file.close();
        QDBusInterface scripting("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting");
        if (n > 1) scripting.call("unloadScript", QStringLiteral("%1-%2").arg(base).arg(n - 1));
        const QDBusReply<int> id = scripting.call("loadScript", path, name);
        if (!id.isValid() || id.value() < 0) return;
        // Pas /Scripting/Script<id> : KWin numérote par le nombre de scripts chargés, un numéro
        // déjà pris après un déchargement. start() lance les scripts pas encore démarrés.
        scripting.call("start");
    }

public slots:
    // Décoration : pointeur posé sur agrandir. Demande à KWin où il est et quelle fenêtre est dessous.
    void offer() {
        closer.stop();
        runScript("sora-snap-where", QStringLiteral(R"JS(
const p = workspace.cursorPos;
let hit = null;
for (const w of workspace.stackingOrder) {
    const g = w.frameGeometry;
    if (w.normalWindow && !w.minimized && w.maximizable && p.x >= g.x && p.x < g.x + g.width && p.y >= g.y && p.y < g.y + g.height) hit = w;
}
callDBus("org.sora.Probe", "/Snap", "org.sora.Snap", "at", [p.x, p.y, hit ? hit.internalId.toString() : ""].join(" "));
)JS"));
    }
    // Pointeur reparti du bouton (ou du menu) : fermeture après un court délai.
    void withdraw() { if (shown) closer.start(); }
    // Pointeur entré dans le menu : il reste ouvert.
    void keep() { closer.stop(); }
    // Réponse du script : « x y identifiant ».
    void at(const QString &reply) {
        const auto parts = reply.split(' ');
        static const QRegularExpression uuid("^\\{[0-9a-fA-F-]+\\}$");
        if (parts.size() != 3 || !uuid.match(parts[2]).hasMatch()) return;
        where = QPoint(qRound(parts[0].toDouble()), qRound(parts[1].toDouble()));
        target = parts[2];
        shown = true;
        emit changed();
    }
    void apply(const QString &zone) {
        if (!shown || !zones().contains(zone)) return;
        runScript("sora-snap-apply", QStringLiteral(R"JS(
const id = "%1", zone = "%2";
const w = workspace.windowList().find(c => c.internalId.toString() === id);
if (w) {
    workspace.activeWindow = w;
    if (zone === "Maximize") {
        if (w.tile) w.tile = null;
        w.setMaximize(true, true);
    } else {
        if (w.maximizeMode) w.setMaximize(false, false);
        if (w.tile) w.tile = null;
        workspace["slotWindowQuickTile" + zone]();
    }
}
)JS").arg(target, zone));
        close();
    }
    void close() {
        closer.stop();
        if (!shown) return;
        shown = false;
        emit changed();
    }
    // Essais : état et position du menu (coin haut gauche, coordonnées globales).
    QString describe() const {
        return QString::fromUtf8(QJsonDocument::fromVariant(QVariantMap{
            {"open", shown}, {"target", target}, {"x", menuPos.x()}, {"y", menuPos.y()}}).toJson(QJsonDocument::Compact));
    }
public:
    void setMenuPos(QPoint p) { menuPos = p; }
signals:
    void changed();
private:
    QTimer closer;
    QPoint where, menuPos;
    QString target;
    bool shown = false;
};
