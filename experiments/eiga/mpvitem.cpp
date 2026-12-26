#include "mpvitem.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <mpv/client.h>
#include <mpv/render_gl.h>
#include <QDir>
#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QtGui/qguiapplication_platform.h>

namespace {

QVariant fromNode(const mpv_node &node) {
    switch (node.format) {
    case MPV_FORMAT_STRING: return QString::fromUtf8(node.u.string);
    case MPV_FORMAT_FLAG: return bool(node.u.flag);
    case MPV_FORMAT_INT64: return qlonglong(node.u.int64);
    case MPV_FORMAT_DOUBLE: return node.u.double_;
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        for (int i = 0; i < node.u.list->num; ++i) list << fromNode(node.u.list->values[i]);
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < node.u.list->num; ++i) map.insert(QString::fromUtf8(node.u.list->keys[i]), fromNode(node.u.list->values[i]));
        return map;
    }
    default: return {};
    }
}

void *procAddress(void *, const char *name) {
    QOpenGLContext *gl = QOpenGLContext::currentContext();
    return gl ? reinterpret_cast<void *>(gl->getProcAddress(QByteArray(name))) : nullptr;
}

void onUpdate(void *item) { QMetaObject::invokeMethod(static_cast<MpvItem *>(item), "update", Qt::QueuedConnection); }
void onWakeup(void *item) { QMetaObject::invokeMethod(static_cast<MpvItem *>(item), "events", Qt::QueuedConnection); }

