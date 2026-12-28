// sora-capture : capture d'écran et enregistrement vidéo de Sora.
//
// Un calque sur chaque écran (image figée de l'écran) : sélection, écran entier ou fenêtre,
// photo ou vidéo. Photo : KWin ScreenShot2 (D-Bus) ; vidéo : protocole zkde_screencast
// (flux PipeWire) encodé par KPipeWire. KWin n'accorde les deux qu'aux programmes dont la
// fiche .desktop les déclare (org.sora.Capture.desktop, chemin exact du programme).
//
// Une seule instance : org.sora.Capture sur le bus de session, activable par D-Bus ; la
// touche Impr. écran appelle Activate. Pendant un enregistrement, Activate l'arrête.
// Essais : SORA_CAPTURE_TEST=<mode>-<photo|video> (area, screen, window) déclenche la
// capture sans interaction ; une vidéo d'essai s'arrête au bout de 2 s.
#include "qwayland-zkde-screencast-unstable-v1.h"
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <LayerShellQt/window.h>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPointer>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickView>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QtDBus>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>
#include <fcntl.h>
#include <memory>
#include <pipewirerecord.h>
#include <thread>
#include <unistd.h>

using W = LayerShellQt::Window;

class Screencasting : public QWaylandClientExtensionTemplate<Screencasting>,
                      public QtWayland::zkde_screencast_unstable_v1 {
public:
    Screencasting() : QWaylandClientExtensionTemplate<Screencasting>(4) { initialize(); }
};

class Stream : public QObject, public QtWayland::zkde_screencast_stream_unstable_v1 {
    Q_OBJECT
public:
    explicit Stream(::zkde_screencast_stream_unstable_v1 *s) : zkde_screencast_stream_unstable_v1(s) {}
    ~Stream() override { if (object()) close(); }
signals:
    void created(quint32 node);
    void failed(const QString &error);
    void closed();
protected:
    void zkde_screencast_stream_unstable_v1_created(uint32_t node) override { emit created(node); }
    void zkde_screencast_stream_unstable_v1_failed(const QString &error) override { emit failed(error); }
    void zkde_screencast_stream_unstable_v1_closed() override { emit closed(); }
};

// Images figées des écrans (image://frozen/<écran>/<génération>).
class Frozen : public QQuickImageProvider {
public:
    explicit Frozen(const QList<QImage> *images) : QQuickImageProvider(QQuickImageProvider::Image), images(images) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &) override {
        const int i = id.section('/', 0, 0).toInt();
        const QImage image = i >= 0 && i < images->size() ? images->at(i) : QImage();
        if (size) *size = image.size();
        return image;
    }
private:
    const QList<QImage> *images;
};

// Appel de KWin ScreenShot2 : l'image arrive brute par un tube.
static QImage grab(const QString &method, QVariantList args, const QVariantMap &options, QString *error = nullptr) {
    int fds[2];
    if (pipe2(fds, O_CLOEXEC) != 0) return {};
    QByteArray data;
    std::thread reader([&data, fd = fds[0]] {
        char buffer[1 << 16];
        for (;;) {
            const ssize_t n = read(fd, buffer, sizeof buffer);
            if (n > 0) data.append(buffer, n);
            else if (n == 0 || errno != EINTR) break;
        }
    });
    QDBusMessage reply;
    {
        // Le message garde une copie du descripteur : il doit disparaître avant la fin de la lecture.
        auto message = QDBusMessage::createMethodCall("org.kde.KWin", "/org/kde/KWin/ScreenShot2",
                                                      "org.kde.KWin.ScreenShot2", method);
        args << options << QVariant::fromValue(QDBusUnixFileDescriptor(fds[1]));
        message.setArguments(args);
        args.clear();
        reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 15000);
    }
    ::close(fds[1]);
    reader.join();
    ::close(fds[0]);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        if (error) *error = reply.errorMessage();
        return {};
    }
    const auto results = qdbus_cast<QVariantMap>(reply.arguments().value(0));
    const int width = results.value("width").toInt(), height = results.value("height").toInt();
    const int stride = results.value("stride").toInt();
    const auto format = QImage::Format(results.value("format").toUInt());
    if (results.value("type").toString() != "raw" || width <= 0 || height <= 0 || data.size() < qsizetype(stride) * height) {
        if (error) *error = QStringLiteral("image vide");
        return {};
    }
    return QImage(reinterpret_cast<const uchar *>(data.constData()), width, height, stride, format).copy();
}

