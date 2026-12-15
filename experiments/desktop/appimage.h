// AppImage : lancement et intégration au menu des applications.
// La fiche .desktop et l'icône sont lues dans l'archive SquashFS embarquée
// (unsquashfs), sans exécuter le programme.
#pragma once
#include <QString>

namespace AppImage {
// Vrai pour un AppImage de type 2 (ELF marqué « AI\x02 »).
bool detect(const QString &path);
// Lance le fichier ; le rend exécutable d'abord si allow est vrai.
QString run(const QString &path, bool allow);
// Range une copie dans ~/Applications et installe sa fiche pour l'utilisateur.
// Une version plus ancienne de la même application est remplacée.
// Renvoie une erreur, ou vide ; name reçoit le nom de l'application.
QString integrate(const QString &path, QString *name);
}
