// Hoshi : calculs et conversions d'unités, sans moteur JavaScript (la saisie n'est jamais exécutée).
// Calcul : + - * / ^, parenthèses, virgule ou point décimal, sqrt, pi, e, ×, ÷.
// Conversion : « 10 km en mi », « 30 °C en F », « 2 Go en Mio », « 90 min en h ».
#pragma once
#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QString>
#include <cmath>
#include <optional>

namespace hoshi {

inline QString number(double value) {
    if (std::abs(value) < 1e-12) value = 0;
    QLocale fr(QLocale::French);
    fr.setNumberOptions(QLocale::OmitGroupSeparator);
    return fr.toString(value, 'g', 12);
}

class Calculator {
public:
    // Valeur si la saisie est un calcul complet avec au moins un opérateur ou une fonction.
    static std::optional<double> evaluate(QString text) {
        text = text.trimmed().toLower();
        text.replace(QChar(0x00d7), '*').replace(QChar(0x00f7), '/').replace(QChar(0x2212), '-');
        if (text.startsWith('=')) text.remove(0, 1);
        static const QRegularExpression allowed(R"(^[0-9\s.,+\-*/^()a-z]+$)");
        static const QRegularExpression op(R"([+\-*/^(]|sqrt|pi)");
        if (text.isEmpty() || !allowed.match(text).hasMatch() || !op.match(text).hasMatch()) return {};
        Calculator c(text);
        auto v = c.sum();
        c.space();
        if (!v || c.pos != c.s.size() || !std::isfinite(*v)) return {};
        // Un nombre seul (« -3 ») n'est pas un calcul.
        static const QRegularExpression plain(R"(^\s*-?\s*[0-9.,]+\s*$)");
        if (plain.match(text).hasMatch()) return {};
        return v;
    }
private:
    explicit Calculator(const QString &text) : s(text) {}
    QString s;
    int pos = 0;
    int depth = 0;
    void space() { while (pos < s.size() && s[pos].isSpace()) ++pos; }
    bool eat(QChar c) { space(); if (pos < s.size() && s[pos] == c) { ++pos; return true; } return false; }
    std::optional<double> sum() {
        auto v = product();
        while (v) {
            if (eat('+')) { auto r = product(); if (!r) return {}; *v += *r; }
            else if (eat('-')) { auto r = product(); if (!r) return {}; *v -= *r; }
            else break;
        }
        return v;
    }
    std::optional<double> product() {
        auto v = power();
        while (v) {
            if (eat('*')) { auto r = power(); if (!r) return {}; *v *= *r; }
            else if (eat('/')) { auto r = power(); if (!r || *r == 0) return {}; *v /= *r; }
            else break;
        }
        return v;
    }
    std::optional<double> power() {
        auto v = unary();
        if (v && eat('^')) { auto r = power(); if (!r) return {}; return std::pow(*v, *r); }
        return v;
    }
    std::optional<double> unary() {
        if (eat('-')) { auto v = unary(); if (!v) return {}; return -*v; }
        if (eat('+')) return unary();
        return atom();
    }
    std::optional<double> atom() {
        space();
        if (++depth > 64) return {};
        struct Leave { int &d; ~Leave() { --d; } } leave{depth};
        if (eat('(')) { auto v = sum(); if (!v || !eat(')')) return {}; return v; }
        if (s.mid(pos, 4) == "sqrt") {
            pos += 4;
            if (!eat('(')) return {};
            auto v = sum();
            if (!v || *v < 0 || !eat(')')) return {};
            return std::sqrt(*v);
        }
        if (s.mid(pos, 2) == "pi") { pos += 2; return M_PI; }
        if (pos < s.size() && s[pos] == 'e' && (pos + 1 == s.size() || !s[pos + 1].isLetter())) { ++pos; return M_E; }
        int start = pos;
        while (pos < s.size() && (s[pos].isDigit() || s[pos] == '.' || s[pos] == ',')) ++pos;
        if (start == pos) return {};
        QString digits = s.mid(start, pos - start);
        digits.replace(',', '.');
        if (digits.count('.') > 1) return {};
        bool ok = false;
        const double v = digits.toDouble(&ok);
        return ok ? std::optional<double>(v) : std::nullopt;
    }
};

class Units {
public:
    struct Result { double value; QString from; QString to; QString text; };
    static std::optional<Result> convert(const QString &input) {
        static const QRegularExpression form(
            R"(^\s*(-?[0-9]+(?:[.,][0-9]+)?)\s*(.+?)\s+(?:en|in|to|vers|->|→|=)\s+(.+?)\s*$)",
            QRegularExpression::CaseInsensitiveOption);
        const auto m = form.match(input);
        if (!m.hasMatch()) return {};
        const double amount = QString(m.captured(1)).replace(',', '.').toDouble();
        const auto a = unit(m.captured(2)), b = unit(m.captured(3));
        if (!a || !b || a->kind != b->kind) return {};
        double value;
        if (a->kind == "temperature") {
            double kelvin = a->name == "°C" ? amount + 273.15 : a->name == "°F" ? (amount - 32) * 5 / 9 + 273.15 : amount;
            value = b->name == "°C" ? kelvin - 273.15 : b->name == "°F" ? (kelvin - 273.15) * 9 / 5 + 32 : kelvin;
        } else value = amount * a->factor / b->factor;
        return Result{value, a->name, b->name, number(amount) + " " + a->name + " = " + number(value) + " " + b->name};
    }
private:
    struct Unit { QString kind; QString name; double factor; };
    static std::optional<Unit> unit(QString text) {
        text = text.trimmed().toLower();
        text.remove(QChar(0x00b0));  // °
        text.replace(QStringLiteral("³"), "3");
        static const QHash<QString, Unit> table = [] {
            QHash<QString, Unit> t;
            auto add = [&t](const QString &kind, const QString &name, double factor, const QStringList &aliases) {
                for (const auto &a : aliases) t.insert(a, Unit{kind, name, factor});
            };
            add("length", "mm", 1e-3, {"mm", "millimètre", "millimètres", "millimetre", "millimetres"});
            add("length", "cm", 1e-2, {"cm", "centimètre", "centimètres", "centimetre", "centimetres"});
            add("length", "m", 1, {"m", "mètre", "mètres", "metre", "metres", "meter", "meters"});
            add("length", "km", 1e3, {"km", "kilomètre", "kilomètres", "kilometre", "kilometres"});
            add("length", "po", 0.0254, {"in", "po", "pouce", "pouces", "inch", "inches", "\""});
            add("length", "pi", 0.3048, {"ft", "pied", "pieds", "feet", "foot"});
            add("length", "yd", 0.9144, {"yd", "yard", "yards"});
            add("length", "mi", 1609.344, {"mi", "mile", "miles"});
            add("mass", "mg", 1e-6, {"mg", "milligramme", "milligrammes"});
            add("mass", "g", 1e-3, {"g", "gramme", "grammes"});
            add("mass", "kg", 1, {"kg", "kilo", "kilos", "kilogramme", "kilogrammes"});
            add("mass", "t", 1e3, {"t", "tonne", "tonnes"});
            add("mass", "lb", 0.45359237, {"lb", "lbs", "livre", "livres", "pound", "pounds"});
            add("mass", "oz", 0.028349523125, {"oz", "once", "onces", "ounce", "ounces"});
            add("volume", "ml", 1e-3, {"ml", "millilitre", "millilitres"});
            add("volume", "cl", 1e-2, {"cl", "centilitre", "centilitres"});
            add("volume", "l", 1, {"l", "litre", "litres", "liter", "liters"});
            add("volume", "m³", 1e3, {"m3"});
            add("volume", "gal", 3.785411784, {"gal", "gallon", "gallons"});
            add("data", "o", 1, {"o", "octet", "octets", "b", "byte", "bytes"});
            add("data", "Ko", 1e3, {"ko", "kb"});
            add("data", "Mo", 1e6, {"mo", "mb"});
            add("data", "Go", 1e9, {"go", "gb"});
            add("data", "To", 1e12, {"to", "tb"});
            add("data", "Kio", 1024., {"kio", "kib"});
            add("data", "Mio", 1048576., {"mio", "mib"});
            add("data", "Gio", 1073741824., {"gio", "gib"});
            add("data", "Tio", 1099511627776., {"tio", "tib"});
            add("time", "ms", 1e-3, {"ms", "milliseconde", "millisecondes"});
            add("time", "s", 1, {"s", "sec", "seconde", "secondes"});
            add("time", "min", 60, {"min", "minute", "minutes"});
            add("time", "h", 3600, {"h", "heure", "heures"});
            add("time", "j", 86400, {"j", "jour", "jours", "day", "days"});
            add("time", "semaines", 604800, {"semaine", "semaines", "week", "weeks"});
            add("speed", "km/h", 1 / 3.6, {"km/h", "kmh"});
            add("speed", "m/s", 1, {"m/s"});
            add("speed", "mph", 0.44704, {"mph"});
            add("speed", "nœuds", 0.514444, {"nœud", "nœuds", "noeud", "noeuds", "kn", "kt"});
            add("temperature", "°C", 1, {"c", "celsius"});
            add("temperature", "°F", 1, {"f", "fahrenheit"});
            add("temperature", "K", 1, {"k", "kelvin", "kelvins"});
            return t;
        }();
        const auto it = table.find(text);
        if (it == table.end()) return {};
        return *it;
    }
};

}  // namespace hoshi
