// Essais de Hoshi : calculs et conversions (ctest).
#include "hoshicalc.h"
#include <cstdio>

static int failures = 0;
static void expect(bool ok, const char *what) {
    if (!ok) { std::fprintf(stderr, "ÉCHEC : %s\n", what); ++failures; }
}
static bool near(std::optional<double> v, double want) { return v && std::abs(*v - want) < 1e-9 * std::max(1.0, std::abs(want)); }

int main() {
    using hoshi::Calculator, hoshi::Units;
    expect(near(Calculator::evaluate("2+3*4"), 14), "priorité");
    expect(near(Calculator::evaluate("(2+3)*4"), 20), "parenthèses");
    expect(near(Calculator::evaluate("2^10"), 1024), "puissance");
    expect(near(Calculator::evaluate("2^3^2"), 512), "puissance à droite");
    expect(near(Calculator::evaluate("3,5 × 2"), 7), "virgule et ×");
    expect(near(Calculator::evaluate("10 ÷ 4"), 2.5), "÷");
    expect(near(Calculator::evaluate("-3 + 1"), -2), "moins unaire");
    expect(near(Calculator::evaluate("sqrt(16) + pi"), 4 + M_PI), "sqrt et pi");
    expect(near(Calculator::evaluate("= 7/2"), 3.5), "signe égal");
    expect(!Calculator::evaluate("1/0"), "division par zéro");
    expect(!Calculator::evaluate("42"), "nombre seul");
    expect(!Calculator::evaluate("-3"), "nombre négatif seul");
    expect(!Calculator::evaluate("firefox"), "mot");
    expect(!Calculator::evaluate("2+"), "incomplet");
    expect(!Calculator::evaluate("system(1)"), "fonction inconnue");
    expect(!Calculator::evaluate(QString(200, '(') + "1" + QString(200, ')')), "profondeur bornée");
    expect(hoshi::number(2.5) == "2,5", "affichage français");
    expect(hoshi::number(1234567) == "1234567", "sans séparateur");

    auto km = Units::convert("10 km en mi");
    expect(km && std::abs(km->value - 6.21371192237) < 1e-6, "km → mi");
    expect(km && km->text == "10 km = 6,21371192237 mi", "texte de conversion");
    auto c = Units::convert("30 °C en F");
    expect(c && std::abs(c->value - 86) < 1e-9, "°C → °F");
    auto k = Units::convert("0 c en kelvin");
    expect(k && std::abs(k->value - 273.15) < 1e-9, "°C → K");
    auto go = Units::convert("2 Go en Mio");
    expect(go && std::abs(go->value - 1907.34863281) < 1e-6, "Go → Mio");
    auto to = Units::convert("1 to en go");
    expect(to && std::abs(to->value - 1000) < 1e-9, "to comme unité");
    auto h = Units::convert("90 min en h");
    expect(h && std::abs(h->value - 1.5) < 1e-9, "min → h");
    auto lb = Units::convert("1,5 kg to lb");
    expect(lb && std::abs(lb->value - 3.30693393277) < 1e-6, "kg → lb, virgule");
    expect(!Units::convert("10 km en kg"), "dimensions différentes");
    expect(!Units::convert("10 chats en chiens"), "unités inconnues");
    std::printf("%d échec(s)\n", failures);
    return failures ? 1 : 0;
}
