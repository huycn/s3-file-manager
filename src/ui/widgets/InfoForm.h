#pragma once

#include <QWidget>

class QGridLayout;
class QLabel;

namespace s3fm {

// Read-only "label: value" rows whose values wrap and can be selected, as in the General tab
// of the properties dialogs. A grid rather than a QFormLayout: the form layout reserves row
// heights for a different width than it gives the values, so values that wrap get clipped.
class InfoForm : public QWidget
{
    Q_OBJECT

public:
    explicit InfoForm(QWidget* parent = nullptr);

    // Returns the value label.
    QLabel* addRow(const QString& label, const QString& value);
    void clear();
    int rowCount() const { return m_rows; }

private:
    QGridLayout* m_grid;
    int m_rows = 0;
};

} // namespace s3fm
