#include "core/FuzzyMatch.h"

#include <QTest>

using namespace s3fm;
using namespace Qt::StringLiterals;

class TestFuzzyMatch : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void matches_data()
    {
        QTest::addColumn<QString>("pattern");
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("match");
        QTest::newRow("empty") << QString() << u"Copy…"_s << true;
        QTest::newRow("spaces only") << u"   "_s << u"Copy…"_s << true;
        QTest::newRow("prefix") << u"cop"_s << u"Copy…"_s << true;
        QTest::newRow("case") << u"COPY"_s << u"Copy…"_s << true;
        QTest::newRow("words") << u"cmp pan"_s << u"Compare Panels…"_s << true;
        QTest::newRow("word order free") << u"panels comp"_s << u"Compare Panels…"_s << true;
        QTest::newRow("scattered") << u"cpls"_s << u"Compare Panels…"_s << true;
        QTest::newRow("letters out of order") << u"lpc"_s << u"Compare Panels…"_s << false;
        QTest::newRow("missing letter") << u"copyz"_s << u"Copy…"_s << false;
        QTest::newRow("one word fails") << u"copy zzz"_s << u"Copy Location"_s << false;
        QTest::newRow("unicode") << u"größe"_s << u"Ordnergrößen berechnen"_s << true;
        QTest::newRow("longer when lower-cased") << u"i"_s << u"İİİ Copy"_s << true;
        QTest::newRow("cjk") << u"复制"_s << u"复制…"_s << true;
    }

    void matches()
    {
        QFETCH(QString, pattern);
        QFETCH(QString, text);
        QFETCH(bool, match);
        QCOMPARE(fuzzyMatchScore(pattern, text) >= 0, match);
        if (match && !pattern.trimmed().isEmpty())
            QVERIFY(fuzzyMatchScore(pattern, text) > 0);
    }

    void ranking_data()
    {
        QTest::addColumn<QString>("pattern");
        QTest::addColumn<QString>("better");
        QTest::addColumn<QString>("worse");
        QTest::newRow("whole word, shorter") << u"copy"_s << u"Copy…"_s << u"Copy Location"_s;
        QTest::newRow("word start beats inside") << u"tab"_s << u"New Tab"_s << u"Portable"_s;
        QTest::newRow("earlier word") << u"new"_s << u"New Tab"_s << u"Open in New Tab"_s;
        QTest::newRow("initials beat inside") << u"nt"_s << u"New Tab"_s << u"Content"_s;
        QTest::newRow("contiguous beats scattered") << u"lder"_s << u"New Folder…"_s << u"Load Delete Report"_s;
        QTest::newRow("camelCase start") << u"ff"_s << u"findFiles"_s << u"buffer"_s;
    }

    void ranking()
    {
        QFETCH(QString, pattern);
        QFETCH(QString, better);
        QFETCH(QString, worse);
        const int a = fuzzyMatchScore(pattern, better);
        const int b = fuzzyMatchScore(pattern, worse);
        QVERIFY2(a > b, qPrintable(u"%1 vs %2"_s.arg(a).arg(b)));
    }
};

QTEST_GUILESS_MAIN(TestFuzzyMatch)
#include "tst_fuzzymatch.moc"