static QString freeName(const QString &dir, const QString &base, const QString &extension) {
    QString path = dir + "/" + base + "." + extension;
    for (int n = 2; QFileInfo::exists(path); ++n) path = QStringLiteral("%1/%2 (%3).%4").arg(dir, base).arg(n).arg(extension);
    return path;
}

class Capture : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Capture")
    Q_PROPERTY(QVariantList screens READ screens NOTIFY screensChanged)
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)
    Q_PROPERTY(QString mode MEMBER m_mode NOTIFY settingsChanged)
    Q_PROPERTY(bool video MEMBER m_video NOTIFY settingsChanged)
    Q_PROPERTY(bool pointer MEMBER m_pointer NOTIFY settingsChanged)
    Q_PROPERTY(QVariantMap selection MEMBER m_selection NOTIFY settingsChanged)
    Q_PROPERTY(QString window MEMBER m_window NOTIFY settingsChanged)
    Q_PROPERTY(int active MEMBER m_active NOTIFY activeChanged)
    Q_PROPERTY(int elapsed READ elapsed NOTIFY elapsedChanged)
    Q_PROPERTY(bool rendering READ rendering NOTIFY renderingChanged)
    Q_PROPERTY(QString test READ test CONSTANT)

public:
    Capture() {
        engine.addImportPath(uiPath());
        engine.addImageProvider("frozen", new Frozen(&frozen));
        engine.rootContext()->setContextProperty("capture", this);
        if (auto *theme = engine.singletonInstance<QObject *>("Sora.UI", "Theme")) theme->setProperty("dark", true);
        // Fenêtres ouvertes (géométrie, ordre d'empilement) : org_kde_plasma_window_management.
        if (auto *connection = KWayland::Client::ConnectionThread::fromApplication(this)) {
            QObject::connect(&registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced, this,
                             [this](quint32 name, quint32 version) {
                management = registry.createPlasmaWindowManagement(name, version, this);
                connect(management, &KWayland::Client::PlasmaWindowManagement::stackingOrderUuidsChanged,
                        this, &Capture::windowsChanged);
                connect(management, &KWayland::Client::PlasmaWindowManagement::windowCreated, this,
                        [this](KWayland::Client::PlasmaWindow *w) {
                    connect(w, &KWayland::Client::PlasmaWindow::geometryChanged, this, &Capture::windowsChanged);
                    emit windowsChanged();
                });
            });
            registry.create(connection);
            registry.setup();
            connection->roundtrip();
            connection->roundtrip();
        }
        QDBusInterface desktops("org.kde.KWin", "/VirtualDesktopManager", "org.kde.KWin.VirtualDesktopManager");
        currentDesktop = desktops.property("current").toString();
        QSettings settings("sora", "capture");
        m_mode = settings.value("mode", "area").toString();
        m_video = settings.value("video", false).toBool();
        m_pointer = settings.value("pointer", false).toBool();
        savedSelection = settings.value("selection").toRect();
        savedScreen = settings.value("screen").toString();
        const QString t = test();
        if (!t.isEmpty()) {
            m_mode = t.section('-', 0, 0);
            m_video = t.section('-', 1, 1) == "video";
        }
        elapsedTimer.setInterval(1000);
        connect(&elapsedTimer, &QTimer::timeout, this, [this] { ++m_elapsed; emit elapsedChanged(); });
        // Après une capture : attente d'un clic sur la notification, puis fin.
        idleTimer.setSingleShot(true);
        idleTimer.setInterval(25000);
        connect(&idleTimer, &QTimer::timeout, this, [] { QGuiApplication::quit(); });
        quitTimer.setSingleShot(true);
        connect(&quitTimer, &QTimer::timeout, this, [] { QGuiApplication::quit(); });
        QDBusConnection::sessionBus().connect("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
            "org.freedesktop.Notifications", "ActionInvoked", this, SLOT(notificationAction(uint, QString)));
        QDBusConnection::sessionBus().connect("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
            "org.freedesktop.Notifications", "NotificationClosed", this, SLOT(notificationClosed(uint, uint)));
    }
    ~Capture() override { views.clear(); }

    QVariantList screens() const { return m_screens; }
    int elapsed() const { return m_elapsed; }
    bool rendering() const { return record && record->state() == PipeWireBaseEncodedStream::Rendering; }
    QString test() const { return qEnvironmentVariable("SORA_CAPTURE_TEST"); }

    QVariantList windows() const {
        QVariantList list;
        if (!management) return list;
        const auto all = management->windows();
        const auto order = management->stackingOrderUuids();
        for (auto it = order.crbegin(); it != order.crend(); ++it) {
            for (auto *w : all) {
                if (w->uuid() != *it) continue;
                const QRect g = w->geometry();
                const auto desktops = w->plasmaVirtualDesktops();
                const bool here = w->isOnAllDesktops() || desktops.isEmpty() || desktops.contains(currentDesktop);
                if (w->isMinimized() || !here || g.width() < 8 || g.height() < 8) break;
                list << QVariantMap{{"uuid", QString::fromUtf8(w->uuid())}, {"title", w->title()},
                                    {"x", g.x()}, {"y", g.y()}, {"width", g.width()}, {"height", g.height()}};
                break;
            }
        }
        return list;
    }

    // Image figée de chaque écran, puis un calque par écran.
    bool open() {
        if (!views.empty() || record) return true;
        idleTimer.stop();
        quitTimer.stop();
        frozen.clear();
        pointerFrozen.clear();
        m_screens.clear();
        ++generation;
        const auto all = QGuiApplication::screens();
        for (int i = 0; i < all.size(); ++i) {
            QScreen *s = all[i];
            QString error;
            QImage plain = grab("CaptureScreen", {s->name()}, {{"native-resolution", true}, {"include-cursor", false}}, &error);
            if (plain.isNull()) {
                qWarning("sora-capture : écran %s : %s", qPrintable(s->name()), qPrintable(error));
                notify("Capture impossible", error.contains("authorized") || error.contains("autoris")
                           ? QStringLiteral("KWin refuse l'accès à l'écran.") : error, {});
                return false;
            }
            pointerFrozen << grab("CaptureScreen", {s->name()}, {{"native-resolution", true}, {"include-cursor", true}});
            const QRect g = s->geometry();
            m_screens << QVariantMap{{"name", s->name()}, {"x", g.x()}, {"y", g.y()}, {"width", g.width()},
                                     {"height", g.height()}, {"ratio", double(plain.width()) / g.width()},
                                     {"source", QStringLiteral("image://frozen/%1/%2").arg(i).arg(generation)}};
            frozen << plain;
        }
        // Barre d'outils sur l'écran principal ; elle suit ensuite le pointeur (Capture.qml).
        m_active = 0;
        for (int i = 0; i < all.size(); ++i)
            if (all[i] == QGuiApplication::primaryScreen()) m_active = i;
        // Photo : aucune zone au départ, elle se trace. Vidéo : zone précédente si son écran existe encore.
        m_selection.clear();
        for (int i = 0; m_video && i < all.size(); ++i) {
            if (all[i]->name() == savedScreen && QRect(QPoint(), all[i]->size()).contains(savedSelection) && savedSelection.width() > 8)
                m_selection = QVariantMap{{"screen", i}, {"x", savedSelection.x()}, {"y", savedSelection.y()},
                                          {"width", savedSelection.width()}, {"height", savedSelection.height()}};
        }
        if (m_selection.isEmpty() && !test().isEmpty()) {
            const QSize size = all[m_active]->size();
            m_selection = QVariantMap{{"screen", m_active}, {"x", size.width() / 4}, {"y", size.height() / 4},
                                      {"width", size.width() / 2}, {"height", size.height() / 2}};
        }
        const auto list = windows();
        m_window = list.isEmpty() ? QString() : list.first().toMap().value("uuid").toString();
        emit screensChanged();
        emit windowsChanged();
        emit settingsChanged();
        emit activeChanged();
        if (!qEnvironmentVariableIsEmpty("SORA_CAPTURE_GRABONLY")) { QTimer::singleShot(0, qApp, &QCoreApplication::quit); return true; }
        const QString dir = QCoreApplication::applicationDirPath();
        for (int i = 0; i < all.size(); ++i) {
            auto view = std::make_unique<QQuickView>(&engine, nullptr);
            pin(*view, all[i]);
            view->setColor(Qt::black);
            view->setResizeMode(QQuickView::SizeRootObjectToView);
            auto *layer = W::get(view.get());
            layer->setScope("utility");  // type utilitaire : ni animation d'ouverture ni de fermeture
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(W::Anchors(W::AnchorTop) | W::AnchorBottom | W::AnchorLeft | W::AnchorRight);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            view->setInitialProperties({{"index", i}});
            view->setSource(QUrl::fromLocalFile(dir + "/Capture.qml"));
            if (view->status() != QQuickView::Ready) {
                for (const auto &e : view->errors()) qWarning("%s", qPrintable(e.toString()));
                QCoreApplication::exit(3);
                return false;
            }
            view->show();
            views.push_back(std::move(view));
        }
        return true;
    }

    Q_INVOKABLE void cancel() {
        closeViews();
        // Fin différée : un client qui se termine pendant la fermeture de son calque bloque
        // ensuite les captures de KWin (essai : la capture suivante ne répond plus).
        quitTimer.start(1200);
    }

    // Sélection ou écran entier (rect en coordonnées logiques de l'écran).
    Q_INVOKABLE void photo(int screen, const QRectF &rect) {
        if (screen < 0 || screen >= frozen.size()) return;
        remember(screen, rect);
        const QImage &source = m_pointer && !pointerFrozen.value(screen).isNull() ? pointerFrozen[screen] : frozen[screen];
        const double ratio = m_screens[screen].toMap().value("ratio").toDouble();
        const QRect pixels = QRectF(rect.x() * ratio, rect.y() * ratio, rect.width() * ratio, rect.height() * ratio)
                                 .toAlignedRect().intersected(source.rect());
        closeViews();
        save(source.copy(pixels));
    }

    Q_INVOKABLE void photoWindow(const QString &uuid) {
        remember(-1, {});
        closeViews();
        QString error;
        const QImage image = grab("CaptureWindow", {uuid}, {{"native-resolution", true}, {"include-decoration", true},
                                                           {"include-shadow", false}, {"include-cursor", m_pointer}}, &error);
        if (image.isNull()) return fail(error);
        save(image);
    }

    Q_INVOKABLE void recordArea(int screen, const QRectF &rect) {
        if (screen < 0 || screen >= m_screens.size()) return;
        remember(screen, rect);
        const auto s = m_screens[screen].toMap();
        const QRect global = rect.translated(s.value("x").toInt(), s.value("y").toInt()).toAlignedRect();
        const double ratio = s.value("ratio").toDouble();
        startStream(screen, [this, global, ratio](uint32_t pointer) {
            return cast.stream_region(global.x(), global.y(), global.width(), global.height(),
                                      wl_fixed_from_double(ratio), pointer);
        });
    }

    Q_INVOKABLE void recordWindow(const QString &uuid) {
        remember(-1, {});
        startStream(m_active, [this, uuid](uint32_t pointer) { return cast.stream_window(uuid, pointer); });
    }

