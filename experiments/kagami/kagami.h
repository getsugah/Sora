#pragma once
// Kagami 鏡 — pont entre le socle (photos.h) et l'interface QML.
#include "photos.h"
#include <QClipboard>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QLocale>
#include <QMimeDatabase>
#include <QQuickAsyncImageProvider>
#include <QRunnable>
#include <QThreadPool>
#include <QUrl>

// image://photo/<chemin encodé>?<révision> et image://thumb/… : lecture hors du fil principal.
class PhotoResponse : public QQuickImageResponse, public QRunnable {
public:
    PhotoResponse(const QString &id, const QSize &requested, bool thumb) : id(id), requested(requested), thumb(thumb) {
        setAutoDelete(false);
    }
    QQuickTextureFactory *textureFactory() const override { return QQuickTextureFactory::textureFactoryForImage(image); }
    QString errorString() const override { return image.isNull() ? QStringLiteral("Image illisible") : QString(); }
    void run() override {
        const QString path = QUrl::fromPercentEncoding(id.section('?', 0, 0).toUtf8());
        if (thumb) image = Photos::thumbnail(path, qMax(requested.width(), requested.height()) > 128 ? 256 : 128);
        else image = Photos::load(path, requested);
        emit finished();
    }
private:
    QString id;
    QSize requested;
    bool thumb;
    QImage image;
};

class PhotoProvider : public QQuickAsyncImageProvider {
public:
    explicit PhotoProvider(bool thumb) : thumb(thumb) {
        pool.setMaxThreadCount(thumb ? qMax(2, QThread::idealThreadCount() / 2) : 2);
    }
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requested) override {
        auto *response = new PhotoResponse(id, requested, thumb);
        pool.start(response);
        return response;
    }
private:
    bool thumb;
    QThreadPool pool;
};

class Kagami : public QObject {
    Q_OBJECT
public:
    explicit Kagami(Photos::PhotoModel *model, QObject *parent = nullptr) : QObject(parent), model(model) {}

    // Adresse d'image pour QML (chemin encodé, révision pour forcer le rechargement).
    Q_INVOKABLE QString source(const QString &path, int revision, bool thumb) const {
        // Concaténation, pas arg() : le chemin encodé contient « %2F », pris pour un emplacement.
        return QStringLiteral("image://") + (thumb ? "thumb" : "photo") + '/' +
               QString::fromUtf8(QUrl::toPercentEncoding(path)) + '?' + QString::number(revision);
    }

    Q_INVOKABLE bool animated(const QString &path) const {
        QImageReader reader(path);
        return reader.supportsAnimation() && reader.imageCount() > 1;
    }

    // Informations du volet : libellés déjà formatés, en français.
    // Taille affichée (orientation appliquée), lue dans l'en-tête du fichier : immédiate.
    Q_INVOKABLE QSize dimensions(const QString &path, int revision = 0) const {
        Q_UNUSED(revision)
        QImageReader reader(path);
        reader.setAutoTransform(true);
        QSize size = reader.size();
        if (size.isValid() && (reader.transformation() & QImageIOHandler::TransformationRotate90)) size.transpose();
        return size;
    }
    Q_INVOKABLE QUrl fileUrl(const QString &path) const { return QUrl::fromLocalFile(path); }

    Q_INVOKABLE QVariantList details(const QString &path, int revision = 0) const {
        Q_UNUSED(revision)
        QVariantList rows;
        const QFileInfo info(path);
        if (!info.exists()) return rows;
        auto add = [&rows](const QString &label, const QString &value) {
            if (!value.isEmpty()) rows << QVariantMap{{"label", label}, {"value", value}};
        };
        const QLocale fr(QLocale::French, QLocale::France);
        QImageReader reader(path);
        reader.setAutoTransform(true);
        QSize size = reader.size();
        if (size.isValid() && (reader.transformation() & QImageIOHandler::TransformationRotate90)) size.transpose();
        const Photos::Metadata m = Photos::readMetadata(path);
        if (m.taken.isValid()) add("Prise de vue", capital(fr.toString(m.taken, "dddd d MMMM yyyy 'à' HH:mm")));
        if (size.isValid())
            add("Dimensions", QStringLiteral("%1 × %2 · %3 Mpx").arg(size.width()).arg(size.height())
                                  .arg(fr.toString(size.width() * double(size.height()) / 1e6, 'f', 1)));
        add("Poids", fr.formattedDataSize(info.size(), 1, QLocale::DataSizeTraditionalFormat).replace("B", "o"));
        add("Format", QMimeDatabase().mimeTypeForFile(info).comment());
        add("Appareil", m.camera);
        add("Objectif", m.lens);
        QStringList settings;
        for (const QString &s : {m.aperture, m.exposure, m.iso, m.focal}) if (!s.isEmpty()) settings << s;
        add("Réglages", settings.join(QStringLiteral(" · ")));
        add("Modifiée", capital(fr.toString(info.lastModified(), "d MMMM yyyy 'à' HH:mm")));
        add("Dossier", QDir::toNativeSeparators(info.absolutePath()).replace(QDir::homePath(), "~"));
        return rows;
    }

    Q_INVOKABLE QString rotate(const QString &path, bool clockwise) {
        const QString error = Photos::rotate(path, clockwise);
        if (error.isEmpty()) model->touch(path);
        return error;
    }
    Q_INVOKABLE QString trash(const QString &path) {
        const QString trashed = Photos::trash(path);
        if (!trashed.isEmpty()) model->forget(path);
        return trashed;
    }
    Q_INVOKABLE bool untrash(const QString &trashed, const QString &original) {
        if (!Photos::untrash(trashed, original)) return false;
        model->reinsert(original);
        return true;
    }
    Q_INVOKABLE void copy(const QString &path) const {
        const QImage image = Photos::load(path);
        if (!image.isNull()) QGuiApplication::clipboard()->setImage(image);
    }
    Q_INVOKABLE void openFolder(const QString &path) const {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    }
    Q_INVOKABLE QString folderName(const QString &folder) const {
        if (QFileInfo(folder) == QFileInfo(QDir::homePath())) return QStringLiteral("Dossier personnel");
        return QFileInfo(folder).fileName();
    }

private:
    static QString capital(QString s) { if (!s.isEmpty()) s[0] = s[0].toUpper(); return s; }
    Photos::PhotoModel *model;
};
