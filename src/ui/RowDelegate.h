#pragma once

#include <QStyledItemDelegate>

namespace s3fm {

// Item delegate for the file and transfer lists: rows are at least the text height plus
// kRowPadding, as Breeze draws them. Styles without item padding (Fusion, the Windows styles)
// would otherwise put the rows right against each other; where a style gives more, it stays.
class RowDelegate : public QStyledItemDelegate
{
public:
    static constexpr int kRowPadding = 6;

    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height(), option.fontMetrics.height() + kRowPadding));
        return size;
    }
};

} // namespace s3fm
