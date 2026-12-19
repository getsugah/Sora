#!/usr/bin/env python3
"""Refuse les couleurs écrites en dur dans le QML de Sora : elles passent par les jetons
(ui/tokens/sora.json → Theme). Exception : une ligne marquée « // fixe : raison »
(couleur posée sur une photo, illustration, interface toujours sombre…)."""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parents[2]
literal = re.compile(r'"(#[0-9a-fA-F]{3,8}|white|black)"')
dirs = [root / "experiments", root / "ui"]
skip = {
    root / "ui/Sora/UI/Theme.qml",                   # généré depuis les jetons
    root / "experiments/panel/Panel.qml",            # sonde de la phase 0 (essais), hors paquet
}
skipdirs = [root / "experiments/desktop/legacy-settings"]   # archives, hors lancement
# Encore à passer sur les jetons (signalés sans faire échouer le test) : retirer d'ici une fois faits.
pending = {
    root / "experiments/greeter/Greeter.qml",
    root / "experiments/overview/contents/ui/main.qml",
}
errors, todo = [], {}
for d in dirs:
    for f in sorted(d.rglob("*.qml")):
        if f in skip or any(p in f.parents for p in skipdirs):
            continue
        for n, line in enumerate(f.read_text(encoding="utf-8").splitlines(), 1):
            if literal.search(line) and "// fixe" not in line:
                if f in pending:
                    todo[f] = todo.get(f, 0) + 1
                    continue
                errors.append(f"{f.relative_to(root)}:{n}: {line.strip()[:120]}")
for f, n in todo.items():
    print(f"à migrer : {f.relative_to(root)} ({n} couleurs en dur)")
if errors:
    print("Couleurs en dur (utiliser un jeton, ou marquer « // fixe : raison ») :")
    print("\n".join(errors))
    sys.exit(1)
print("aucune couleur en dur non justifiée")
