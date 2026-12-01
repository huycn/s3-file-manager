// Quick view content helpers (task 10.4): detection, decoding, hex dumps, JSON, CSV, and
// partial reads from the local disk.

#include "core/Preview.h"
#include "providers/local/LocalProvider.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using namespace s3fm::preview;

class TestPreview : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void detectKinds()
    {
        QCOMPARE(detect(QStringLiteral("a.txt"), {}, "hello\n"), Kind::Text);
        QCOMPARE(detect(QStringLiteral("a.json"), {}, "{\"a\": 1}"), Kind::Json);
        QCOMPARE(detect(QStringLiteral("events.jsonl"), {}, "{}\n{}\n"), Kind::Json);
        QCOMPARE(detect(QStringLiteral("noext"), {}, "  [1, 2]"), Kind::Json);
        QCOMPARE(detect(QStringLiteral("data"), QStringLiteral("application/json; charset=utf-8"), "x"),
                 Kind::Json);
        QCOMPARE(detect(QStringLiteral("a.csv"), {}, "a,b\n1,2\n"), Kind::Csv);
        QCOMPARE(detect(QStringLiteral("a.TSV"), {}, "a\tb\n"), Kind::Csv);
        QCOMPARE(detect(QStringLiteral("x"), QStringLiteral("text/csv"), "a,b\n"), Kind::Csv);
        QCOMPARE(detect(QStringLiteral("photo.PNG"), {}, "\x89PNG"), Kind::Image);
        QCOMPARE(detect(QStringLiteral("photo.jpg"), {}, {}), Kind::Image);
        QCOMPARE(detect(QStringLiteral("blob"), QStringLiteral("image/png"), {}), Kind::Image);
        // A generic Content-Type does not hide the extension.
        QCOMPARE(detect(QStringLiteral("p.png"), QStringLiteral("binary/octet-stream"), {}), Kind::Image);
        QCOMPARE(detect(QStringLiteral("a.bin"), {}, QByteArray("\x00\x01\x02\x03", 4)), Kind::Binary);
        // A .json file that is binary stays binary.
        QCOMPARE(detect(QStringLiteral("x.json"), {}, QByteArray("\x00\x01", 2)), Kind::Binary);
        QCOMPARE(detect(QStringLiteral("empty.txt"), {}, {}), Kind::Text);
    }

    void textDetectionAndDecoding()
    {
        QVERIFY(looksLikeText("plain ascii\n"));
        QVERIFY(looksLikeText(QStringLiteral("ünïcödé").toUtf8()));
        QVERIFY(!looksLikeText(QByteArray("a\0b", 3)));
        QVERIFY(!looksLikeText(QByteArray("\x01\x02\x03\x04\x05\x06\x07\x08", 8)));
        // Cut in the middle of a multi-byte character: still text.
        const QByteArray utf8 = QStringLiteral("aé€").toUtf8();
        QVERIFY(looksLikeText(utf8.left(utf8.size() - 1)));
        QCOMPARE(decodeText(utf8.left(utf8.size() - 1), true), QStringLiteral("aé"));
        // UTF-16 with a byte order mark.
        const QByteArray utf16 = QByteArray("\xFF\xFE", 2) + QByteArray("h\0i\0", 4);
        QVERIFY(looksLikeText(utf16));
        QCOMPARE(decodeText(utf16, false), QStringLiteral("hi"));
        QCOMPARE(decodeText("\xEF\xBB\xBFok", false), QStringLiteral("ok"));
        // Latin-1 fallback.
        QCOMPARE(decodeText("caf\xE9", false), QStringLiteral("café"));
        QVERIFY(looksLikeText("Gr\xFC\xDF Gott, caf\xE9 au lait, na\xEFve text in Latin-1"));
    }

    void hex()
    {
        const QString dump = hexDump(QByteArray("ABCDEFGHIJKLMNOPQ"), 0x100);
        const QStringList lines = dump.split(u'\n', Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), 2);
        QVERIFY(lines[0].startsWith(QStringLiteral("00000100  41 42 43 44 45 46 47 48  49 4a")));
        QVERIFY(lines[0].endsWith(QStringLiteral("ABCDEFGHIJKLMNOP")));
        QVERIFY(lines[1].startsWith(QStringLiteral("00000110  51 ")));
        QVERIFY(hexDump({}).isEmpty());
    }

    void json()
    {
        QString error;
        const auto pretty = prettyJson("{\"a\":[1,2],\"b\":{\"c\":true}}", &error);
        QVERIFY(pretty);
        QCOMPARE(*pretty, QStringLiteral("{\n    \"a\": [\n        1,\n        2\n    ],\n    \"b\": {\n"
                                         "        \"c\": true\n    }\n}\n"));
        // Key order, exact numbers, strings with JSON syntax and escapes, empty containers.
        const auto exact =
            prettyJson("{\"z\":12345678901234567890,\"a\":\"x, {y}: \\\"q\\\"\",\"e\":[],\"o\":{ }}");
        QVERIFY(exact);
        QCOMPARE(*exact,
                 QStringLiteral("{\n    \"z\": 12345678901234567890,\n    \"a\": \"x, {y}: \\\"q\\\"\",\n"
                                "    \"e\": [],\n    \"o\": {}\n}\n"));
        const auto lines = prettyJson("{\"n\":1}\n{\"n\":2}\n");
        QVERIFY(lines);
        QCOMPARE(lines->count(QStringLiteral("\"n\"")), 2);
        QVERIFY(!prettyJson("{\"a\": 1,\n  \"b\": }", &error));
        QVERIFY2(error.contains(QStringLiteral("line 2")), qPrintable(error));
        QVERIFY(!prettyJson("{\"cut\": [1, 2"));
        QVERIFY(prettyJson("\xEF\xBB\xBF[]"));
    }

    void csv()
    {
        QCOMPARE(sniffDelimiter(QStringLiteral("a.csv"), QStringLiteral("a;b;c\n1;2;3\n")), QChar(u';'));
        QCOMPARE(sniffDelimiter(QStringLiteral("a.csv"), QStringLiteral("a,b\n\"x;y;z\",2\n")), QChar(u','));
        QCOMPARE(sniffDelimiter(QStringLiteral("a.tsv"), QStringLiteral("a,b,c")), QChar(u'\t'));
        QCOMPARE(sniffDelimiter(QStringLiteral("a.txt"), QStringLiteral("a|b|c\n")), QChar(u'|'));
        QCOMPARE(sniffDelimiter(QStringLiteral("a.csv"), QStringLiteral("single")), QChar(u','));

        const QString text = QStringLiteral("name,note,n\r\n"
                                            "alpha,\"says \"\"hi\"\"\",1\r\n"
                                            "beta,\"two\nlines\",2\r\n"
                                            "gamma,,3,extra\r\n"
                                            "\r\n");
        CsvTable t = parseCsv(text, u',', false);
        QCOMPARE(t.header,
                 (QStringList{QStringLiteral("name"), QStringLiteral("note"), QStringLiteral("n")}));
        QCOMPARE(t.rows.size(), 3);
        QCOMPARE(t.rows[0][1], QStringLiteral("says \"hi\""));
        QCOMPARE(t.rows[1][1], QStringLiteral("two\nlines"));
        QCOMPARE(t.rows[2].size(), 4);
        QCOMPARE(t.columns, 4);
        QVERIFY(!t.truncated);

        // Cut text: the incomplete last row is left out.
        t = parseCsv(QStringLiteral("a,b\n1,2\n3,\"unfinish"), u',', true);
        QCOMPARE(t.rows.size(), 1);
        QVERIFY(t.truncated);
        // Not cut: the last row without a line break counts.
        t = parseCsv(QStringLiteral("a,b\n1,2\n3,4"), u',', false);
        QCOMPARE(t.rows.size(), 2);
        QVERIFY(!t.truncated);

        // Row limit.
        QString many = QStringLiteral("h\n");
        for (int i = 0; i < 50; ++i)
            many += QString::number(i) + u'\n';
        t = parseCsv(many, u',', false, 10);
        QCOMPARE(t.rows.size(), 10);
        QVERIFY(t.truncated);
        t = parseCsv(many, u',', false, 50);
        QCOMPARE(t.rows.size(), 50);
        QVERIFY(!t.truncated);
        QVERIFY(parseCsv({}, u',', false).header.isEmpty());
    }

    void localReadRange()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("f.bin"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("0123456789");
        f.close();
        LocalProvider local;
        OperationContext ctx;
        auto r = local.readRange(Location::local(path), 2, 4, ctx);
        QVERIFY(r);
        QCOMPARE(r->data, QByteArray("2345"));
        QCOMPARE(r->totalSize, 10);
        r = local.readRange(Location::local(path), 8, 100, ctx);
        QCOMPARE(r->data, QByteArray("89"));
        r = local.readRange(Location::local(path), 20, 4, ctx);
        QVERIFY(r && r->data.isEmpty());
        QVERIFY(!local.readRange(Location::local(dir.filePath(QStringLiteral("missing"))), 0, 4, ctx));
        QCOMPARE(
            local.readRange(Location::local(dir.filePath(QStringLiteral("missing"))), 0, 4, ctx).error().code,
            ErrorCode::NotFound);
        QVERIFY(!local.readRange(Location::local(dir.path()), 0, 4, ctx));
    }
};

QTEST_GUILESS_MAIN(TestPreview)
#include "tst_preview.moc"
