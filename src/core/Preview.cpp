#include "core/Preview.h"

#include <QCoreApplication>
#include <QHash>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSet>
#include <QStringConverter>
#include <QStringDecoder>

namespace s3fm::preview {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::Preview)
};

QString suffixOf(const QString& fileName)
{
    const qsizetype dot = fileName.lastIndexOf(u'.');
    return dot < 0 ? QString() : fileName.mid(dot + 1).toLower();
}

QString baseType(const QString& contentType)
{
    return contentType.section(u';', 0, 0).trimmed().toLower();
}

bool startsLikeJson(const QByteArray& head)
{
    for (char c : head) {
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t')
            continue;
        return c == '{' || c == '[';
    }
    return false;
}

std::optional<QStringConverter::Encoding> bomEncoding(const QByteArray& data)
{
    if (data.startsWith("\xEF\xBB\xBF"))
        return QStringConverter::Utf8;
    if (data.startsWith(QByteArray("\xFF\xFE\x00\x00", 4)))
        return QStringConverter::Utf32LE;
    if (data.startsWith(QByteArray("\x00\x00\xFE\xFF", 4)))
        return QStringConverter::Utf32BE;
    if (data.startsWith("\xFF\xFE"))
        return QStringConverter::Utf16LE;
    if (data.startsWith("\xFE\xFF"))
        return QStringConverter::Utf16BE;
    return std::nullopt;
}

// Length of `data` without an incomplete UTF-8 sequence at its end.
qsizetype completeUtf8(const QByteArray& data)
{
    qsizetype i = data.size();
    for (int back = 0; back < 4 && i > 0; ++back) {
        const auto c = static_cast<unsigned char>(data.at(i - 1));
        if ((c & 0xC0U) != 0x80U) { // lead byte or ASCII
            const int need = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
            return back + 1 >= need ? data.size() : i - 1;
        }
        --i;
    }
    return data.size();
}

// Re-indents valid JSON text without parsing values: keys keep their order and numbers
// their exact digits (QJsonDocument sorts keys and turns numbers into doubles).
QString reindentJson(const QByteArray& json)
{
    QByteArray out;
    out.reserve(json.size() * 2);
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    auto newline = [&] {
        out += '\n';
        out += QByteArray(qsizetype(depth) * 4, ' ');
    };
    auto nextSignificant = [&](qsizetype from) -> char {
        for (qsizetype j = from; j < json.size(); ++j) {
            const char c = json.at(j);
            if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
                return c;
        }
        return 0;
    };
    for (qsizetype i = 0; i < json.size(); ++i) {
        const char c = json.at(i);
        if (inString) {
            out += c;
            if (escaped)
                escaped = false;
            else if (c == '\\')
                escaped = true;
            else if (c == '"')
                inString = false;
            continue;
        }
        switch (c) {
        case '"':
            inString = true;
            out += c;
            break;
        case '{':
        case '[': {
            out += c;
            const char close = c == '{' ? '}' : ']';
            if (nextSignificant(i + 1) == close) { // empty: {} or []
                out += close;
                while (json.at(++i) != close) {
                }
            } else {
                ++depth;
                newline();
            }
            break;
        }
        case '}':
        case ']':
            --depth;
            newline();
            out += c;
            break;
        case ',':
            out += c;
            newline();
            break;
        case ':':
            out += ": ";
            break;
        case ' ':
        case '\t':
        case '\n':
        case '\r':
            break;
        default:
            out += c;
            break;
        }
    }
    out += '\n';
    return QString::fromUtf8(out);
}

} // namespace

bool isImage(const QString& fileName, const QString& contentType)
{
    static const QSet<QByteArray> formats = [] {
        QSet<QByteArray> out;
        for (const QByteArray& f : QImageReader::supportedImageFormats())
            out.insert(f.toLower());
        out.insert("jpeg");
        return out;
    }();
    static const QSet<QByteArray> mimeTypes = [] {
        QSet<QByteArray> out;
        for (const QByteArray& m : QImageReader::supportedMimeTypes())
            out.insert(m.toLower());
        return out;
    }();
    // Either is enough: uploads often carry a generic or wrong Content-Type, and a file that
    // does not decode is shown as hex anyway.
    return mimeTypes.contains(baseType(contentType).toLatin1()) ||
           formats.contains(suffixOf(fileName).toLatin1());
}

