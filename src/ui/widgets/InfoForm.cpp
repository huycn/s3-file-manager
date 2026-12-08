#include "ui/widgets/InfoForm.h"

#include <QGridLayout>
#include <QLabel>
#include <QStyle>

namespace s3fm {

InfoForm::InfoForm(QWidget* parent) : QWidget(parent), m_grid(new QGridLayout(this))
{
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setColumnStretch(1, 1);
}

QLabel* InfoForm::addRow(const QString& label, const QString& value)
{
    auto* name = new QLabel(label, this);
    // Aligned like a form's labels (right in Breeze), level with the value's first line.
    const auto align = Qt::Alignment(style()->styleHint(QStyle::SH_FormLayoutLabelAlignment, nullptr, this));
    name->setAlignment((align & Qt::AlignHorizontal_Mask) | Qt::AlignTop);
    auto* field = new QLabel(value, this);
    field->setTextInteractionFlags(Qt::TextSelectableByMouse);
    field->setWordWrap(true);
    field->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    name->setBuddy(field);
    m_grid->addWidget(name, m_rows, 0);
    m_grid->addWidget(field, m_rows, 1);
    ++m_rows;
    return field;
}

void InfoForm::clear()
{
    while (QLayoutItem* item = m_grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    m_rows = 0;
}

} // namespace s3fm
