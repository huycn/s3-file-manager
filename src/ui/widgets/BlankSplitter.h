#pragma once

#include <QSplitter>
#include <QSplitterHandle>

namespace s3fm {

// A splitter whose gap stays draggable but draws nothing (no grip line), so the colour behind
// it shows through. Not done with a style sheet: that would apply to everything in the panes
// and stop palettes (the header colours) from reaching their widgets.
class BlankSplitterHandle : public QSplitterHandle
{
public:
    using QSplitterHandle::QSplitterHandle;

protected:
    void paintEvent(QPaintEvent*) override {}
};

class BlankSplitter : public QSplitter
{
public:
    using QSplitter::QSplitter;

protected:
    QSplitterHandle* createHandle() override { return new BlankSplitterHandle(orientation(), this); }
};

} // namespace s3fm
