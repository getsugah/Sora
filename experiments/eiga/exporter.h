#pragma once
// Eiga : modification et assemblage par ffmpeg, en arrière-plan, annulables.
// Encodage par la carte graphique (VA-API, H.264) quand elle le permet, sinon x264 ;
// en cas d'échec de VA-API, nouvel essai en x264. Le fichier n'apparaît sous son nom
// qu'une fois terminé (« .part » pendant l'écriture). L'original n'est jamais modifié.
#include "media.h"
#include <QObject>
#include <QProcess>
#include <QVariantMap>

class Exporter : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QString task READ task NOTIFY changed)
    Q_PROPERTY(QString encoder READ encoderName NOTIFY changed)
public:
    explicit Exporter(QObject *parent = nullptr);
    ~Exporter() override;

    bool running() const { return process.state() != QProcess::NotRunning || probing; }
    double progress() const { return m_progress; }
    QString task() const { return m_task; }
    QString encoderName() const;

    // edit : start, end, rotation, mirror, crop {x, y, width, height} en fractions, height, mute.
    Q_INVOKABLE QString exportEdit(const QString &path, const QVariantMap &edit);
    Q_INVOKABLE QString assemble(const QStringList &paths, int height);
    Q_INVOKABLE void cancel();

    static VideoEdit::Edit editFrom(const QVariantMap &map);
    static QString folderFor(const QString &source);

signals:
    void changed();
    void finished(bool ok, const QString &output, const QString &error);

private:
    void launch();
    void detectThenLaunch();
    void done(bool ok, const QString &error);

    enum class Kind { Edit, Assemble } kind = Kind::Edit;
    QProcess process;
    bool probing = false, retried = false, cancelled = false;
    double m_progress = 0, total = 0;
    QString m_task, output, errors;
    // Travail en cours, pour le relancer en x264 si VA-API échoue.
    QString source;
    Media::Probe sourceProbe;
    VideoEdit::Edit edit;
    QList<VideoEdit::Clip> clips;
    int height = 0;
    VideoEdit::Encoder current = VideoEdit::Encoder::Software;
    static int vaapi;  // -1 inconnu, 0 non, 1 oui
};
