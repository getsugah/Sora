#pragma once
#include <QObject>
#include <QVariantMap>

class XdgSettings : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE QVariantList defaults() const;
    Q_INVOKABLE QString setDefault(int category, const QString &id) const;
    Q_INVOKABLE QVariantList startup() const;
    Q_INVOKABLE QVariantList candidates() const;
    Q_INVOKABLE QString add(const QString &id) const;
    Q_INVOKABLE QString enable(const QString &file, bool enabled) const;
    Q_INVOKABLE QString remove(const QString &file) const;
};
