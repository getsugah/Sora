#pragma once
#include <QObject>
#include <QTimer>
#include <QVariant>
#include <functional>
#include <memory>

class Devices : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.DeviceTest")
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(int remaining READ remaining NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
public:
    Devices();
    bool screenOption(int output, QString key, QString value);
    QVariantMap state() const { return data; }
    bool busy() const { return running; }
    int remaining() const { return seconds; }
    QString message() const { return feedback; }
    Q_INVOKABLE void refresh();
    // Réseau et Bluetooth seulement (écrans et pointeurs gardés) : rafraîchissement périodique.
    Q_INVOKABLE void refreshRadios();
    Q_INVOKABLE void radio(bool wifi, bool enabled);
    Q_INVOKABLE void connectDevice(bool wifi, int index, bool connect);
    Q_INVOKABLE void editor(bool wifi);
    Q_INVOKABLE void scan(bool wifi);
    Q_INVOKABLE void join(int index, QString password);
    Q_INVOKABLE void forget(bool wifi, int index);
    Q_INVOKABLE void pair(int index);
    Q_INVOKABLE void layout(int index);
    Q_INVOKABLE void pointer(int index, QString key, QVariant value);
    Q_INVOKABLE void display(int output, int mode, double scale);
    Q_INVOKABLE void confirm(bool keep);
signals:
    void changed();
private:
    void tryDisplay(QStringList next, QStringList old);
    void run(std::function<bool()> task, QString success = {}, std::shared_ptr<QString> reason = {}, bool full = true);
    QVariantMap data;
    QString feedback;
    bool running = false;
    int seconds = 0;
    QTimer timer;
    QStringList previous;
};
