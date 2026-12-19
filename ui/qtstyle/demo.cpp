// Banc d'essai du style Qt Widgets de Sora : tous les contrôles courants, en clair et en sombre.
// --capture DOSSIER : enregistre widgets-sombre.png et widgets-clair.png puis quitte.
#include "sorastyle.h"
#include "../../experiments/common/soratokens.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QTabBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QTimer>
#include <QToolButton>
#include <QPainter>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle(new SoraStyle);
    QFont font(SoraTokens::fontFamily);
    font.setPixelSize(SoraTokens::fontBody);
    app.setFont(font);

    QWidget window;
    window.setWindowTitle("Sora · Qt Widgets");
    auto *grid = new QGridLayout(&window);
    grid->setContentsMargins(20, 20, 20, 20);
    grid->setSpacing(12);
    auto *tabs = new QTabBar;
    tabs->setDocumentMode(true);
    tabs->setExpanding(false);
    for (const char *t : {"Aperçu", "Fichiers", "Réglages"}) tabs->addTab(t);
    grid->addWidget(tabs, 0, 0, 1, 3);

    auto *primary = new QPushButton("Valider");
    primary->setDefault(true);
    auto *disabled = new QPushButton("Désactivé");
    disabled->setEnabled(false);
    auto *tool = new QToolButton;
    tool->setText("Outil");
    tool->setAutoRaise(true);
    auto *row = new QHBoxLayout;
    for (QWidget *w : std::initializer_list<QWidget *>{primary, new QPushButton("Annuler"), disabled, tool}) row->addWidget(w);
    row->addStretch();
    grid->addLayout(row, 1, 0, 1, 3);

    auto *checks = new QHBoxLayout;
    auto *c1 = new QCheckBox("Cochée"); c1->setChecked(true);
    auto *c2 = new QCheckBox("Partielle"); c2->setTristate(true); c2->setCheckState(Qt::PartiallyChecked);
    auto *r1 = new QRadioButton("Un"); r1->setChecked(true);
    for (QWidget *w : std::initializer_list<QWidget *>{c1, c2, new QCheckBox("Vide"), r1, new QRadioButton("Deux")}) checks->addWidget(w);
    checks->addStretch();
    grid->addLayout(checks, 2, 0, 1, 3);

    auto *edit = new QLineEdit; edit->setPlaceholderText("Nom du fichier");
    auto *combo = new QComboBox; combo->addItems({"Français", "English"});
    auto *editable = new QComboBox; editable->setEditable(true); editable->addItems({"100 %", "150 %"});
    auto *spin = new QSpinBox; spin->setValue(42);
    grid->addWidget(edit, 3, 0);
    grid->addWidget(combo, 3, 1);
    grid->addWidget(editable, 3, 2);
    auto *slider = new QSlider(Qt::Horizontal); slider->setValue(40);
    auto *progress = new QProgressBar; progress->setValue(65); progress->setTextVisible(false);
    grid->addWidget(spin, 4, 0);
    grid->addWidget(slider, 4, 1);
    grid->addWidget(progress, 4, 2);

    auto *list = new QListWidget;
    for (int i = 1; i <= 30; ++i) list->addItem(QString("Élément %1").arg(i));
    list->setCurrentRow(2);
    auto *table = new QTableWidget(12, 3);
    table->setHorizontalHeaderLabels({"Nom", "Taille", "Type"});
    table->verticalHeader()->hide();
    for (int r = 0; r < 12; ++r) table->setItem(r, 0, new QTableWidgetItem(QString("fichier-%1.txt").arg(r)));
    table->selectRow(1);
    grid->addWidget(list, 5, 0);
    grid->addWidget(table, 5, 1, 1, 2);

    auto *menu = new QMenu(&window);
    menu->addAction("Ouvrir")->setShortcut(QKeySequence("Ctrl+O"));
    menu->addAction("Renommer")->setShortcut(QKeySequence("F2"));
    menu->addSeparator();
    auto *hidden = menu->addAction("Afficher les fichiers cachés"); hidden->setCheckable(true); hidden->setChecked(true);
    menu->addMenu("Envoyer vers")->addAction("Clé USB");
    menu->addAction("Indisponible")->setEnabled(false);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    grid->addWidget(buttons, 6, 0, 1, 3);

    const QStringList args = app.arguments();
    const int at = args.indexOf("--capture");
    window.resize(820, 620);
    if (at < 0) {
        app.setPalette(SoraTokens::qtPalette(true));
        window.show();
        return app.exec();
    }
    const QString dir = args.value(at + 1, ".");
    QDir().mkpath(dir);
    window.show();
    int step = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        // 0 : sombre, 1 : capture sombre + menu, 2 : clair, 3 : capture clair + menu, 4 : fin
        if (step == 0 || step == 2) {
            app.setPalette(SoraTokens::qtPalette(step == 0));
            menu->popup(window.mapToGlobal(QPoint(420, 120)));
        } else if (step == 1 || step == 3) {
            QPixmap shot = window.grab();
            QPainter p(&shot);
            p.drawPixmap(420, 120, menu->grab());
            p.end();
            if (!shot.save(QString("%1/widgets-%2.png").arg(dir, step == 1 ? "sombre" : "clair"))) { app.exit(2); return; }
            menu->hide();
        } else { app.quit(); return; }
        ++step;
    });
    clock.start(300);
    return app.exec();
}
