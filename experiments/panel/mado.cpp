#include "mado.h"
#include <QDBusMessage>
#include <QJsonDocument>
#include <QRegularExpression>
#include <cmath>
#include <limits>

Mado::Mado() {
    clock.start();
    expiry.setSingleShot(true);
    expiry.setTimerType(Qt::PreciseTimer);
    connect(&expiry, &QTimer::timeout, this, [this] { expire(); refresh(); });
}

bool Mado::Publish(const QString &appId, const QString &activityId, const QVariantMap &fields) {
    static const QRegularExpression identifier("^[A-Za-z0-9][A-Za-z0-9_.-]{0,127}\\z");
    if (!calledFromDBus() || !identifier.match(appId).hasMatch() || !identifier.match(activityId).hasMatch())
        return false;

    const auto title = fields.value("title");
    const auto description = fields.value("description", QString());
    const auto icon = fields.value("icon", QString());
    const auto progress = fields.value("progress", -1.0);
    const auto details = fields.value("details", QStringList());
    const auto priority = fields.value("priority", 0);
    const auto ttl = fields.value("ttl", 15u);
    if (title.metaType().id() != QMetaType::QString || title.toString().trimmed().isEmpty() || title.toString().size() > 120 ||
        description.metaType().id() != QMetaType::QString || description.toString().size() > 240 ||
        icon.metaType().id() != QMetaType::QString || (!icon.toString().isEmpty() && !identifier.match(icon.toString()).hasMatch()) ||
        progress.metaType().id() != QMetaType::Double || !std::isfinite(progress.toDouble()) ||
        (progress.toDouble() != -1 && (progress.toDouble() < 0 || progress.toDouble() > 1)) ||
        details.metaType().id() != QMetaType::QStringList || details.toStringList().size() > 3 ||
        priority.metaType().id() != QMetaType::Int || priority.toInt() < -100 || priority.toInt() > 100 ||
        ttl.metaType().id() != QMetaType::UInt || ttl.toUInt() < 1 || ttl.toUInt() > 300)
        return false;

    auto lines = details.toStringList();
    for (QString &line : lines) {
        if (line.size() > 120) return false;
        line = line.simplified();
    }
    lines.removeAll(QString());
    const QString owner = message().service();
    expire();
    int owned = 0;
    Activity *previous = nullptr;
    for (auto &entry : activities) {
        if (entry.owner != owner) continue;
        ++owned;
        if (entry.fields.value("appId") == appId && entry.fields.value("activityId") == activityId)
            previous = &entry;
    }
    if (!previous && (owned >= 8 || activities.size() >= 64)) {
        refresh();
        return false;
    }
    Activity updated{owner, {{"appId", appId}, {"activityId", activityId}, {"title", title.toString().simplified()},
                             {"description", description.toString().simplified()}, {"icon", icon},
                             {"progress", progress}, {"details", lines}},
                     priority.toInt(), clock.elapsed() + ttl.toUInt() * 1000};
    if (previous) *previous = std::move(updated);
    else activities.append(std::move(updated));
    refresh();
    return true;
}

bool Mado::Close(const QString &appId, const QString &activityId) {
    if (!calledFromDBus()) return false;
    const auto owner = message().service();
    expire();
    const auto removed = activities.removeIf([&](const Activity &entry) {
        return entry.owner == owner && entry.fields.value("appId") == appId && entry.fields.value("activityId") == activityId;
    });
    refresh();
    return removed != 0;
}

QString Mado::Describe() const {
    return QString::fromUtf8(QJsonDocument::fromVariant(shown).toJson(QJsonDocument::Compact));
}

void Mado::setLocal(const QString &key, const QVariantMap &fields, int priority) {
    const QString owner = QStringLiteral(":local");
    auto same = [&](const Activity &entry) { return entry.owner == owner && entry.fields.value("activityId") == key; };
    if (fields.isEmpty()) {
        activities.removeIf(same);
        refresh();
        return;
    }
    auto entryFields = fields;
    entryFields.insert("appId", owner);
    entryFields.insert("activityId", key);
    if (!entryFields.contains("progress")) entryFields.insert("progress", -1.0);
    if (!entryFields.contains("details")) entryFields.insert("details", QStringList());
    Activity updated{owner, entryFields, priority, std::numeric_limits<qint64>::max()};
    for (auto &entry : activities)
        if (same(entry)) {
            entry = std::move(updated);
            refresh();
            return;
        }
    activities.append(std::move(updated));
    refresh();
}

void Mado::expire() {
    const auto now = clock.elapsed();
    activities.removeIf([now](const Activity &entry) { return entry.deadline <= now; });
}

void Mado::refresh() {
    const Activity *winner = nullptr;
    qint64 next = clock.elapsed() + 300000;
    // À priorité égale, le premier publié reste en tête, même après actualisation.
    for (const auto &entry : std::as_const(activities)) {
        if (!winner || entry.priority > winner->priority) winner = &entry;
        next = qMin(next, entry.deadline);
    }
    if (winner) expiry.start(int(qMax<qint64>(1, next - clock.elapsed())));
    else expiry.stop();
    const auto nextShown = winner ? winner->fields : QVariantMap();
    if (shown == nextShown) return;
    shown = nextShown;
    emit activityChanged();
}
