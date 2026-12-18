// Liste de lignes pour QML, mise à jour sans tout recréer : les éléments gardent leur
// délégué (survol, sélection, défilement) quand l'ordre ou les valeurs changent.
#pragma once
#include <QAbstractListModel>
#include <QHash>
#include <QVariantMap>

class RowModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    RowModel(const QStringList &roles, const QString &key, QObject *parent = nullptr)
        : QAbstractListModel(parent), names(roles), key(key) {}
    int count() const { return int(rows.size()); }
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid() || index.row() >= rows.size()) return {};
        return rows[index.row()].value(names.value(role - Qt::UserRole));
    }
    QHash<int, QByteArray> roleNames() const override {
        QHash<int, QByteArray> r;
        for (int i = 0; i < names.size(); ++i) r.insert(Qt::UserRole + i, names[i].toUtf8());
        return r;
    }
    Q_INVOKABLE QVariantMap get(int row) const { return rows.value(row); }
    const QList<QVariantMap> &all() const { return rows; }

    // Remplace le contenu par « next » (déjà trié) en signalant suppressions, ajouts, déplacements.
    void setRows(const QList<QVariantMap> &next) {
        QHash<QString, int> wanted;
        for (int i = 0; i < next.size(); ++i) wanted.insert(next[i].value(key).toString(), i);
        for (int i = int(rows.size()) - 1; i >= 0; --i)
            if (!wanted.contains(rows[i].value(key).toString())) {
                beginRemoveRows({}, i, i);
                rows.removeAt(i);
                endRemoveRows();
            }
        for (int target = 0; target < next.size(); ++target) {
            const QString id = next[target].value(key).toString();
            int current = -1;
            for (int j = target; j < rows.size(); ++j)
                if (rows[j].value(key).toString() == id) { current = j; break; }
            if (current < 0) {
                beginInsertRows({}, target, target);
                rows.insert(target, next[target]);
                endInsertRows();
                continue;
            }
            if (current != target) {
                beginMoveRows({}, current, current, {}, target);
                rows.move(current, target);
                endMoveRows();
            }
            if (rows[target] != next[target]) {
                rows[target] = next[target];
                emit dataChanged(index(target), index(target));
            }
        }
        if (previousCount != rows.size()) { previousCount = int(rows.size()); emit countChanged(); }
    }
signals:
    void countChanged();
private:
    QStringList names;
    QString key;
    QList<QVariantMap> rows;
    int previousCount = 0;
};
