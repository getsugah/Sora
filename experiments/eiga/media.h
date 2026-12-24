#pragma once
// Eiga : socle sans interface.
// - Probe : informations d'une vidéo (ffprobe), taille affichée (rotation appliquée).
// - frame : une image de la vidéo (ffmpeg), pour les vignettes et la bande de la coupe.
// - Edit / Clip : description d'une modification ou d'un assemblage, traduite en
//   arguments ffmpeg (fonctions pures, testées sans lancer ffmpeg).
#include <QDateTime>
#include <QImage>
#include <QRectF>
#include <QSize>
#include <QStringList>

namespace Media {

const QStringList &suffixes();
bool isVideo(const QString &path);

struct Probe {
    bool ok = false;
    double duration = 0;      // secondes
    int width = 0, height = 0; // taille stockée
    int rotation = 0;          // degrés dans le sens horaire à appliquer à l'affichage (0, 90, 180, 270)
    double fps = 0;
    bool audio = false;
    QString videoCodec, audioCodec, container;
    qint64 bitrate = 0;        // bit/s
    int audioChannels = 0;
    QDateTime created;
    QSize display() const;     // taille affichée
};
Probe parseProbe(const QByteArray &json);
Probe probe(const QString &path);

// Image de la vidéo à l'instant donné, réduite à edge pixels de côté au plus.
QImage frame(const QString &path, double seconds, int edge);

QString durationLabel(double seconds);          // 0:07, 1:05, 1:02:03
QString codecLabel(const QString &codec);       // h264 → H.264

// Vignette freedesktop (~/.cache/thumbnails, partagées avec Hako) ; durée notée dans
// Thumb::Movie::Length.
QImage thumbnail(const QString &path, int size);

}

namespace VideoEdit {

enum class Encoder { Vaapi, Software };

struct Edit {
    double start = 0, end = 0;   // secondes ; end <= start : jusqu'à la fin
    int rotation = 0;            // quart de tour horaire : 0, 90, 180, 270
    bool mirror = false;         // miroir horizontal, avant la rotation
    QRectF crop;                 // fraction (0..1) de l'image tournée ; vide : entière
    int height = 0;              // petit côté de sortie (1080, 720…) ; 0 : inchangé (jamais agrandi)
    bool mute = false;
    bool isNoop(const Media::Probe &p) const;
};

// Taille de sortie après miroir, rotation, recadrage et réduction (dimensions paires).
QSize outputSize(const Media::Probe &p, const Edit &e);

QStringList editArgs(const QString &input, const Media::Probe &p, const Edit &e, Encoder enc, const QString &output);

struct Clip { QString path; Media::Probe probe; };
// Taille commune d'un assemblage : forme de la première vidéo, petit côté le plus grand
// (ou height si plus petit).
QSize concatSize(const QList<Clip> &clips, int height);
double concatFps(const QList<Clip> &clips);
QStringList concatArgs(const QList<Clip> &clips, int height, Encoder enc, const QString &output);

// « Vacances (modifiée).mp4 », puis « Vacances (modifiée 2).mp4 »… sans écraser.
QString freeName(const QString &folder, const QString &base, const QString &label);

QStringList encoderArgs(Encoder enc);
QString vaapiDevice();

}