Kind detect(const QString& fileName, const QString& contentType, const QByteArray& head)
{
    if (isImage(fileName, contentType))
        return Kind::Image;
    const QString suffix = suffixOf(fileName);
    const QString type = baseType(contentType);
    static const QSet<QString> jsonSuffixes = {QStringLiteral("json"), QStringLiteral("jsonl"),
                                               QStringLiteral("ndjson"), QStringLiteral("geojson"),
                                               QStringLiteral("har")};
    static const QSet<QString> csvSuffixes = {QStringLiteral("csv"), QStringLiteral("tsv"),
                                              QStringLiteral("tab")};
    const bool text = looksLikeText(head);
    if (!text && !head.isEmpty())
        return Kind::Binary;
    if (jsonSuffixes.contains(suffix) || type == u"application/json" || type.endsWith(u"+json") ||
        type == u"application/x-ndjson")
        return Kind::Json;
    if (csvSuffixes.contains(suffix) || type == u"text/csv" || type == u"text/tab-separated-values")
        return Kind::Csv;
    if (suffix.isEmpty() && startsLikeJson(head))
        return Kind::Json;
    return Kind::Text;
}

bool looksLikeText(const QByteArray& head)
{
    if (head.isEmpty())
        return true;
    if (const auto bom = bomEncoding(head); bom && *bom != QStringConverter::Utf8)
        return true; // UTF-16/32 text has zero bytes
    if (head.contains('\0'))
        return false;
    // Valid UTF-8 (or plain ASCII) without too many control characters.
    QStringDecoder decoder(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    (void)decoder(head.left(completeUtf8(head)));
    if (decoder.hasError()) {
        // Latin-1 text is still text when it has hardly any control characters.
        int high = 0;
        for (char c : head)
            high += static_cast<unsigned char>(c) >= 0x80 ? 1 : 0;
        if (high > head.size() / 10)
            return false;
    }
    int control = 0;
    for (char c : head) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 && c != '\n' && c != '\r' && c != '\t' && c != '\f' && c != '\x1b')
            ++control;
    }
    return control <= head.size() / 100;
}

QString decodeText(const QByteArray& data, bool truncated)
{
    if (const auto bom = bomEncoding(data)) {
        QStringDecoder decoder(*bom); // skips the byte order mark
        return decoder(data);
    }
    const QByteArray body = truncated ? data.left(completeUtf8(data)) : data;
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    QString text = utf8(body);
    if (!utf8.hasError())
        return text;
    return QString::fromLatin1(data);
}

QString hexDump(const QByteArray& data, qint64 baseOffset)
{
    QString out;
    out.reserve(data.size() * 4 + 16);
    for (qsizetype offset = 0; offset < data.size(); offset += 16) {
        out += QStringLiteral("%1  ").arg(baseOffset + offset, 8, 16, QLatin1Char('0'));
        QString ascii;
        for (int i = 0; i < 16; ++i) {
            if (offset + i < data.size()) {
                const auto b = static_cast<unsigned char>(data.at(offset + i));
                out += QStringLiteral("%1 ").arg(b, 2, 16, QLatin1Char('0'));
                ascii += (b >= 0x20 && b < 0x7f) ? QChar(b) : QChar(u'.');
            } else {
                out += QStringLiteral("   ");
            }
            if (i == 7)
                out += u' ';
        }
        out += u' ' + ascii + u'\n';
    }
    return out;
}