public slots:
    Q_SCRIPTABLE void Activate() {
        if (record) stop();
        else open();
    }
    Q_SCRIPTABLE void stop() {
        if (!record || record->state() != PipeWireBaseEncodedStream::Recording) return;
        elapsedTimer.stop();
        record->stop();
        emit renderingChanged();
    }

private slots:
    void notificationAction(uint id, const QString &action) {
        if (id != notification || action != "default" || lastFile.isEmpty()) return;
        QDesktopServices::openUrl(QUrl::fromLocalFile(lastFile));
        QTimer::singleShot(500, [] { QGuiApplication::quit(); });
    }
    void notificationClosed(uint id, uint) {
        if (id == notification && views.empty() && !record) QTimer::singleShot(300, [] { QGuiApplication::quit(); });
    }

signals:
    void screensChanged();
    void windowsChanged();
    void settingsChanged();
    void activeChanged();
    void elapsedChanged();
    void renderingChanged();

private:
    // À sa création, Qt rattache la fenêtre à l'écran qui contient le centre de sa géométrie : sans
    // position, tous les calques allaient sur l'écran de gauche (même règle que Outputs::pin).
    static void pin(QWindow &window, QScreen *screen) {
        window.setScreen(screen);
        window.setGeometry(QRect(screen->geometry().topLeft(), QSize(2, 2)));
    }

    static QString uiPath() {
        const QString local = QCoreApplication::applicationDirPath() + "/ui";
        if (QFileInfo::exists(local + "/Sora/UI/qmldir")) return local;
        return qEnvironmentVariable("SORA_UI_PATH", QStringLiteral(SORA_UI_DIR));
    }

    void remember(int screen, const QRectF &rect) {
        QSettings settings("sora", "capture");
        settings.setValue("mode", m_mode);
        settings.setValue("video", m_video);
        settings.setValue("pointer", m_pointer);
        if (screen >= 0 && m_mode == "area") {
            settings.setValue("selection", rect.toAlignedRect());
            settings.setValue("screen", m_screens.value(screen).toMap().value("name"));
        }
    }

    void closeViews() {
        for (auto &view : views) view->hide();
        // Destruction différée : l'appel vient souvent d'un élément QML de ces vues.
        auto *old = new std::vector<std::unique_ptr<QQuickView>>(std::move(views));
        views.clear();
        QTimer::singleShot(0, [old] { delete old; });
    }

    void save(const QImage &image) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/Captures d'écran";
        QDir().mkpath(dir);
        const QString path = freeName(dir, "Capture d'écran du " + QDateTime::currentDateTime().toString("yyyy-MM-dd hh-mm-ss"), "png");
        if (!image.save(path, "PNG")) return fail(QStringLiteral("Écriture impossible dans %1").arg(dir));
        // Presse-papiers : wl-copy garde l'image disponible après la fin de ce programme.
        if (qEnvironmentVariableIsEmpty("SORA_CAPTURE_NOCOPY"))
            QProcess::startDetached("sh", {"-c", "exec wl-copy --type image/png <\"$0\"", path});
        lastFile = path;
        qInfo("SORA_CAPTURE_SAVED %s %dx%d", qPrintable(path), image.width(), image.height());
        notify("Capture d'écran", "Copiée dans le presse-papiers", path);
        finish();
    }

    void startStream(int screen, const std::function<::zkde_screencast_stream_unstable_v1 *(uint32_t)> &request) {
        closeViews();
        if (!cast.isActive()) return fail(QStringLiteral("KWin refuse l'enregistrement de l'écran."));
        const uint32_t pointer = m_pointer ? QtWayland::zkde_screencast_unstable_v1::pointer_embedded
                                           : QtWayland::zkde_screencast_unstable_v1::pointer_hidden;
        // Laisse KWin retirer le calque de l'écran avant le début du flux.
        QTimer::singleShot(250, this, [this, screen, request, pointer] {
            stream.reset(new Stream(request(pointer)));
            connect(stream.get(), &Stream::failed, this, [this](const QString &error) { fail(error); });
            connect(stream.get(), &Stream::closed, this, &Capture::stop);
            connect(stream.get(), &Stream::created, this, [this, screen](quint32 node) { startRecording(screen, node); });
        });
    }

    void startRecording(int screen, quint32 node) {
        record.reset(new PipeWireRecord);
        record->setNodeId(node);
        // H.264 (MP4, lisible partout ; matériel si VA-API le permet), sinon VP9, sinon le premier proposé.
        const auto encoders = record->suggestedEncoders();
        for (auto e : {PipeWireBaseEncodedStream::H264Main, PipeWireBaseEncodedStream::H264Baseline,
                       PipeWireBaseEncodedStream::VP9}) {
            if (encoders.contains(e)) { record->setEncoder(e); break; }
        }
        if (record->encoder() == PipeWireBaseEncodedStream::NoEncoder && !encoders.isEmpty()) record->setEncoder(encoders.first());
        record->setMaxFramerate(60, 1);
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation) + "/Enregistrements d'écran";
        QDir().mkpath(dir);
        lastFile = freeName(dir, "Enregistrement d'écran du " + QDateTime::currentDateTime().toString("yyyy-MM-dd hh-mm-ss"),
                            record->extension());
        record->setOutput(lastFile);
        connect(record.get(), &PipeWireBaseEncodedStream::errorFound, this, [this](const QString &error) {
            qWarning("sora-capture : %s", qPrintable(error));
        });
        connect(record.get(), &PipeWireBaseEncodedStream::stateChanged, this, [this] {
            emit renderingChanged();
            if (record->state() != PipeWireBaseEncodedStream::Idle) return;
            indicator.reset();
            stream.reset();
            const QFileInfo file(lastFile);
            if (file.exists() && file.size() > 0) {
                qInfo("SORA_CAPTURE_RECORDED %s %lld", qPrintable(lastFile), file.size());
                notify("Enregistrement d'écran", file.fileName(), lastFile);
            } else {
                notify("Enregistrement impossible", "Aucune image reçue de l'écran.", {});
            }
            QTimer::singleShot(0, this, [this] { record.reset(); finish(); });
        });
        record->start();
        m_elapsed = 0;
        emit elapsedChanged();
        elapsedTimer.start();
        showIndicator(screen);
        if (!test().isEmpty()) QTimer::singleShot(2000, this, &Capture::stop);
    }

    // Pastille « enregistrement en cours » sous l'îlot de droite ; un clic l'arrête.
    void showIndicator(int screen) {
        indicator = std::make_unique<QQuickView>(&engine, nullptr);
        if (screen >= 0 && screen < QGuiApplication::screens().size()) pin(*indicator, QGuiApplication::screens()[screen]);
        indicator->setColor(Qt::transparent);
        indicator->setResizeMode(QQuickView::SizeViewToRootObject);
        auto *layer = W::get(indicator.get());
        layer->setScope("utility");
        layer->setLayer(W::LayerOverlay);
        layer->setAnchors(W::Anchors(W::AnchorTop) | W::AnchorRight);
        layer->setMargins({0, 8, 12, 0});
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(W::KeyboardInteractivityNone);
        indicator->setSource(QUrl::fromLocalFile(QCoreApplication::applicationDirPath() + "/Recording.qml"));
        indicator->show();
    }

    void fail(const QString &error) {
        qWarning("sora-capture : %s", qPrintable(error));
        closeViews();
        notify("Capture impossible", error, {});
        indicator.reset();
        stream.reset();
        record.reset();
        finish();
    }

    void finish() {
        if (!test().isEmpty()) quitTimer.start(1200);  // voir cancel()
        else idleTimer.start();
    }

    void notify(const QString &summary, const QString &body, const QString &file) {
        QVariantMap hints;
        QStringList actions;
        if (!file.isEmpty()) {
            actions << "default" << "Ouvrir";
            if (file.endsWith(".png")) hints["image-path"] = QUrl::fromLocalFile(file).toString();
        }
        hints["desktop-entry"] = "org.sora.Capture";
        QDBusInterface n("org.freedesktop.Notifications", "/org/freedesktop/Notifications", "org.freedesktop.Notifications");
        // Remplace la notification précédente au lieu d'en empiler une par capture : deux
        // bulles rapprochées avaient laissé une bulle vide figée chez mako 1.10 (« no buffer
        // available », 28 décembre).
        const QDBusReply<uint> reply = n.call("Notify", "Capture d'écran", notification, "", summary, body, actions, hints, -1);
        notification = reply.isValid() ? reply.value() : 0;
    }

    QQmlEngine engine;
    QList<QImage> frozen, pointerFrozen;
    std::vector<std::unique_ptr<QQuickView>> views;
    std::unique_ptr<QQuickView> indicator;
    KWayland::Client::Registry registry;
    KWayland::Client::PlasmaWindowManagement *management = nullptr;
    Screencasting cast;
    std::unique_ptr<Stream> stream;
    std::unique_ptr<PipeWireRecord> record;
    QTimer elapsedTimer, idleTimer, quitTimer;
    QVariantList m_screens;
    QVariantMap m_selection;
    QString m_mode, m_window, currentDesktop, savedScreen, lastFile;
    QRect savedSelection;
    bool m_video = false, m_pointer = false;
    int m_active = 0, m_elapsed = 0, generation = 0;
    uint notification = 0;
};

int main(int argc, char **argv) {
    QGuiApplication::setDesktopFileName("org.sora.Capture");
    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerService("org.sora.Capture")) {
        // Déjà lancé : lui transmettre la demande (ouvrir, ou arrêter l'enregistrement).
        QDBusInterface("org.sora.Capture", "/Capture", "org.sora.Capture", bus).call("Activate");
        return 0;
    }
    Capture capture;
    bus.registerObject("/Capture", &capture, QDBusConnection::ExportScriptableSlots);
    if (!capture.open()) {
        QTimer::singleShot(8000, &app, &QGuiApplication::quit);
    }
    return app.exec();
}

#include "capture.moc"
