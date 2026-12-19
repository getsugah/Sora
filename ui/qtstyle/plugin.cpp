// Greffon de style Qt : rend « Sora » disponible à toute application Qt Widgets
// (qt6ct : style=Sora ; ou QT_STYLE_OVERRIDE=Sora).
#include "sorastyle.h"
#include <QStylePlugin>

class SoraStylePlugin : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "sora.json")
public:
    QStyle *create(const QString &key) override {
        return key.compare(QLatin1String("Sora"), Qt::CaseInsensitive) == 0 ? new SoraStyle : nullptr;
    }
};

#include "plugin.moc"