std::optional<QString> prettyJson(const QByteArray& data, QString* error)
{
    QByteArray body = data;
    if (body.startsWith("\xEF\xBB\xBF"))
        body.remove(0, 3);
    QJsonParseError parseError;
    (void)QJsonDocument::fromJson(body, &parseError); // validation only
    if (parseError.error == QJsonParseError::NoError)
        return reindentJson(body);

    // JSON Lines: every non-empty line is a document.
    const QList<QByteArray> lines = body.split('\n');
    QString out;
    int documents = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QByteArray line = lines[i].trimmed();
        if (line.isEmpty())
            continue;
        QJsonParseError lineError;
        (void)QJsonDocument::fromJson(line, &lineError);
        if (lineError.error != QJsonParseError::NoError) {
            documents = 0;
            break;
        }
        out += reindentJson(line);
        ++documents;
    }
    if (documents > 1)
        return out;
    if (error) {
        // Line and column of the failure (QJsonParseError only gives an offset).
        const QByteArray before = body.left(parseError.offset);
        const qsizetype line = before.count('\n') + 1;
        const qsizetype column = parseError.offset - (before.lastIndexOf('\n') + 1) + 1;
        *error = Tr::tr("%1 at line %2, column %3").arg(parseError.errorString()).arg(line).arg(column);
    }
    return std::nullopt;
}

QChar sniffDelimiter(const QString& fileName, const QString& text)
{
    const QString suffix = suffixOf(fileName);
    if (suffix == u"tsv" || suffix == u"tab")
        return u'\t';
    const QList<QChar> candidates = {u',', u';', u'\t', u'|'};
    QHash<QChar, int> counts;
    int lines = 0;
    bool quoted = false;
    for (QChar c : text) {
        if (c == u'"') {
            quoted = !quoted;
        } else if (!quoted && c == u'\n') {
            if (++lines >= 20)
                break;
        } else if (!quoted && candidates.contains(c)) {
            ++counts[c];
        }
    }
    QChar best = u',';
    int bestCount = 0;
    for (QChar c : candidates) {
        if (counts.value(c) > bestCount) {
            best = c;
            bestCount = counts.value(c);
        }
    }
    return best;
}

CsvTable parseCsv(const QString& text, QChar delimiter, bool cut, int maxRows)
{
    CsvTable table;
    QList<QStringList> rows;
    QStringList row;
    QString field;
    bool quoted = false;
    bool rowStarted = false;
    auto endField = [&] {
        row.push_back(field);
        field.clear();
    };
    auto endRow = [&] {
        endField();
        rows.push_back(row);
        row.clear();
        rowStarted = false;
    };
    const qsizetype n = text.size();
    for (qsizetype i = 0; i < n; ++i) {
        const QChar c = text.at(i);
        if (quoted) {
            if (c == u'"') {
                if (i + 1 < n && text.at(i + 1) == u'"') {
                    field += u'"';
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                field += c;
            }
            continue;
        }
        if (c == u'"' && field.isEmpty()) {
            quoted = true;
            rowStarted = true;
        } else if (c == delimiter) {
            endField();
            rowStarted = true;
        } else if (c == u'\n' || c == u'\r') {
            if (c == u'\r' && i + 1 < n && text.at(i + 1) == u'\n')
                ++i;
            endRow();
            if (rows.size() > qsizetype(maxRows) + 1) // header + maxRows + one to know there is more
                break;
        } else {
            field += c;
            rowStarted = true;
        }
    }
    const bool hitLimit = rows.size() > qsizetype(maxRows) + 1;
    if (!hitLimit && (rowStarted || !field.isEmpty() || !row.isEmpty())) {
        if (cut)
            table.truncated = true; // the last row may be incomplete: leave it out
        else
            endRow();
    }
    // A trailing empty line is no row.
    while (!rows.isEmpty() && rows.last().size() == 1 && rows.last().first().isEmpty())
        rows.removeLast();
    if (rows.isEmpty())
        return table;
    table.header = rows.takeFirst();
    if (rows.size() > maxRows) {
        rows.resize(maxRows);
        table.truncated = true;
    }
    table.truncated = table.truncated || hitLimit;
    table.columns = int(table.header.size());
    for (const QStringList& r : std::as_const(rows))
        table.columns = qMax(table.columns, int(r.size()));
    table.rows = std::move(rows);
    return table;
}

} // namespace s3fm::preview
