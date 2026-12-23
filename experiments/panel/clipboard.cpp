#include "clipboard.h"
#include "qwayland-wlr-data-control-unstable-v1.h"
#include <QDir>
#include <QFile>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QtConcurrent>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>
#include <csignal>
#include <fcntl.h>
#include <map>
#include <poll.h>
#include <unistd.h>

namespace {
constexpr int keepUnpinned = 50;
const QStringList textTypes = {"text/plain;charset=utf-8", "text/plain", "UTF8_STRING", "STRING", "TEXT"};

wl_display *display() {
    auto *app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    return app ? app->display() : nullptr;
}
wl_seat *seat() {
    auto *app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    return app ? app->seat() : nullptr;
}
// Lit un descripteur jusqu'à la fin, 3 s d'inactivité au plus ; vide si trop gros.
QByteArray drain(int fd, qsizetype cap) {
    QByteArray out;
    char buffer[65536];
    for (;;) {
        pollfd p{fd, POLLIN, 0};
        if (poll(&p, 1, 3000) <= 0) { out.clear(); break; }
        const auto n = ::read(fd, buffer, sizeof buffer);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        out.append(buffer, n);
        if (out.size() > cap) { out.clear(); break; }
    }
    ::close(fd);
    return out;
}
}

class DataControlManager : public QWaylandClientExtensionTemplate<DataControlManager>,
                           public QtWayland::zwlr_data_control_manager_v1 {
public:
    DataControlManager() : QWaylandClientExtensionTemplate<DataControlManager>(2) {}
    void start() { initialize(); }
    ~DataControlManager() override { if (isInitialized()) destroy(); }
};

class DataControlOffer : public QtWayland::zwlr_data_control_offer_v1 {
public:
    explicit DataControlOffer(::zwlr_data_control_offer_v1 *id) : zwlr_data_control_offer_v1(id) {}
    ~DataControlOffer() override { destroy(); }
    QStringList types;
protected:
    void zwlr_data_control_offer_v1_offer(const QString &mime) override { types << mime; }
};

class DataControlDevice : public QObject, public QtWayland::zwlr_data_control_device_v1 {
    Q_OBJECT
public:
    explicit DataControlDevice(::zwlr_data_control_device_v1 *id) : zwlr_data_control_device_v1(id) {}
    ~DataControlDevice() override { destroy(); }
    std::unique_ptr<DataControlOffer> selection;
signals:
    void changed();
protected:
    // Les types d'une offre arrivent juste après data_offer, avant l'évènement selection.
    void zwlr_data_control_device_v1_data_offer(::zwlr_data_control_offer_v1 *id) override {
        fresh[id] = std::make_unique<DataControlOffer>(id);
    }
    void zwlr_data_control_device_v1_selection(::zwlr_data_control_offer_v1 *id) override {
        selection.reset();
        if (auto it = fresh.find(id); it != fresh.end()) {
            selection = std::move(it->second);
            fresh.erase(it);
        }
        emit changed();
    }
    void zwlr_data_control_device_v1_primary_selection(::zwlr_data_control_offer_v1 *id) override { fresh.erase(id); }
private:
    std::map<::zwlr_data_control_offer_v1 *, std::unique_ptr<DataControlOffer>> fresh;
};

class DataControlSource : public QObject, public QtWayland::zwlr_data_control_source_v1 {
    Q_OBJECT
public:
    DataControlSource(::zwlr_data_control_source_v1 *id, QMap<QString, QByteArray> content)
        : zwlr_data_control_source_v1(id), data(std::move(content)) {
        for (auto it = data.cbegin(); it != data.cend(); ++it) offer(it.key());
    }
    ~DataControlSource() override { destroy(); }
signals:
    void cancelled();
protected:
    // Écriture hors du fil principal : le lecteur peut être le shell lui-même.
    void zwlr_data_control_source_v1_send(const QString &mime, int32_t fd) override {
        const QByteArray bytes = data.value(mime);
        (void)QtConcurrent::run([fd, bytes] {
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
            qsizetype done = 0;
            while (done < bytes.size()) {
                const auto n = ::write(fd, bytes.constData() + done, bytes.size() - done);
                if (n < 0 && errno == EINTR) continue;
                if (n <= 0) break;
                done += n;
            }
            ::close(fd);
        });
    }
    void zwlr_data_control_source_v1_cancelled() override { emit cancelled(); }
private:
    QMap<QString, QByteArray> data;
};

