#include "core/FuzzyMatch.h"

#include <QList>
#include <QString>

namespace s3fm {

namespace {

bool isWordStart(QStringView text, qsizetype i)
{
    if (i == 0)
        return true;
    if (i >= text.size()) // lower-casing changed the length (rare: e.g. U+0130)
        return false;
    const QChar prev = text[i - 1];
    const QChar here = text[i];
    if (!prev.isLetterOrNumber())
        return here.isLetterOrNumber();
    return prev.isLower() && here.isUpper(); // camelCase
}

// Score of one word of the pattern (already lower-case) in `text`; -1: no match.
// Ranks: contiguous at a word start (2000+) > initials (1500+) > contiguous inside a word
// (1000+) > scattered letters (1+).
int tokenScore(QStringView token, QStringView text, QStringView lower)
{
    // Contiguous: best at a word start, else the first occurrence.
    qsizetype first = -1;
    for (qsizetype from = 0;;) {
        const qsizetype at = lower.indexOf(token, from);
        if (at < 0)
            break;
        if (first < 0)
            first = at;
        if (isWordStart(text, at)) {
            const qsizetype end = at + token.size();
            const bool wholeWord = end >= text.size() || !text[end].isLetterOrNumber();
            return 2000 + (wholeWord ? 200 : 0) - int(qMin<qsizetype>(at, 500));
        }
        from = at + 1;
    }
    if (first >= 0)
        return 1000 - int(qMin<qsizetype>(first, 500));

    // Scattered letters, in order. Greedy, but a word start is preferred over a nearer
    // letter in the middle of a word ("cp" in "Compare Panels" takes the P of "Panels").
    int score = 100;
    qsizetype pos = 0;
    qsizetype last = -2;
    bool initials = true; // every letter starts a word ("nt" in "New Tab")
    for (const QChar c : token) {
        qsizetype pick = -1;
        for (qsizetype j = pos; j < lower.size(); ++j) {
            if (lower[j] != c)
                continue;
            if (j == last + 1 || isWordStart(text, j)) {
                pick = j;
                break;
            }
            if (pick < 0)
                pick = j;
        }
        if (pick < 0)
            return -1;
        if (isWordStart(text, pick))
            score += 10;
        else
            initials = false;
        if (pick == last + 1)
            score += 5;
        score -= int(qMin<qsizetype>(pick - pos, 20)); // gap
        last = pick;
        pos = pick + 1;
    }
    return initials ? 1500 + score : qMax(score, 1);
}

} // namespace

int fuzzyMatchScore(QStringView pattern, QStringView text)
{
    const QString lower = text.toString().toLower();
    const QList<QStringView> tokens = pattern.split(u' ', Qt::SkipEmptyParts);
    int total = 0;
    for (const QStringView token : tokens) {
        const int s = tokenScore(token.toString().toLower(), text, lower);
        if (s < 0)
            return -1;
        total += s;
    }
    if (tokens.isEmpty())
        return 0;
    return qMax(1, total - int(qMin<qsizetype>(text.size(), 200) / 4)); // shorter texts first
}

} // namespace s3fm
