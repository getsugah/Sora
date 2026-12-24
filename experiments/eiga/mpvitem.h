#pragma once
// Eiga : lecteur mpv (libmpv, API de rendu OpenGL) dans Qt Quick.
// Décodage par la carte graphique (hwdec=auto-safe : VA-API sur AMD et Intel), reprise de
// la lecture là où elle s'était arrêtée, pistes audio et sous-titres.
#include <QQuickFramebufferObject>
#include <QVariantList>

struct mpv_handle;
struct mpv_render_context;

class MpvItem : public QQuickFramebufferObject {
    Q_OBJECT
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY stateChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY stateChanged)
    Q_PROPERTY(bool ended READ ended NOTIFY stateChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY stateChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY stateChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY stateChanged)
    Q_PROPERTY(int videoWidth READ videoWidth NOTIFY stateChanged)
    Q_PROPERTY(int videoHeight READ videoHeight NOTIFY stateChanged)
    Q_PROPERTY(int rotate READ rotate WRITE setRotate NOTIFY stateChanged)
    Q_PROPERTY(bool mirror READ mirror WRITE setMirror NOTIFY stateChanged)
    Q_PROPERTY(QString hwdec READ hwdec NOTIFY stateChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(bool resume READ resume WRITE setResume NOTIFY stateChanged)
public:
    explicit MpvItem(QQuickItem *parent = nullptr);
    ~MpvItem() override;
    Renderer *createRenderer() const override;

    QString source() const { return m_source; }
    void setSource(const QString &path);
    bool paused() const { return m_paused; }
    void setPaused(bool paused);
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    bool ended() const { return m_ended; }
    bool loaded() const { return m_loaded; }
    int volume() const { return m_volume; }
    void setVolume(int volume);
    bool muted() const { return m_muted; }
    void setMuted(bool muted);
    int videoWidth() const { return m_width; }
    int videoHeight() const { return m_height; }
    int rotate() const { return m_rotate; }
    void setRotate(int degrees);
    bool mirror() const { return m_mirror; }
    void setMirror(bool mirror);
    QString hwdec() const { return m_hwdec; }
    QVariantList tracks() const { return m_tracks; }
    QString error() const { return m_error; }
    bool resume() const { return m_resume; }
    void setResume(bool resume) { m_resume = resume; emit stateChanged(); }

    Q_INVOKABLE void seek(double seconds, bool exact = true);
    Q_INVOKABLE void seekBy(double seconds);
    Q_INVOKABLE void frameStep(bool forward);
    Q_INVOKABLE void setLoop(double a, double b);   // boucle de lecture [a, b] ; a >= b : aucune
    Q_INVOKABLE void setTrack(const QString &type, int id);  // "audio" / "sub" ; id 0 : aucune
    Q_INVOKABLE void stop();

    mpv_handle *handle() const { return mpv; }
    mpv_render_context *context = nullptr;

signals:
    void sourceChanged();
    void stateChanged();
    void positionChanged();
    void tracksChanged();
    void endReached();

private slots:
    void events();
    void contextReady();   // contexte de rendu créé (fil de rendu) : chargement possible

private:
    void command(const QStringList &args);
    void set(const char *name, const QString &value);
    void saveResume();
    void load();
    bool m_ready = false;

    mpv_handle *mpv = nullptr;
    QString m_source, m_hwdec, m_error;
    bool m_paused = false, m_ended = false, m_loaded = false, m_muted = false, m_mirror = false, m_resume = true;
    double m_position = 0, m_duration = 0;
    int m_volume = 100, m_width = 0, m_height = 0, m_rotate = 0;
    QVariantList m_tracks;
};
