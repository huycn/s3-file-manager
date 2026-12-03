#include "ui/dialogs/ViewerDialog.h"

#include "core/Format.h"
#include "core/Preview.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QImageReader>
#include <QKeyEvent>
#include <QLabel>
#include <QMimeDatabase>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>

namespace s3fm {

bool ViewerDialog::looksLikeText(const QByteArray& head)
{
    return preview::looksLikeText(head);
}

ViewerDialog::ViewerDialog(const QString& localFile, const QString& title, QWidget* parent)
    : QDialog(parent), m_file(localFile)
{
    setWindowTitle(tr("View — %1").arg(title));
    resize(900, 680);
    auto* layout = new QVBoxLayout(this);
    auto* info = new QLabel(this);
    layout->addWidget(info);

    QFile file(localFile);
    const qint64 size = QFileInfo(localFile).size();
    QString infoText = QStringLiteral("%1 — %2").arg(title, formatSize(size));

    static const QMimeDatabase db;
    const QMimeType mime = db.mimeTypeForFile(localFile);
    QImageReader imageReader(localFile);
    if (mime.name().startsWith(QStringLiteral("image/")) && imageReader.canRead()) {
        const QImage image = imageReader.read();
        if (!image.isNull()) {
            m_mode = Mode::Image;
            auto* scroll = new QScrollArea(this);
            scroll->setAccessibleName(title);
            scroll->setAlignment(Qt::AlignCenter);
            auto* label = new QLabel(scroll);
            QPixmap pixmap = QPixmap::fromImage(image);
            const QSize avail(860, 600);
            if (pixmap.width() > avail.width() || pixmap.height() > avail.height()) {
                // Scale to device pixels so that the picture stays sharp on HiDPI screens.
                const qreal dpr = devicePixelRatioF();
                pixmap = pixmap.scaled(avail * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                pixmap.setDevicePixelRatio(dpr);
            }
            label->setPixmap(pixmap);
            scroll->setWidget(label);
            layout->addWidget(scroll, 1);
            infoText +=
                QStringLiteral(" — %1×%2 %3").arg(image.width()).arg(image.height()).arg(mime.comment());
        }
    }

    if (m_mode != Mode::Image) {
        QByteArray content;
        if (file.open(QIODevice::ReadOnly))
            content = file.read(kTextLimit);
        m_text = new QPlainTextEdit(this);
        m_text->setAccessibleName(title);
        m_text->setReadOnly(true);
        m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
        if (looksLikeText(content.left(qsizetype{64} * 1024))) {
            m_mode = Mode::Text;
            m_text->setPlainText(preview::decodeText(content, size > kTextLimit));
            if (size > kTextLimit)
                infoText += tr(" — showing the first %1").arg(formatSize(kTextLimit));
        } else {
            m_mode = Mode::Hex;
            m_text->setPlainText(preview::hexDump(content.left(kHexLimit)));
            infoText += tr(" — binary (%1), first %2 shown as hex")
                            .arg(mime.comment(), formatSize(qMin(size, kHexLimit)));
        }
        layout->addWidget(m_text, 1);
    }
    info->setText(infoText);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    QPushButton* external =
        buttons->addButton(tr("Open in Default Application"), QDialogButtonBox::ActionRole);
    connect(external, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(m_file)); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

QString ViewerDialog::text() const
{
    return m_text ? m_text->toPlainText() : QString();
}

void ViewerDialog::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_F3 || event->key() == Qt::Key_F10) {
        reject();
        return;
    }
    QDialog::keyPressEvent(event);
}

} // namespace s3fm