class ClipThumbs : public QQuickImageProvider {
public:
    explicit ClipThumbs(const Clipboard *c) : QQuickImageProvider(Image), clip(c) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &) override {
        QMutexLocker lock(&clip->thumbLock);
        const QImage image = clip->thumbs.value(id.section('?', 0, 0).toInt());
        if (size) *size = image.size();
        return image;
    }
private:
    const Clipboard *clip;
};

static QString pinsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/sora/presse-papiers.json";
}

Clipboard::Clipboard() {
    // Un lecteur qui ferme son tube avant la fin ne doit pas arrêter le shell.
    std::signal(SIGPIPE, SIG_IGN);
    loadPins();
    restoreDelay.setSingleShot(true);
    restoreDelay.setInterval(120);
    connect(&restoreDelay, &QTimer::timeout, this, &Clipboard::restoreSelection);
    if (!display() || !seat()) return;
    manager = std::make_unique<DataControlManager>();
    connect(manager.get(), &QWaylandClientExtension::activeChanged, this, [this] {
        if (manager->isActive() && !device) {
            device = std::make_unique<DataControlDevice>(manager->get_data_device(seat()));
            connect(device.get(), &DataControlDevice::changed, this, &Clipboard::selectionChanged);
        } else if (!manager->isActive()) {
            ++selectionRevision;
            retainedId = 0;
            restoreDelay.stop();
            device.reset();
        }
        emit availableChanged();
    });
    manager->start();
}
Clipboard::~Clipboard() {
    source.reset();
    device.reset();
}
bool Clipboard::isAvailable() const { return device != nullptr; }
QQuickImageProvider *Clipboard::images() { return new ClipThumbs(this); }

void Clipboard::selectionChanged() {
    auto *offer = device->selection.get();
    if (!offer) {
        // Une sélection vide peut précéder immédiatement une nouvelle copie.
        if (!paused && retainedId) restoreDelay.start();
        return;
    }
    restoreDelay.stop();
    retainedId = 0;
    const auto revision = ++selectionRevision;
    if (paused) return;
    const auto &types = offer->types;
    if (types.contains("x-kde-passwordManagerHint")) return;  // mot de passe : jamais retenu
    QString mime, kind;
    qsizetype cap = 1 << 20;
    if (types.contains("text/uri-list")) { mime = "text/uri-list"; kind = "files"; }
    else if (types.contains("image/png")) { mime = "image/png"; kind = "image"; cap = 16 << 20; }
    else for (const auto &t : textTypes) if (types.contains(t)) { mime = t; kind = "text"; break; }
    if (mime.isEmpty()) return;
    int fds[2];
    if (pipe2(fds, O_CLOEXEC) != 0) return;
    offer->receive(mime, fds[1]);
    ::close(fds[1]);
    wl_display_flush(display());
    auto *watcher = new QFutureWatcher<QByteArray>(this);
    connect(watcher, &QFutureWatcher<QByteArray>::finished, this, [this, watcher, kind, revision] {
        const QByteArray bytes = watcher->result();
        watcher->deleteLater();
        if (paused || revision != selectionRevision || bytes.isEmpty()) return;
        Entry e;
        e.kind = kind;
        e.time = QDateTime::currentDateTime();
        if (kind == "text") {
            e.text = QString::fromUtf8(bytes);
            if (e.text.trimmed().isEmpty()) return;
            for (const auto &t : textTypes) e.payload[t] = bytes;
        } else if (kind == "image") {
            if (QImage::fromData(bytes, "PNG").isNull()) return;
            e.payload["image/png"] = bytes;
        } else {
            QStringList paths, uris;
            for (const auto &line : QString::fromUtf8(bytes).split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts)) {
                if (line.startsWith('#')) continue;
                const QUrl url(line.trimmed());
                uris << url.toString(QUrl::FullyEncoded);
                paths << (url.isLocalFile() ? url.toLocalFile() : url.toString());
            }
            if (uris.isEmpty()) return;
            e.text = paths.join('\n');
            e.payload["text/uri-list"] = (uris.join("\r\n") + "\r\n").toUtf8();
            e.payload["x-special/gnome-copied-files"] = ("copy\n" + uris.join('\n')).toUtf8();
            for (const auto &t : textTypes) e.payload[t] = e.text.toUtf8();
        }
        add(std::move(e));
        retainedId = items.first().id;
        if (device && !device->selection) restoreDelay.start();
    });
    watcher->setFuture(QtConcurrent::run(drain, fds[0], cap));
}

