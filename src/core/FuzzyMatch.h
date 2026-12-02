#pragma once

#include <QStringView>

namespace s3fm {

// Command palette matching (task 10.8). `pattern` is split at spaces; every word must occur
// in `text` as a subsequence, ignoring case ("cmp pan" matches "Compare Panels…").
// Returns -1 for no match, else a score where higher is better: whole-word and word-start
// matches beat scattered letters, earlier beats later. An empty pattern matches with 0.
int fuzzyMatchScore(QStringView pattern, QStringView text);

} // namespace s3fm
