#include "hako.h"
#include "appimage.h"
#include "sendto.h"
#include "volumes.h"
#include "transfers.h"
#include <QDBusObjectPath>
#include <QProcess>
#include <QStandardPaths>
#include <QGuiApplication>
#include <QDesktopServices>
#include <QUrl>

class Receiver : public QObject {
    Q_OBJECT
public:
    QUrl received;
    Q_INVOKABLE void capture(QUrl url) { received = url; }
};
#include <QQmlEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <QQmlExpression>
#include <QTemporaryDir>
#include <QDir>
#include <QTimer>
#include <QElapsedTimer>
#include <QEventLoop>
#include <sys/stat.h>

#define CHECK(expr) do { if (!(expr)) { qCritical() << #expr << __LINE__; return 1; } } while (false)
#define CHECK_VOID(expr) do { if (!(expr)) qFatal("%s %d", #expr, __LINE__); } while (false)
int main(int argc, char **argv) {
    QTemporaryDir home;
    CHECK(argc == 2 && home.isValid());
    qputenv("HOME", home.path().toUtf8());
    QTemporaryDir runtime;
    CHECK(runtime.isValid());
    QDir mounts(runtime.path());
    CHECK(mounts.mkpath("gvfs/smb-share:server=nas,share=photos"));
    CHECK(mounts.mkpath("gvfs/mtp:host=telephone"));
    qputenv("XDG_RUNTIME_DIR", runtime.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", runtime.path().toUtf8() + "/config");
    qputenv("XDG_CACHE_HOME", runtime.path().toUtf8() + "/cache");
    qputenv("XDG_DATA_HOME", runtime.path().toUtf8() + "/data");
    QGuiApplication app(argc, argv);
    QDir dir(home.path());
    CHECK(dir.mkpath("Été ici/images"));
    CHECK(dir.mkdir("Documents"));
    Hako h;
    CHECK(h.singleClick());
    CHECK(HakoPreferences::setSingleClick(false) && !h.singleClick());
    CHECK(HakoPreferences::setSingleClick(true) && h.singleClick());
    h.open(h.home());
    auto ready = [&] {
        QEventLoop loop;
        QTimer::singleShot(5000, &loop, &QEventLoop::quit);
        QObject::connect(&h, &Hako::changed, &loop, [&] {
            if (!h.property("busy").toBool()) loop.quit();
        });
        QElapsedTimer deadline; deadline.start();
        while (h.property("busy").toBool() && deadline.elapsed() < 5000) loop.exec();
        return !h.property("busy").toBool();
    };
    auto path = [&] { return h.property("path").toString(); };
    CHECK(ready() && path() == home.path() && !h.back());
    CHECK(h.property("items").toList().size() == 2 && h.property("space").toString().contains("libres")
          && h.property("usage").toDouble() > 0 && h.property("usage").toDouble() <= 1);
    if (h.property("places").toList().isEmpty()) {
        QEventLoop loop;
        QObject::connect(&h, &Hako::placesChanged, &loop, &QEventLoop::quit);
        QTimer::singleShot(5000, &loop, &QEventLoop::quit);
        loop.exec();
    }
    QString section;
    QMap<QString,QString> sections;
    for (const auto &item : h.property("places").toList()) {
        const auto place = item.toMap();
        const auto label = place["label"].toString();
        if (place["icon"].toString().isEmpty()) section = label;
        else sections[label] = section;
    }
    CHECK(sections["smb-share:server=nas,share=photos"] == "Réseau");
    CHECK(sections["mtp:host=telephone"] == "Périphériques");

    // Disques vus par UDisks2 : reproduction du PC de Getsugah (clé Ventoy, Windows, Fedora, Debian).
    {
        using I = Volumes::Interfaces;
        Volumes::Objects disks;
        const QString B = "org.freedesktop.UDisks2.Block", F = "org.freedesktop.UDisks2.Filesystem",
                      P = "org.freedesktop.UDisks2.Partition";
        auto part = [&](QString name, QString drive, QString label, qulonglong size, bool system,
                        QString type, QByteArrayList mounts = {}, QString usage = "filesystem") {
            I ifs;
            ifs[B] = QVariantMap{{"IdUsage", usage}, {"IdLabel", label}, {"Size", size}, {"HintSystem", system},
                                 {"HintAuto", !system}, {"HintIgnore", false},
                                 {"Drive", QVariant::fromValue(QDBusObjectPath("/org/freedesktop/UDisks2/drives/" + drive))}};
            ifs[F] = QVariantMap{{"MountPoints", QVariant::fromValue(mounts)}};
            ifs[P] = QVariantMap{{"Type", type}};
            disks[QDBusObjectPath("/org/freedesktop/UDisks2/block_devices/" + name)] = ifs;
        };
        const qulonglong M = 1ull << 20, G = 1ull << 30;
        part("sda1", "ssd", "", 976 * M, true, "c12a7328-f81f-11d2-ba4b-00a0c93ec93b", {"/boot/efi"});
        part("sda2", "ssd", "", 861 * G, true, "0fc63daf-8483-4772-8e79-3d69d8477de4", {"/", "/home"});
        part("sdb1", "usb", "Ventoy", 7 * G, false, "0x07");
        part("sdb2", "usb", "VTOYEFI", 32 * M, false, "0xef");
        part("nvme1n1p1", "win", "", 100 * M, true, "c12a7328-f81f-11d2-ba4b-00a0c93ec93b");
        part("nvme1n1p3", "win", "", 930 * G, true, "ebd0a0a2-b9e5-4433-87c0-68b6b72699c7");
        part("nvme1n1p4", "win", "", 754 * M, true, "de94bba4-06d1-4d40-a16a-bfd50179d6ac");
        part("nvme0n1p1", "fed", "", 600 * M, true, "c12a7328-f81f-11d2-ba4b-00a0c93ec93b");
        part("nvme0n1p2", "fed", "", 2 * G, true, "0fc63daf-8483-4772-8e79-3d69d8477de4");
        part("nvme0n1p3", "fed", "fedora", 929 * G, true, "0fc63daf-8483-4772-8e79-3d69d8477de4");
        part("sda3", "ssd", "", 31 * G, true, "0657fd6d-a4ab-43c4-84e5-0933c84b4f4f", {}, "other");
        QStringList labels;
        for (const auto &v : Volumes::describe(disks)) labels << v.toMap()["label"].toString();
        if (labels != QStringList({"Ventoy", "fedora", "Volume de 999 Go"})) qCritical() << labels;
        CHECK(labels == QStringList({"Ventoy", "fedora", "Volume de 999 Go"}));
        const auto ventoy = Volumes::describe(disks).first().toMap();
        CHECK(ventoy["removable"].toBool() && !ventoy["mounted"].toBool() && ventoy["target"].toString().isEmpty()
              && ventoy["drive"] == "/org/freedesktop/UDisks2/drives/usb");
        // Montage automatique : seulement les supports amovibles nouvellement apparus.
        QSet<QString> known;
        CHECK(Volumes::automountable(disks, known) == QStringList({"/org/freedesktop/UDisks2/block_devices/sdb1"}));
        known.insert("/org/freedesktop/UDisks2/block_devices/sdb1");
        CHECK(Volumes::automountable(disks, known).isEmpty());
        part("sdb1", "usb", "Ventoy", 7 * G, false, "0x07", {QByteArray("/media/getsugah/Ventoy\0", 23)});
        const auto mounted = Volumes::describe(disks).first().toMap();
        CHECK(mounted["mounted"].toBool() && mounted["target"] == "/media/getsugah/Ventoy");
        qInfo("SORA_VOLUMES_OK");
    }
    qmlRegisterType<Hako>("Sora.Files", 1, 0, "HakoModel");
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl::fromLocalFile(QString::fromUtf8(argv[1])));
    if (!component.isReady()) qCritical() << component.errors();
    CHECK(component.isReady());
    QScopedPointer<QObject> view(component.createWithInitialProperties({{"browser", QVariant::fromValue(&h)}}));
    CHECK(view);
    auto evaluate = [&](const QString &code) {
        QQmlExpression expression(qmlContext(view.data()), view.data(), code);
        auto result = expression.evaluate();
        if (expression.hasError()) qFatal("%s", qPrintable(expression.error().toString()));
        return result;
    };
    CHECK(evaluate("zoom").toInt() == 52);
    evaluate("wheelZoom(60,0)");
    CHECK(evaluate("zoom").toInt() == 52);
    evaluate("wheelZoom(60,0)");
    CHECK(evaluate("zoom").toInt() == 60);
    evaluate("wheelZoom(0,-40)");
    CHECK(evaluate("zoom").toInt() == 52);
    evaluate("resizeIcons(100)");
    CHECK(evaluate("zoom").toInt() == 108);
    evaluate("resizeIcons(-100)");
    CHECK(evaluate("zoom").toInt() == 28);
    evaluate("query = 'ÉTÉ'");
    CHECK(evaluate("entries.length").toInt() == 1);
    evaluate("select(0,0)");
    CHECK(evaluate("selected[0]").toString() == dir.filePath("Été ici"));
    evaluate("query = 'absent'");
    CHECK(!evaluate("selected.length").toInt() && !evaluate("entries.length").toInt());
    evaluate("clearSearch()");
    evaluate("select(0,0)");
    evaluate("select(1,Qt.ControlModifier)");
    CHECK(evaluate("selected.length").toInt() == 2);
    evaluate("select(0,Qt.ShiftModifier)");
    CHECK(evaluate("selected.length").toInt() == 2);
    h.open("Été ici/images");
    CHECK(ready() && path() == dir.filePath("Été ici/images"));
    CHECK(evaluate("crumbPath(0)").toString() == home.path());
    CHECK(evaluate("crumbPath(1)").toString() == dir.filePath("Été ici"));
    h.open("..");
    CHECK(ready() && path() == dir.filePath("Été ici"));
    h.move(-1);
    CHECK(ready() && h.forward());
    h.open("absent");
    CHECK(ready() && !h.property("message").toString().isEmpty() && h.forward());
    h.move(1);
    CHECK(ready() && path() == dir.filePath("Été ici"));
    h.move(-1);
    CHECK(ready());
    h.open("~/Documents");
    CHECK(ready() && !h.forward() && path() == dir.filePath("Documents"));

    view.reset();
    const auto workspace = QFileInfo(QString::fromUtf8(argv[1])).dir().filePath("HakoWorkspace.qml");
    QQmlComponent tabs(&engine, QUrl::fromLocalFile(workspace));
    CHECK(tabs.isReady());
    view.reset(tabs.create());
    CHECK(view);
    auto settled = [&] {
        QElapsedTimer clock;
        clock.start();
        while (evaluate("pane.page.browser.busy").toBool() && clock.elapsed() < 5000)
            app.processEvents();
        return !evaluate("pane.page.browser.busy").toBool();
    };
    CHECK(settled() && evaluate("pane.page.browser.path").toString() == home.path());
    evaluate("pane.add('~/Documents')");
    CHECK(settled() && evaluate("pane.count").toInt() == 2);
    evaluate("toggleSplit()");
    evaluate("active = 1");
    CHECK(settled() && evaluate("pane.page.browser.path").toString() == path());
    evaluate("pane.page.browser.open('..')");
    CHECK(settled() && evaluate("pane.page.browser.back").toBool());
    evaluate("active = 0");
    CHECK(!evaluate("pane.page.browser.back").toBool());
    CHECK(evaluate("pane.page.browser.path").toString() == path());
    evaluate("pane.closeTab()");
    CHECK(evaluate("pane.count").toInt() == 1 && evaluate("pane.page.browser.path").toString() == home.path());
    evaluate("toggleSplit()");
    CHECK(!evaluate("split").toBool());
    view.reset();
    QString failure;
    QObject::connect(&h, &Hako::failed, [&](QString reason) { failure = reason; });
    const auto docs = path();
    auto act = [&](QString action, QStringList targets = {}, QString name = {}) {
        failure.clear();
        h.act(action, targets, name);
        bool done = ready();
        // Copier, déplacer, corbeille : file de transferts en arrière-plan.
        QElapsedTimer waited; waited.start();
        while (!Transfers::shared()->idle() && waited.elapsed() < 10000) app.processEvents(QEventLoop::AllEvents, 50);
        done = done && Transfers::shared()->idle() && ready();
        if (!done || !failure.isEmpty()) qInfo() << action << failure << done;
        return done && failure.isEmpty();
    };
    CHECK(!act("mkdir", {}, "../ailleurs"));
    CHECK(act("mkdir", {}, "Source"));
    CHECK(act("mkdir", {}, "Destination"));
    const auto src = docs + "/Source";
    const auto dst = docs + "/Destination";
    CHECK(!act("rename", {src}, "Destination") && QDir(src).exists());
    QFile file(src + "/Été ici.txt");
    CHECK(file.open(QIODevice::NewOnly | QIODevice::WriteOnly));
    CHECK(file.write("hako") == 4);
    file.close();
    auto *favorites = qobject_cast<HakoFavorites *>(h.favorites());
    CHECK(favorites && favorites->toggle(src));
    HakoFavorites stored;
    CHECK(stored.paths() == QStringList{src});
    CHECK(!favorites->toggle(file.fileName()));
    CHECK(favorites->toggle(src) && stored.paths().isEmpty());
    CHECK(act("dropCopy", {src}, dst));
    CHECK(!act("dropCopy", {src}, dst));
    CHECK(!act("dropCopy", {src}, src));
    CHECK(QFile::exists(dst + "/Source/Été ici.txt"));
    h.open(dst);
    CHECK(ready() && act("mkdir", {}, "Essai"));
    CHECK(act("dropMove", {dst + "/Source"}, dst + "/Essai"));
    CHECK(!QDir(dst + "/Source").exists() && QFile::exists(dst + "/Essai/Source/Été ici.txt"));
    h.open(src);
    CHECK(ready());
    auto inspect = [&](bool preview) {
        QEventLoop loop;
        QVariantMap result;
        QObject::connect(&h, &Hako::inspected, &loop, [&](QVariantMap info) {
            result = info; loop.quit();
        });
        QTimer::singleShot(5000, &loop, &QEventLoop::quit);
        h.inspect(file.fileName(), preview);
        loop.exec();
        return result;
    };
    const auto properties = inspect(false);
    CHECK(properties["path"] == file.fileName() && properties["mime"] == "text/plain");
    CHECK(!properties["type"].toString().isEmpty() && properties["you"] == "Lecture et modification");
    CHECK(properties["size"].toString().startsWith("4") && !properties["modified"].toString().isEmpty());
    CHECK(!properties.contains("text") && !properties["owner"].toString().isEmpty() && properties["mine"].toBool());
    CHECK(inspect(true)["text"] == "hako");
    CHECK(file.open(QIODevice::WriteOnly | QIODevice::Append));
    CHECK(file.write(QByteArray(70000, 'a')) == 70000);
    file.close();
    const auto excerpt = inspect(true);
    CHECK(excerpt["truncated"].toBool() && excerpt["text"].toString().size() == 65536);
    CHECK(file.resize(4));
    h.open(docs);
    CHECK(ready());
    Receiver receiver;
    QDesktopServices::setUrlHandler("file", &receiver, "capture");
    h.activate(file.fileName());
    QDesktopServices::unsetUrlHandler("file");
    CHECK(receiver.received.toLocalFile() == file.fileName());
    CHECK(act("copy", {src}));
    h.open(src);
    CHECK(ready() && !act("paste") && !QDir(src + "/Source").exists());
    h.open(dst);
    CHECK(ready() && act("paste"));
    CHECK(!act("paste"));
    QFile copy(dst + "/Source/Été ici.txt");
    CHECK(copy.open(QIODevice::ReadOnly) && copy.readAll() == "hako");
    copy.close();
    CHECK(act("rename", {dst + "/Source"}, "Archives"));
    Hako other;
    other.open(dst);
    QElapsedTimer deadline;
    deadline.start();
    while (other.property("busy").toBool() && deadline.elapsed() < 5000) app.processEvents();
    CHECK(other.property("path").toString() == dst);
    other.act("cut", {dst + "/Archives"}, {});
    h.open(docs);
    CHECK(ready() && act("paste"));
    CHECK(!QDir(dst + "/Archives").exists() && QDir(docs + "/Archives").exists());
    CHECK(act("trash", {docs + "/Archives", dst}));
    CHECK(!QDir(docs + "/Archives").exists() && !QDir(dst).exists());
    QFile trashed(mounts.filePath("data/Trash/files/Archives/Été ici.txt"));
    CHECK(trashed.open(QIODevice::ReadOnly) && trashed.readAll() == "hako");
    trashed.close();

    // Corbeille : nom et emplacement d'origine, restauration, suppression définitive, vidage.
    {
        auto trashDo = [&](QString action, QStringList targets = {}) {
            failure.clear();
            h.trashAction(action, targets);
            return ready() && failure.isEmpty();
        };
        auto names = [&] {
            QStringList out;
            for (const auto &item : h.property("items").toList()) out << item.toMap()["name"].toString();
            return out;
        };
        const QString trash = Hako::trashPath();
        CHECK(trash == mounts.filePath("data/Trash/files"));
        bool listed = false;
        for (const auto &item : h.property("places").toList()) listed = listed || item.toMap()["target"] == trash;
        CHECK(listed);
        h.open(trash);
        CHECK(ready() && h.inTrash() && names().contains("Archives"));
        QString origin;
        for (const auto &item : h.property("items").toList())
            if (item.toMap()["name"] == "Archives") origin = item.toMap()["origin"].toString();
        CHECK(origin == docs);
        // Rien n'entre dans la corbeille sans .trashinfo, rien ne s'y crée.
        h.act("mkdir", {}, "Interdit");
        CHECK(ready() && !QDir(trash + "/Interdit").exists());
        CHECK(trashDo("restore", {trash + "/Archives"}));
        CHECK(QFile::exists(docs + "/Archives/Été ici.txt") && !QFile::exists(trash + "/../info/Archives.trashinfo"));
        // Même nom revenu entre-temps : « (restauré) », sans écraser.
        h.open(docs);
        CHECK(ready() && act("trash", {docs + "/Archives"}));
        CHECK(act("mkdir", {}, "Archives"));
        h.open(trash);
        CHECK(ready() && trashDo("restore", {trash + "/Archives"}));
        CHECK(QDir(docs + "/Archives").isEmpty() && QFile::exists(docs + "/Archives (restauré)/Été ici.txt"));
        // Suppression définitive puis vidage.
        h.open(docs);
        CHECK(ready() && act("trash", {docs + "/Archives", docs + "/Archives (restauré)"}));
        h.open(trash);
        CHECK(ready() && names().size() == 2 + (names().contains(QFileInfo(dst).fileName()) ? 1 : 0));
        CHECK(trashDo("erase", {trash + "/Archives"}));
        CHECK(!QFileInfo::exists(trash + "/Archives") && !QFile::exists(trash + "/../info/Archives.trashinfo"));
        CHECK(trashDo("empty"));
        // Maj+Suppr hors corbeille : supprimé sans passer par elle ; un lien part sans sa cible ;
        // « delete » refusé dans la corbeille, « erase » refusé ailleurs.
        h.open(docs);
        CHECK(ready() && act("mkdir", {}, "Définitif"));
        QFile inner(docs + "/Définitif/a.txt");
        CHECK(inner.open(QIODevice::WriteOnly) && inner.write("x") == 1);
        inner.close();
        CHECK(QFile::link(docs + "/Définitif", docs + "/lien"));
        h.refresh();
        CHECK(ready() && trashDo("erase", {docs + "/lien"}) && QFileInfo(docs + "/lien").isSymLink());
        CHECK(trashDo("delete", {docs + "/lien"}));
        CHECK(!QFileInfo(docs + "/lien").isSymLink() && QFile::exists(docs + "/Définitif/a.txt"));
        CHECK(trashDo("delete", {docs + "/Définitif"}) && !QFileInfo::exists(docs + "/Définitif"));
        CHECK(QDir(trash).isEmpty());
        h.open(trash);
        CHECK(ready());
        qInfo("corbeille vérifiée");
        CHECK(QDir(trash).isEmpty() && QDir(trash + "/../info").isEmpty() && h.property("items").toList().isEmpty());
    }

    // Fichiers cachés : masqués par défaut, affichés sur demande (réglage gardé), estompés.
    {
        QFile dot(home.path() + "/.essai-cache");
        CHECK(dot.open(QIODevice::WriteOnly));
        dot.close();
        h.open(h.home());
        auto hasDot = [&] {
            for (const auto &item : h.property("items").toList())
                if (item.toMap()["name"] == ".essai-cache") return item.toMap()["hidden"].toBool();
            return false;
        };
        CHECK(ready() && !h.showHidden() && !hasDot());
        h.setShowHidden(true);
        CHECK(ready() && h.showHidden() && HakoPreferences::showHidden() && hasDot());
        h.setShowHidden(false);
        CHECK(ready() && !hasDot());
        CHECK(dot.remove());
    }
    CHECK(file.exists());

    // Transferts : progression, annulation sans reste, déplacement entre deux volumes, refus d'écraser.
    {
        QTemporaryDir area;
        CHECK(area.isValid());
        QDir t(area.path());
        CHECK(t.mkpath("src/Photos/2025") && t.mkpath("dst"));
        for (int i = 0; i < 6; ++i) {
            QFile f(t.filePath(QString("src/Photos/2025/img%1.jpg").arg(i)));
            CHECK(f.open(QIODevice::WriteOnly) && f.write(QByteArray(3 << 20, char('a' + i))) == (3 << 20));
        }
        CHECK(QFile::link("2025/img0.jpg", t.filePath("src/Photos/lien.jpg")));
        QList<qint64> seen;
        int phases = 0;
        Transfers::Progress p;
        p.report = [&](qint64 done, qint64 total, int phase) { if (phase == 1) seen << done; phases |= 1 << phase; CHECK_VOID(total == -1 || total == (18 << 20)); };
        auto r = Transfers::perform("copy", {t.filePath("src/Photos")}, t.filePath("dst"), p);
        CHECK(r.error.isEmpty() && !r.cancelled && phases == 7 && !seen.isEmpty() && seen.last() == (18 << 20));
        QFile copied(t.filePath("dst/Photos/2025/img5.jpg"));
        CHECK(copied.open(QIODevice::ReadOnly) && copied.readAll() == QByteArray(3 << 20, 'f'));
        CHECK(QFileInfo(t.filePath("dst/Photos/lien.jpg")).isSymLink());
        CHECK(QDir(t.filePath("dst")).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot) == QStringList{"Photos"});
        // Même nom : refus, rien de touché.
        r = Transfers::perform("copy", {t.filePath("src/Photos")}, t.filePath("dst"), {});
        CHECK(r.error.startsWith("Ce nom existe déjà"));
        // Annulation au milieu : aucun fichier, pas même caché.
        std::atomic_bool stop{false};
        Transfers::Progress c;
        c.cancel = &stop;
        c.report = [&](qint64 done, qint64, int phase) { if (phase == 1 && done >= (6 << 20)) stop = true; };
        CHECK(t.mkpath("dst2"));
        r = Transfers::perform("copy", {t.filePath("src/Photos")}, t.filePath("dst2"), c);
        CHECK(r.cancelled && r.error.isEmpty());
        CHECK(QDir(t.filePath("dst2")).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
        // Dossier dans lui-même.
        r = Transfers::perform("copy", {t.filePath("src/Photos")}, t.filePath("src/Photos/2025"), {});
        CHECK(!r.error.isEmpty());
        // Déplacement entre deux volumes (/dev/shm est un autre système de fichiers) : copie puis
        // suppression de l'original.
        struct stat a, b;
        if (stat("/dev/shm", &a) == 0 && stat(QFile::encodeName(area.path()).constData(), &b) == 0 && a.st_dev != b.st_dev) {
            QTemporaryDir other("/dev/shm/hako-test-XXXXXX");
            CHECK(other.isValid());
            r = Transfers::perform("move", {t.filePath("src/Photos")}, other.path(), {});
            CHECK(r.error.isEmpty() && !QFileInfo::exists(t.filePath("src/Photos"))
                  && QFileInfo(other.filePath("Photos/2025/img3.jpg")).size() == (3 << 20));
            qInfo("SORA_TRANSFERS_MOVE_OK");
        }
        // File d'attente : deux opérations, la seconde attend ; annulation d'une opération en attente.
        Transfers *q = Transfers::shared();
        CHECK(t.mkpath("q1") && t.mkpath("q2"));
        QStringList finished;
        auto conn = QObject::connect(q, &Transfers::finished, [&](int, QString kind, QStringList, QString error) { finished << kind + ":" + error; });
        const int first = q->start("copy", {t.filePath("dst/Photos")}, t.filePath("q1"));
        const int second = q->start("copy", {t.filePath("dst/Photos")}, t.filePath("q2"));
        CHECK(first != second && q->jobs().size() == 2 && q->jobs()[1].toMap()["waiting"].toBool());
        CHECK(q->jobs()[1].toMap()["detail"] == "En attente");
        q->cancel(second);
        QElapsedTimer w; w.start();
        while (!q->idle() && w.elapsed() < 10000) app.processEvents(QEventLoop::AllEvents, 50);
        QObject::disconnect(conn);
        CHECK(q->idle() && finished == QStringList({"copy:", "copy:"}));
        CHECK(QFileInfo(t.filePath("q1/Photos/2025/img1.jpg")).size() == (3 << 20) && !QFileInfo::exists(t.filePath("q2/Photos")));
        qInfo("SORA_TRANSFERS_OK");
    }

    // AppImage : faux AppImage (exécutable ELF marqué AI\x02 + SquashFS), deux versions.
    QTemporaryDir fixture;
    CHECK(fixture.isValid());
    QDir tree(fixture.filePath("tree"));
    CHECK(tree.mkpath("."));
    QFile entry(tree.filePath("essai.desktop"));
    CHECK(entry.open(QIODevice::WriteOnly) && entry.write(
        "[Desktop Entry]\nType=Application\nName=Essai\nExec=essai %U\nIcon=essai\nTryExec=essai\n"
        "Actions=x;\n\n[Desktop Action x]\nName=X\nExec=essai --x\n") > 0);
    entry.close();
    QFile svg(tree.filePath("essai.svg"));
    CHECK(svg.open(QIODevice::WriteOnly) && svg.write(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\"><rect width=\"8\" height=\"8\"/></svg>") > 0);
    svg.close();
    CHECK(QFile::link("essai.svg", tree.filePath(".DirIcon")));
    CHECK(QProcess::execute("mksquashfs", {tree.path(), fixture.filePath("p.sqfs"), "-noappend", "-quiet"}) == 0);
    QFile elf("/usr/bin/true"), payload(fixture.filePath("p.sqfs"));
    CHECK(elf.open(QIODevice::ReadOnly) && payload.open(QIODevice::ReadOnly));
    QByteArray image = elf.readAll();
    image.replace(8, 3, QByteArray("AI\x02", 3));
    image += payload.readAll();
    const QString downloads = home.filePath("Téléchargements");
    CHECK(QDir().mkpath(downloads));
    for (const auto *version : {"Essai-1.AppImage", "Essai-2.AppImage"}) {
        QFile out(downloads + "/" + version);
        CHECK(out.open(QIODevice::WriteOnly) && out.write(image) == image.size());
    }
    CHECK(AppImage::detect(downloads + "/Essai-1.AppImage") && !AppImage::detect("/usr/bin/true"));
    CHECK(!AppImage::run(downloads + "/Essai-1.AppImage", false).isEmpty());  // non autorisé
    QString appName;
    CHECK(AppImage::integrate(downloads + "/Essai-1.AppImage", &appName).isEmpty() && appName == "Essai");
    const QString apps = home.filePath("Applications");
    const QString desk = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/applications/essai.desktop";
    QFile written(desk);
    CHECK(written.open(QIODevice::ReadOnly));
    const QString text = QString::fromUtf8(written.readAll());
    written.close();
    CHECK(text.contains("Exec=\"" + apps + "/Essai-1.AppImage\" %U") && text.contains("Name=Essai"));
    CHECK(text.contains("/icons/sora-appimages/essai.svg") && !text.contains("TryExec") && !text.contains("Desktop Action"));
    CHECK(QFileInfo(apps + "/Essai-1.AppImage").isExecutable());
    // Nouvelle version : remplace l'ancienne, sans doublon.
    CHECK(AppImage::integrate(downloads + "/Essai-2.AppImage", &appName).isEmpty());
    CHECK(!QFile::exists(apps + "/Essai-1.AppImage") && QFile::exists(apps + "/Essai-2.AppImage"));
    CHECK(QDir(apps).entryList(QDir::Files).size() == 1);
    CHECK(QFile::exists(downloads + "/Essai-1.AppImage"));  // l'original n'est pas touché
    // Lancement autorisé : rend exécutable puis démarre (le programme est /usr/bin/true).
    CHECK(AppImage::run(downloads + "/Essai-1.AppImage", true).isEmpty());
    CHECK(QFileInfo(downloads + "/Essai-1.AppImage").isExecutable());
    qInfo("SORA_APPIMAGE_OK");

    // Envoyer avec Hashi : menu de service publié par Hashi, commande factice qui note ses arguments.
    CHECK(SendTo::split(R"("/usr/bin/hashi" envoyer ab12 %F)") == QStringList({"/usr/bin/hashi", "envoyer", "ab12", "%F"}));
    CHECK(SendTo::split(R"("/a b/c\"d" x)") == QStringList({"/a b/c\"d", "x"}));
    CHECK(SendTo::entries().isEmpty());
    const QString log = fixture.filePath("envoi.txt"), fake = fixture.filePath("faux hashi");
    QFile script(fake);
    CHECK(script.open(QIODevice::WriteOnly) && script.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$0.txt\"\n") > 0);
    script.close();
    CHECK(script.setPermissions(script.permissions() | QFileDevice::ExeOwner));
    const QString menus = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/kio/servicemenus";
    CHECK(QDir().mkpath(menus));
    QFile service(menus + "/hashi-envoyer.desktop");
    CHECK(service.open(QIODevice::WriteOnly) && service.write(
        "[Desktop Entry]\nType=Service\nX-KDE-Submenu=Envoyer à\nActions=hashi_a;hashi_b\n\n"
        "[Desktop Action hashi_a]\nName=Aurelia\nIcon=computer\nExec=\"" + fake.toUtf8() + "\" envoyer ab12 %F\n\n"
        "[Desktop Action hashi_b]\nName=Portable\nIcon=computer\nExec=\"/usr/bin/hashi\" envoyer cd34 %F\n") > 0);
    service.close();
    const auto targets = SendTo::entries();
    CHECK(targets.size() == 2 && targets[0].toMap()["label"] == "Aurelia" && targets[1].toMap()["label"] == "Portable");
    Hako sender;
    QStringList sent;
    QObject::connect(&sender, &Hako::failed, [&](QString r) { sent << "ERREUR " + r; });
    sender.send("\"/bin/sh\" -c true", {downloads});  // commande non publiée par Hashi : refusée
    CHECK(sent.size() == 1 && sent[0].startsWith("ERREUR"));
    sender.send(targets[0].toMap()["exec"].toString(), {downloads + "/Essai-1.AppImage", downloads});
    QElapsedTimer wait;
    wait.start();
    // Le fichier apparaît (redirection du shell) avant d'être rempli : attendre ses quatre lignes.
    auto lines = [&] {
        QFile f(fake + ".txt");
        return f.open(QIODevice::ReadOnly) ? f.readAll().count('\n') : 0;
    };
    while (lines() < 4 && wait.elapsed() < 3000) app.processEvents();
    QFile recorded(fake + ".txt");
    CHECK(recorded.open(QIODevice::ReadOnly));
    CHECK(QString::fromUtf8(recorded.readAll()).split('\n', Qt::SkipEmptyParts)
          == QStringList({"envoyer", "ab12", downloads + "/Essai-1.AppImage", downloads}));
    qInfo("SORA_SENDTO_OK");

    // Terminal ici : faux « kotoba » dans le PATH, arguments notés.
    const QString bin = fixture.filePath("bin");
    CHECK(QDir().mkpath(bin));
    QFile term(bin + "/kotoba");
    CHECK(term.open(QIODevice::WriteOnly) && term.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$0.txt\"\n") > 0);
    term.close();
    CHECK(term.setPermissions(term.permissions() | QFileDevice::ExeOwner));
    qputenv("PATH", (bin + ":" + qEnvironmentVariable("PATH")).toUtf8());
    CHECK(sender.terminalAvailable());
    sender.openTerminal(downloads);
    wait.restart();
    while (!QFile::exists(bin + "/kotoba.txt") && wait.elapsed() < 3000) app.processEvents();
    QFile termArgs(bin + "/kotoba.txt");
    CHECK(termArgs.open(QIODevice::ReadOnly));
    CHECK(QString::fromUtf8(termArgs.readAll()).split('\n', Qt::SkipEmptyParts) == QStringList({"--working-directory", downloads}));
    qInfo("SORA_TERMINAL_HERE_OK");
}

#include "hako-test.moc"
