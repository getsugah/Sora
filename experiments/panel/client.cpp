#include <QGuiApplication>
#include <QWindow>
#include <QBackingStore>
#include <QPainter>
#include <QTimer>

class Client : public QWindow {
    int tick = 0;
    QTimer timer;
    bool second = false;
public:
    explicit Client(const QString &label) {
        if (label.isEmpty()) return;
        second = label == "B";
        setTitle("Sora " + label);
        connect(&timer, &QTimer::timeout, this, [this] { ++tick; paint(); });
        timer.start(second ? 120 : 80);
    }
private:
    QBackingStore buffer{this};
    void exposeEvent(QExposeEvent *) override { paint(); }
    void resizeEvent(QResizeEvent *) override { paint(); }
    void paint() {
        if (!isExposed()) return;
        buffer.resize(size());
        const QRect area(QPoint(), size());
        buffer.beginPaint(area);
        QPainter painter(buffer.paintDevice());
        painter.fillRect(area, QColor("#526F84"));
        if (timer.isActive()) {
            const QColor accent(second ? "#FFD3A6" : "#A2DEF5");
            const int unit = qMin(width(), height());
            painter.setRenderHint(QPainter::Antialiasing);
            painter.fillRect(area, QColor(second ? "#503B40" : "#203E56"));
            painter.setPen(accent);
            auto text = [&](const QRect &box, int px, const QString &value) {
                QFont font("Sans Serif");
                font.setPixelSize(px);
                painter.setFont(font);
                painter.drawText(box, Qt::AlignCenter, value);
            };
            text(QRect(0, 0, width(), height()/4), unit/18,
                 "WAYLAND   /   " + title().mid(5));
            const QRect ring((width()-unit/2)/2, (height()-unit/2)/2, unit/2, unit/2);
            painter.setPen(QPen(QColor(255,255,255,35), unit/40));
            painter.drawEllipse(ring);
            painter.setPen(QPen(accent, unit/40, Qt::SolidLine, Qt::RoundCap));
            painter.drawArc(ring, 90*16, -(tick%40)*144);
            text(area, unit/9, QString::number(tick));
            text(QRect(0, height()*3/4, width(), height()/4), unit/20,
                 QString("%1 × %2").arg(width()).arg(height()));
        }
        painter.end();
        buffer.endPaint();
        buffer.flush(area);
        qInfo() << "FRAME" << width() << height();
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    // Second argument : identifiant d'application (essais de Kioku : plusieurs applications).
    if (argc > 2) QGuiApplication::setDesktopFileName(QString::fromLocal8Bit(argv[2]));
    Client window(app.arguments().value(1));
    window.setFlags(Qt::Window | Qt::FramelessWindowHint);
    window.resize(400, 300);
    window.show();
    return app.exec();
}
