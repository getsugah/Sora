#pragma once
// Fude : lecture et écriture des fichiers texte, sans interface.
// Encodage : BOM UTF-8/UTF-16, sinon UTF-8 strict, sinon Windows-1252 (cas courant des
// anciens fichiers français). Fins de ligne : LF ou CRLF selon la majorité, conservées
// à l'enregistrement. Le texte édité utilise toujours « \n ».
#include <QByteArray>
#include <QString>
#include <QStringConverter>

namespace TextIO {

struct Loaded {
    QString text;
    QByteArray encoding = "UTF-8";
    bool bom = false;
    QString eol = "\n";
    bool binary = false;
};

inline bool looksBinary(const QByteArray &data) {
    return data.left(8192).contains('\0');
}

inline QString normalize(QString text, QString *eol) {
    const qsizetype crlf = text.count(QLatin1String("\r\n"));
    const qsizetype lf = text.count(QLatin1Char('\n')) - crlf;
    if (eol) *eol = crlf > lf ? QStringLiteral("\r\n") : QStringLiteral("\n");
    if (crlf) text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    return text;
}

// Décodage avec un encodage imposé (« Rouvrir en ») ; encodage vide = détection.
inline Loaded decode(const QByteArray &data, const QByteArray &forced = {}) {
    Loaded out;
    QByteArray body = data;
    if (forced.isEmpty()) {
        if (data.startsWith("\xEF\xBB\xBF")) {
            out.bom = true;
            body = data.mid(3);
        } else if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
            out.bom = true;
            out.encoding = data.startsWith("\xFF\xFE") ? "UTF-16LE" : "UTF-16BE";
            body = data.mid(2);
        } else if (looksBinary(data)) {
            out.binary = true;
            return out;
        }
        if (out.encoding == "UTF-8") {
            QStringDecoder utf8(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
            QString text = utf8(body);
            if (!utf8.hasError()) {
                out.text = normalize(text, &out.eol);
                return out;
            }
            out.encoding = "windows-1252";
            out.bom = false;
            body = data;
        }
    } else {
        out.encoding = forced;
    }
    QStringDecoder decoder(out.encoding.constData(), QStringConverter::Flag::Stateless);
    if (!decoder.isValid()) {
        out.encoding = "ISO-8859-1";
        decoder = QStringDecoder(QStringConverter::Latin1, QStringConverter::Flag::Stateless);
    }
    out.text = normalize(decoder(body), &out.eol);
    return out;
}

// lossless = false si des caractères n'existent pas dans l'encodage choisi.
inline QByteArray encode(QString text, const QByteArray &encoding, bool bom, const QString &eol, bool *lossless = nullptr) {
    if (eol != QLatin1String("\n")) text.replace(QLatin1Char('\n'), eol);
    QStringEncoder encoder(encoding.constData(), QStringConverter::Flag::Stateless);
    if (!encoder.isValid()) encoder = QStringEncoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    // BOM écrit à la main : Flag::WriteBom n'a pas d'effet avec Flag::Stateless.
    QByteArray data;
    if (bom) {
        const QByteArray name = QByteArray(encoder.name()).toUpper();
        data = name == "UTF-16LE" ? QByteArray("\xFF\xFE") : name == "UTF-16BE" ? QByteArray("\xFE\xFF")
             : name == "UTF-8" ? QByteArray("\xEF\xBB\xBF") : QByteArray();
    }
    data += encoder(text);
    if (lossless) *lossless = !encoder.hasError();
    return data;
}

// Nom lisible de l'encodage pour la barre d'état et les menus.
inline QString label(const QByteArray &encoding) {
    const QByteArray e = encoding.toLower();
    if (e == "windows-1252") return QStringLiteral("Windows-1252");
    if (e == "iso-8859-15") return QStringLiteral("ISO-8859-15");
    if (e == "iso-8859-1") return QStringLiteral("ISO-8859-1");
    return QString::fromLatin1(encoding).toUpper();
}

}
