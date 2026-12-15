// « Envoyer avec Hashi » : Hako lit le menu de service que Hashi génère pour
// Dolphin (hashi menus on), mis à jour par Hashi à chaque changement de
// confiance. Hashi reste la seule source de vérité sur les ordinateurs.
#pragma once
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace SendTo {
// Entrées { label, exec } ; vide si Hashi n'a pas activé ses menus.
QVariantList entries();
// Lance la commande de l'entrée avec les fichiers (%F, %f) ; renvoie une erreur ou vide.
QString run(const QString &exec, const QStringList &paths);
// Découpe une ligne Exec= selon la spécification Desktop Entry (guillemets, échappements).
QStringList split(const QString &exec);
}