class MpvRenderer : public QQuickFramebufferObject::Renderer {
public:
    explicit MpvRenderer(MpvItem *item) : item(item) {}
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override {
        if (!item->context) {
            mpv_opengl_init_params gl{procAddress, nullptr};
            QList<mpv_render_param> params{{MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
                                           {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl}};
            // Affichage Wayland : partage des images décodées par VA-API sans copie.
            if (auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>())
                if (wl_display *display = wayland->display()) params << mpv_render_param{MPV_RENDER_PARAM_WL_DISPLAY, display};
            params << mpv_render_param{MPV_RENDER_PARAM_INVALID, nullptr};
            if (mpv_render_context_create(&item->context, item->handle(), params.data()) < 0) item->context = nullptr;
            else {
                mpv_render_context_set_update_callback(item->context, onUpdate, item);
                QMetaObject::invokeMethod(item, "contextReady", Qt::QueuedConnection);
            }
        }
        return QQuickFramebufferObject::Renderer::createFramebufferObject(size);
    }
    void render() override {
        if (!item->context) return;
        QOpenGLFramebufferObject *fbo = framebufferObject();
        mpv_opengl_fbo target{int(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flip = 0;
        mpv_render_param params[] = {{MPV_RENDER_PARAM_OPENGL_FBO, &target}, {MPV_RENDER_PARAM_FLIP_Y, &flip}, {MPV_RENDER_PARAM_INVALID, nullptr}};
        mpv_render_context_render(item->context, params);
        QQuickOpenGLUtils::resetOpenGLState();
    }
private:
    MpvItem *item;
};

}

MpvItem::MpvItem(QQuickItem *parent) : QQuickFramebufferObject(parent) {
    mpv = mpv_create();
    auto option = [this](const char *name, const char *value) { mpv_set_option_string(mpv, name, value); };
    option("vo", "libmpv");
    option("hwdec", qEnvironmentVariableIsSet("EIGA_HWDEC") ? qgetenv("EIGA_HWDEC").constData() : "auto-safe");
    option("keep-open", "yes");
    option("idle", "yes");
    option("terminal", "no");
    option("msg-level", "all=warn");
    option("input-default-bindings", "no");
    option("input-vo-keyboard", "no");
    option("osc", "no");
    option("ytdl", "no");
    option("sub-auto", "fuzzy");
    option("audio-client-name", "Eiga");
    option("audio-display", "no");
    // Reprise : seule la position est retenue (pas le volume ni les pistes).
    const QString state = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/eiga/reprise";
    QDir().mkpath(state);
    option("watch-later-dir", state.toUtf8().constData());
    option("watch-later-options", "start");
    option("resume-playback", "yes");
    // Sans sortie son utilisable, la vidéo se lit quand même (null en dernier recours).
    option("ao", qEnvironmentVariableIsSet("EIGA_AO") ? qgetenv("EIGA_AO").constData() : "pipewire,pulse,alsa,null");
    mpv_initialize(mpv);
    mpv_observe_property(mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(mpv, 0, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(mpv, 0, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(mpv, 0, "eof-reached", MPV_FORMAT_FLAG);
    mpv_observe_property(mpv, 0, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(mpv, 0, "mute", MPV_FORMAT_FLAG);
    mpv_observe_property(mpv, 0, "dwidth", MPV_FORMAT_INT64);
    mpv_observe_property(mpv, 0, "dheight", MPV_FORMAT_INT64);
    mpv_observe_property(mpv, 0, "hwdec-current", MPV_FORMAT_STRING);
    mpv_observe_property(mpv, 0, "track-list", MPV_FORMAT_NODE);
    if (qEnvironmentVariableIsSet("EIGA_DEBUG")) mpv_request_log_messages(mpv, qgetenv("EIGA_DEBUG").constData());
    mpv_set_wakeup_callback(mpv, onWakeup, this);
    connect(this, &MpvItem::stateChanged, this, &MpvItem::keepScreenOn);
}

// Écran allumé pendant la lecture d'une vidéo (pas en pause, pas à la fin) : demande
// org.freedesktop.ScreenSaver, levée à la pause ou à la fermeture d'Eiga.
void MpvItem::keepScreenOn() {
    const bool want = m_loaded && !m_paused && !m_ended && m_width > 0;
    if (want == m_keepOn) return;
    m_keepOn = want;
    auto unInhibit = [](uint cookie) {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.ScreenSaver", "/ScreenSaver",
                                                "org.freedesktop.ScreenSaver", "UnInhibit");
        m << cookie;
        QDBusConnection::sessionBus().call(m, QDBus::NoBlock);
    };
    if (!want) {
        if (m_inhibit) unInhibit(m_inhibit);
        m_inhibit = 0;
        return;
    }
    auto m = QDBusMessage::createMethodCall("org.freedesktop.ScreenSaver", "/ScreenSaver",
                                            "org.freedesktop.ScreenSaver", "Inhibit");
    m << QStringLiteral("Eiga") << QStringLiteral("Lecture vidéo");
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(m, 3000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, unInhibit](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<uint> reply = *w;
        w->deleteLater();
        if (reply.isError()) return;
        if (m_keepOn && !m_inhibit) m_inhibit = reply.value();
        else unInhibit(reply.value());  // lecture arrêtée entre-temps
    });
}

MpvItem::~MpvItem() {
    saveResume();
    if (context) mpv_render_context_free(context);
    mpv_terminate_destroy(mpv);
}

QQuickFramebufferObject::Renderer *MpvItem::createRenderer() const {
    window()->setPersistentGraphics(true);
    return new MpvRenderer(const_cast<MpvItem *>(this));
}

void MpvItem::command(const QStringList &args) {
    QList<QByteArray> bytes;
    for (const QString &a : args) bytes << a.toUtf8();
    QList<const char *> argv;
    for (const QByteArray &b : bytes) argv << b.constData();
    argv << nullptr;
    mpv_command_async(mpv, 0, argv.data());
}

void MpvItem::set(const char *name, const QString &value) {
    mpv_set_property_string(mpv, name, value.toUtf8().constData());
}

void MpvItem::saveResume() {
    // Retenue seulement au milieu d'une vidéo : pas au tout début, ni à la fin.
    if (m_resume && m_loaded && !m_ended && m_position > 10 && m_position < m_duration - 10) {
        const char *args[] = {"write-watch-later-config", nullptr};
        mpv_command(mpv, args);
    }
}

void MpvItem::setSource(const QString &path) {
    if (path == m_source) return;
    saveResume();
    m_source = path;
    m_loaded = m_ended = false;
    m_position = m_duration = 0;
    m_error.clear();
    load();
    emit sourceChanged();
    emit stateChanged();
    emit positionChanged();
}

// mpv n'ouvre la sortie vidéo qu'au chargement : attendre le contexte de rendu,
// sinon la vidéo serait lue sans image.
void MpvItem::load() {
    if (m_source.isEmpty()) command({"stop"});
    else if (m_ready) {
        set("resume-playback", m_resume ? "yes" : "no");
        command({"loadfile", m_source, "replace"});
    }
}

void MpvItem::contextReady() {
    m_ready = true;
    load();
}

void MpvItem::setPaused(bool paused) {
    if (paused == m_paused) return;
    // Lecture relancée à la fin : depuis le début.
    if (!paused && m_ended) seek(0);
    int flag = paused;
    mpv_set_property_async(mpv, 0, "pause", MPV_FORMAT_FLAG, &flag);
    m_paused = paused;
    emit stateChanged();
}

void MpvItem::setVolume(int volume) {
    double v = qBound(0, volume, 100);
    mpv_set_property_async(mpv, 0, "volume", MPV_FORMAT_DOUBLE, &v);
}

void MpvItem::setMuted(bool muted) {
    int flag = muted;
    mpv_set_property_async(mpv, 0, "mute", MPV_FORMAT_FLAG, &flag);
}

void MpvItem::setRotate(int degrees) {
    degrees = ((degrees % 360) + 360) % 360;
    if (degrees == m_rotate) return;
    m_rotate = degrees;
    set("video-rotate", QString::number(degrees));
    emit stateChanged();
}

void MpvItem::seek(double seconds, bool exact) {
    command({"seek", QString::number(qMax(0.0, seconds), 'f', 3), "absolute", exact ? "exact" : "keyframes"});
    m_position = seconds;
    emit positionChanged();
}

void MpvItem::seekBy(double seconds) { command({"seek", QString::number(seconds, 'f', 3), "relative", "exact"}); }

void MpvItem::frameStep(bool forward) { command({forward ? "frame-step" : "frame-back-step"}); }

void MpvItem::setLoop(double a, double b) {
    set("ab-loop-a", a < b ? QString::number(a, 'f', 3) : "no");
    set("ab-loop-b", a < b ? QString::number(b, 'f', 3) : "no");
}

void MpvItem::setTrack(const QString &type, int id) {
    set(type == "sub" ? "sid" : "aid", id > 0 ? QString::number(id) : "no");
}

void MpvItem::stop() { setSource({}); }

void MpvItem::events() {
    while (mpv) {
        mpv_event *event = mpv_wait_event(mpv, 0);
        if (event->event_id == MPV_EVENT_NONE) break;
        if (event->event_id == MPV_EVENT_LOG_MESSAGE) {
            const auto *m = static_cast<mpv_event_log_message *>(event->data);
            qInfo().noquote() << "mpv" << m->prefix << QString::fromUtf8(m->text).trimmed();
            continue;
        }
        if (event->event_id == MPV_EVENT_FILE_LOADED) {
            m_loaded = true;
            emit stateChanged();
        } else if (event->event_id == MPV_EVENT_END_FILE) {
            const auto *end = static_cast<mpv_event_end_file *>(event->data);
            if (end->reason == MPV_END_FILE_REASON_ERROR) {
                qWarning() << "eiga: lecture impossible :" << mpv_error_string(end->error);
                m_error = QStringLiteral("Impossible de lire cette vidéo.");
                m_loaded = false;
                emit stateChanged();
            }
        } else if (event->event_id == MPV_EVENT_PROPERTY_CHANGE) {
            const auto *p = static_cast<mpv_event_property *>(event->data);
            const QByteArray name(p->name);
            if (p->format == MPV_FORMAT_NONE) {
                if (name == "time-pos") { m_position = 0; emit positionChanged(); }
                continue;
            }
            if (name == "time-pos") {
                m_position = *static_cast<double *>(p->data);
                if (qEnvironmentVariableIsSet("EIGA_TRACE")) qInfo() << "pos" << m_position;
                emit positionChanged();
                continue;
            }
            if (name == "duration") m_duration = *static_cast<double *>(p->data);
            else if (name == "pause") m_paused = *static_cast<int *>(p->data);
            else if (name == "eof-reached") {
                const bool ended = *static_cast<int *>(p->data);
                if (ended && !m_ended) { m_ended = true; emit stateChanged(); emit endReached(); continue; }
                m_ended = ended;
            } else if (name == "volume") m_volume = qRound(*static_cast<double *>(p->data));
            else if (name == "mute") m_muted = *static_cast<int *>(p->data);
            else if (name == "dwidth") m_width = int(*static_cast<int64_t *>(p->data));
            else if (name == "dheight") m_height = int(*static_cast<int64_t *>(p->data));
            else if (name == "hwdec-current") m_hwdec = QString::fromUtf8(*static_cast<char **>(p->data));
            else if (name == "track-list") {
                m_tracks = fromNode(*static_cast<mpv_node *>(p->data)).toList();
                emit tracksChanged();
                continue;
            }
            emit stateChanged();
        }
    }
}