void Clipboard::restoreSelection() {
    if (paused || source || !device || device->selection) return;
    // Rétablir uniquement cette sélection, jamais l'entrée précédente de l'historique.
    if (const auto *entry = find(retainedId)) offer(*entry);
}

void Clipboard::add(Entry entry) {
    const auto key = entry.kind == "image" ? entry.payload.value("image/png") : entry.text.toUtf8();
    for (int i = 0; i < items.size(); ++i) {
        const auto &old = items[i];
        if (old.kind == entry.kind && (old.kind == "image" ? old.payload.value("image/png") : old.text.toUtf8()) == key) {
            entry.pinned = old.pinned;
            entry.id = old.id;
            items.removeAt(i);
            break;
        }
    }
    if (!entry.id) entry.id = nextId++;
    if (entry.kind == "image") {
        QMutexLocker lock(&thumbLock);
        if (!thumbs.contains(entry.id))
            thumbs[entry.id] = QImage::fromData(entry.payload.value("image/png"), "PNG")
                                   .scaled(400, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    items.prepend(std::move(entry));
    int unpinned = 0;
    for (int i = 0; i < items.size(); ++i) {
        if (items[i].pinned || ++unpinned <= keepUnpinned) continue;
        QMutexLocker lock(&thumbLock);
        thumbs.remove(items[i].id);
        items.removeAt(i--);
    }
    if (items.first().pinned) savePins();
    emit entriesChanged();
}

void Clipboard::offer(const Entry &entry) {
    if (!manager || !manager->isActive() || !device) return;
    restoreDelay.stop();
    retainedId = 0;
    ++selectionRevision;
    source = std::make_unique<DataControlSource>(manager->create_data_source(), entry.payload);
    auto *raw = source.get();
    // Un autre programme a pris la sélection : la source disparaît après l'évènement.
    connect(raw, &DataControlSource::cancelled, this, [this, raw] {
        QMetaObject::invokeMethod(this, [this, raw] { if (source.get() == raw) source.reset(); }, Qt::QueuedConnection);
    });
    device->set_selection(raw->object());
}

QVariantList Clipboard::entries() const {
    QVariantList pinned, recent;
    for (const auto &e : items) {
        QVariantMap row{{"id", e.id}, {"kind", e.kind}, {"pinned", e.pinned},
                        {"text", e.text.left(600)}, {"time", e.time.toString("HH:mm")}};
        if (e.kind == "image") {
            const QImage image = QImage::fromData(e.payload.value("image/png"), "PNG");
            row["image"] = QStringLiteral("image://clip/%1").arg(e.id);
            row["text"] = QStringLiteral("Image %1 × %2").arg(image.width()).arg(image.height());
        }
        (e.pinned ? pinned : recent) << row;
    }
    return pinned + recent;
}

Clipboard::Entry *Clipboard::find(int id) {
    for (auto &e : items) if (e.id == id) return &e;
    return nullptr;
}
void Clipboard::toggle() {
    shown = !shown;
    emit openChanged();
}
void Clipboard::close() {
    if (!shown) return;
    shown = false;
    emit openChanged();
}
void Clipboard::copy(int id) {
    if (auto *e = find(id)) {
        offer(*e);
        close();
        emit copied();
    }
}
void Clipboard::copyText(const QString &text) {
    if (text.isEmpty()) return;
    Entry e;
    e.kind = "text";
    e.text = text;
    e.time = QDateTime::currentDateTime();
    for (const auto &t : textTypes) e.payload[t] = text.toUtf8();
    offer(e);
    if (!paused) add(e);
    emit copied();
}
void Clipboard::remove(int id) {
    for (int i = 0; i < items.size(); ++i) {
        if (items[i].id != id) continue;
        const bool pinned = items[i].pinned;
        items.removeAt(i);
        {
            QMutexLocker lock(&thumbLock);
            thumbs.remove(id);
        }
        if (pinned) savePins();
        emit entriesChanged();
        return;
    }
}
void Clipboard::pin(int id) {
    if (auto *e = find(id)) {
        e->pinned = !e->pinned;
        savePins();
        emit entriesChanged();
    }
}
void Clipboard::clear() {
    for (int i = 0; i < items.size(); ++i) {
        if (items[i].pinned) continue;
        QMutexLocker lock(&thumbLock);
        thumbs.remove(items[i].id);
        items.removeAt(i--);
    }
    emit entriesChanged();
}
void Clipboard::setPaused(bool value) {
    if (paused == value) return;
    paused = value;
    if (paused) {
        ++selectionRevision;
        retainedId = 0;
        restoreDelay.stop();
    }
    emit pausedChanged();
}

void Clipboard::savePins() const {
    QJsonArray rows;
    for (const auto &e : items) {
        if (!e.pinned) continue;
        QJsonObject payload;
        for (auto it = e.payload.cbegin(); it != e.payload.cend(); ++it)
            payload[it.key()] = QString::fromLatin1(it.value().toBase64());
        rows.append(QJsonObject{{"kind", e.kind}, {"text", e.text}, {"time", e.time.toString(Qt::ISODate)}, {"payload", payload}});
    }
    const auto path = pinsPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return;
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(rows).toJson(QJsonDocument::Compact));
    file.commit();
}
void Clipboard::loadPins() {
    QFile file(pinsPath());
    if (!file.open(QIODevice::ReadOnly)) return;
    for (const auto &value : QJsonDocument::fromJson(file.readAll()).array()) {
        const auto o = value.toObject();
        Entry e;
        e.id = nextId++;
        e.kind = o["kind"].toString();
        e.text = o["text"].toString();
        e.time = QDateTime::fromString(o["time"].toString(), Qt::ISODate);
        e.pinned = true;
        const auto payload = o["payload"].toObject();
        for (auto it = payload.begin(); it != payload.end(); ++it)
            e.payload[it.key()] = QByteArray::fromBase64(it.value().toString().toLatin1());
        if (e.kind == "image")
            thumbs[e.id] = QImage::fromData(e.payload.value("image/png"), "PNG").scaled(400, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (!e.payload.isEmpty()) items.append(std::move(e));
    }
}

QString Clipboard::describe() const {
    QJsonArray rows;
    for (const auto &row : entries()) {
        auto map = row.toMap();
        map.remove("image");
        rows.append(QJsonObject::fromVariantMap(map));
    }
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"open", shown}, {"paused", paused}, {"available", isAvailable()},
                                                       {"entries", rows}}).toJson(QJsonDocument::Compact));
}

#include "clipboard.moc"
