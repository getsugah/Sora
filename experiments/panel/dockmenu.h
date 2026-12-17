// Menu contextuel du dock (clic droit sur une icône). L'état est partagé entre les docks
// (un par écran) et la surface du menu, chacun dans son propre moteur QML.
#pragma once
#include <QJsonDocument>
#include <QObject>
#include <QVariant>

class DockMenu : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.DockMenu")
    Q_PROPERTY(bool open READ isOpen NOTIFY changed)
    // title, app (fiche .desktop, vide si inconnue), pinnable, pinned, actions [{id, name}],
    // windows [{id, title, active}], x (centre de l'icône, en pixels depuis la gauche de l'écran).
    Q_PROPERTY(QVariantMap entry READ entry NOTIFY changed)
public:
    bool isOpen() const { return shown; }
    QVariantMap entry() const { return data; }
    Q_INVOKABLE void show(QVariantMap value) {
        data = value;
        shown = true;
        emit changed();
    }
public slots:
    void close() {
        if (!shown) return;
        shown = false;
        emit changed();
    }
    // Essais : contenu du menu ouvert, en JSON.
    QString describe() const {
        auto map = data;
        map["open"] = shown;
        return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
    }
signals:
    void changed();
private:
    QVariantMap data;
    bool shown = false;
};
