#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// Content helpers for the quick view (task 10.4) and the internal viewer: what a file
// looks like, text decoding, hex dumps, pretty JSON and CSV tables. Pure functions.
namespace s3fm::preview {

enum class Kind : quint8
{
    Text,
    Json,
    Csv,
    Image,
    Binary,
};

// Guess from the file name, the Content-Type (may be empty) and the first bytes.
Kind detect(const QString& fileName, const QString& contentType, const QByteArray& head);
// Image formats Qt can decode, by file name extension or Content-Type (either).
bool isImage(const QString& fileName, const QString& contentType);

// Valid UTF-8 (or UTF-16/32 with a byte order mark) without many control characters.
bool looksLikeText(const QByteArray& head);
// Decodes text: a byte order mark picks UTF-8/16/32, otherwise UTF-8, or Latin-1 when the
// data is not valid UTF-8. `truncated`: the data was cut, so an incomplete multi-byte
// character at its end is dropped instead of shown as a replacement character.
QString decodeText(const QByteArray& data, bool truncated);

// Classic 16-bytes-per-line hex dump; offsets start at `baseOffset`.
QString hexDump(const QByteArray& data, qint64 baseOffset = 0);

// Indented JSON, keys in their original order and numbers as written. JSON Lines (one document per line) come
// out as one indented document after the other. nullopt when the data does not parse; `error` says why.
std::optional<QString> prettyJson(const QByteArray& data, QString* error = nullptr);

struct CsvTable
{
    QStringList header;
    QList<QStringList> rows;
    int columns = 0;
    bool truncated = false; // the row limit was hit or the data was cut mid-row
};

// Field separator: tab for .tsv/.tab, otherwise the most frequent of , ; \t | in the first
// lines (outside quotes), ',' when nothing stands out.
QChar sniffDelimiter(const QString& fileName, const QString& text);
// RFC 4180 parsing (quoted fields with "" escapes and line breaks). The first row is the
// header. With `cut` (the text is only the beginning of the file) the last, possibly
// incomplete row is dropped. At most `maxRows` data rows.
CsvTable parseCsv(const QString& text, QChar delimiter, bool cut, int maxRows = 10000);

} // namespace s3fm::preview
