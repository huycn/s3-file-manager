#include "ui/docks/QuickViewDock.h"

#include "core/Async.h"
#include "core/Format.h"
#include "core/OperationContext.h"
#include "core/Provider.h"
#include "core/ProviderRegistry.h"
#include "core/TransferParams.h"
#include "ui/ErrorMessage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

namespace s3fm {

namespace {

constexpr int kMaxCached = 8;
constexpr int kMaxTableRows = 5000;
constexpr qsizetype kDetectBytes = qsizetype{64} * 1024;

} // namespace

QuickViewDock::QuickViewDock(ProviderRegistry* registry, QWidget* parent)
    : QDockWidget(tr("Quick View"), parent), m_registry(registry)
{
    setObjectName(QStringLiteral("quickViewDock"));
    auto* body = new QWidget(this);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(4, 4, 4, 4);

    m_title = new QLabel(body);
    m_title->setObjectName(QStringLiteral("title"));
    QFont bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_details = new QLabel(body);
    m_details->setObjectName(QStringLiteral("details"));
    m_details->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    layout->addWidget(m_title);
    layout->addWidget(m_details);

    auto* bar = new QHBoxLayout;
    m_modeBox = new QComboBox(body);
    m_modeBox->setObjectName(QStringLiteral("mode"));
    m_modeBox->addItem(tr("Automatic"), int(Mode::Auto));
    m_modeBox->addItem(tr("Text"), int(Mode::Text));
    m_modeBox->addItem(tr("Formatted (JSON, CSV)"), int(Mode::Formatted));
    m_modeBox->addItem(tr("Hex"), int(Mode::Hex));
    m_modeBox->addItem(tr("Image"), int(Mode::Image));
    auto* modeLabel = new QLabel(tr("View &as:"), body);
    modeLabel->setBuddy(m_modeBox);
    m_wrap = new QCheckBox(tr("&Wrap lines"), body);
    m_wrap->setObjectName(QStringLiteral("wrap"));
    bar->addWidget(modeLabel);
    bar->addWidget(m_modeBox);
    bar->addWidget(m_wrap);
    bar->addStretch(1);
    layout->addLayout(bar);

    m_stack = new QStackedWidget(body);
    m_message = new QLabel(m_stack);
    m_message->setObjectName(QStringLiteral("message"));
    m_message->setAlignment(Qt::AlignCenter);
    m_message->setWordWrap(true);
    m_message->setEnabled(false); // dimmed
    m_text = new QPlainTextEdit(m_stack);
    m_text->setObjectName(QStringLiteral("text"));
    m_text->setReadOnly(true);
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_tableView = new QTableView(m_stack);
    m_tableView->setObjectName(QStringLiteral("table"));
    m_table = new QStandardItemModel(this);
    m_tableView->setModel(m_table);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->verticalHeader()->setDefaultSectionSize(m_tableView->fontMetrics().height() + 6);
    m_imageArea = new QScrollArea(m_stack);
    m_imageArea->setAlignment(Qt::AlignCenter);
    m_imageArea->setWidgetResizable(true);
    m_imageLabel = new QLabel(m_imageArea);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageArea->setWidget(m_imageLabel);
    m_stack->addWidget(m_message);
    m_stack->addWidget(m_text);
    m_stack->addWidget(m_tableView);
    m_stack->addWidget(m_imageArea);
    layout->addWidget(m_stack, 1);

    auto* statusRow = new QHBoxLayout;
    m_status = new QLabel(body);
    m_status->setObjectName(QStringLiteral("status"));
    m_status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_more = new QPushButton(tr("Load &More"), body);
    m_more->setObjectName(QStringLiteral("loadMore"));
    m_more->setToolTip(tr("Read the next %1 of the file").arg(formatSize(kChunk)));
    m_more->hide();
    statusRow->addWidget(m_status, 1);
    statusRow->addWidget(m_more);
    layout->addLayout(statusRow);
    setWidget(body);

    QSettings settings;
    const int savedMode = settings.value(QStringLiteral("quickView/mode"), int(Mode::Auto)).toInt();
    m_mode = savedMode >= int(Mode::Auto) && savedMode <= int(Mode::Image) ? Mode(savedMode) : Mode::Auto;
    m_modeBox->setCurrentIndex(m_modeBox->findData(int(m_mode)));
    m_wrap->setChecked(settings.value(QStringLiteral("quickView/wrap"), false).toBool());
    m_text->setLineWrapMode(m_wrap->isChecked() ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);

    m_delay.setSingleShot(true);
    m_delay.setInterval(150);
    connect(&m_delay, &QTimer::timeout, this, &QuickViewDock::start);
    connect(this, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (visible && m_dirty)
            m_delay.start();
    });
    connect(m_modeBox, &QComboBox::currentIndexChanged, this,
            [this] { setMode(Mode(m_modeBox->currentData().toInt())); });
    connect(m_wrap, &QCheckBox::toggled, this, [this](bool on) {
        m_text->setLineWrapMode(on ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
        QSettings().setValue(QStringLiteral("quickView/wrap"), on);
    });
    connect(m_more, &QPushButton::clicked, this, &QuickViewDock::loadMore);

    showMessage(tr("Select a file to see it here."));
    m_shown = Shown::Nothing;
}

QuickViewDock::~QuickViewDock()
{
    if (m_ctx)
        m_ctx->cancel();
}

void QuickViewDock::setEntry(const std::optional<Entry>& entry)
{
    // The same file again (a refreshed listing): nothing to do.
    if (!m_dirty && entry && m_entry && cacheKey(*entry) == cacheKey(*m_entry))
        return;
    if (!entry && !m_entry && !m_dirty)
        return;
    m_pending = entry;
    m_dirty = true;
    if (isVisible())
        m_delay.start();
}

void QuickViewDock::setMode(Mode mode)
{
    if (m_modeBox->currentData().toInt() != int(mode))
        m_modeBox->setCurrentIndex(m_modeBox->findData(int(mode))); // calls back
    if (m_mode == mode)
        return;
    m_mode = mode;
    QSettings().setValue(QStringLiteral("quickView/mode"), int(mode));
    if (!m_entry || m_entry->isDirectory() || m_entry->isDeleteMarker)
        return;
    if (m_ctx) // still loading: show it the new way when it arrives
        return;
    if (m_data.isEmpty() && m_total != 0) {
        m_dirty = true; // nothing read yet (e.g. a large image was refused): start over
        m_pending = m_entry;
        start();
        return;
    }
    render();
}

void QuickViewDock::start()
{
    if (!m_dirty || !isVisible())
        return;
    m_dirty = false;
    m_entry = m_pending;
    if (m_ctx)
        m_ctx->cancel();
    m_ctx.reset();
    m_data.clear();
    m_total = -1;
    m_contentType.clear();
    m_image = {};
    updateHeader();
    if (!m_entry) {
        showMessage(tr("Select a file to see it here."));
        m_shown = Shown::Nothing;
        Q_EMIT shownChanged();
        return;
    }
    const Entry& e = *m_entry;
    if (e.isDeleteMarker) {
        showMessage(tr("A delete marker: this version has no content."));
        Q_EMIT shownChanged();
        return;
    }
    if (e.isDirectory()) {
        showMessage(e.type == Entry::Type::Directory ? tr("A folder. Quick View shows the content of files.")
                                                     : tr("Quick View shows the content of files."));
        Q_EMIT shownChanged();
        return;
    }
    m_total = e.size;
    m_contentType = e.contentType;
    if (const auto it = m_cache.constFind(cacheKey(e)); it != m_cache.cend()) {
        m_data = it->data;
        m_total = it->total;
        m_contentType = it->contentType;
        m_cacheOrder.removeOne(it.key());
        m_cacheOrder.push_back(it.key());
        render();
        return;
    }
    if (e.size == 0) {
        render();
        return;
    }
    qint64 length = kChunk;
    const bool image =
        (m_mode == Mode::Auto || m_mode == Mode::Image) && preview::isImage(e.name, e.contentType);
    if (image) {
        if (e.size > kImageLimit) {
            showMessage(
                tr("The image is too large for Quick View (%1, the limit is %2). Press F3 to view it, or "
                   "choose another view.")
                    .arg(formatSize(e.size), formatSize(kImageLimit)));
            Q_EMIT shownChanged();
            return;
        }
        length = e.size > 0 ? e.size : kImageLimit;
    }
    m_shown = Shown::Loading;
    m_stack->setCurrentWidget(m_message);
    m_message->setText(tr("Loading…"));
    updateStatus();
    fetch(0, length);
}

void QuickViewDock::fetch(qint64 offset, qint64 length)
{
    if (!m_entry)
        return;
    auto provider = m_registry->providerFor(m_entry->location);
    if (!provider) {
        showMessage(tr("No provider for this location"));
        Q_EMIT shownChanged();
        return;
    }
    auto ctx = std::make_shared<OperationContext>();
    m_ctx = ctx;
    m_more->setEnabled(false);
    runIo([provider, location = m_entry->location, version = m_entry->versionId, offset, length, ctx] {
        TransferParams params;
        params.sourceVersionId = version;
        ctx->setParams(&params);
        Result<ReadChunk> r = provider->readRange(location, offset, length, *ctx);
        ctx->setParams(nullptr);
        return r;
    }).then(this, [this, ctx, offset](const Result<ReadChunk>& result) {
        if (ctx != m_ctx)
            return; // superseded
        m_ctx.reset();
        m_more->setEnabled(true);
        onRead(result, offset);
    });
}

void QuickViewDock::onRead(const Result<ReadChunk>& result, qint64 offset)
{
    if (!result) {
        if (result.error().isCancelled())
            return;
        if (offset > 0) { // keep what is shown; say what went wrong
            updateStatus(tr("Cannot read more: %1").arg(result.error().message));
            return;
        }
        logError(tr("Cannot show the file: %1").arg(result.error().message), result.error());
        showMessage(tr("Cannot show the file: %1").arg(result.error().message));
        m_details->setToolTip(errorLabelText(result.error()));
        Q_EMIT shownChanged();
        return;
    }
    const ReadChunk& chunk = result.value();
    if (offset == m_data.size())
        m_data += chunk.data;
    if (chunk.totalSize >= 0)
        m_total = chunk.totalSize;
    else if (chunk.data.isEmpty())
        m_total = m_data.size(); // read past the end
    if (m_contentType.isEmpty())
        m_contentType = chunk.contentType;
    remember();
    render();
}

bool QuickViewDock::truncated() const
{
    if (m_total >= 0)
        return m_data.size() < m_total;
    return !m_data.isEmpty() && m_data.size() % kChunk == 0;
}

bool QuickViewDock::canLoadMore() const
{
    return m_entry && !m_ctx && truncated() &&
           (m_shown == Shown::Text || m_shown == Shown::Json || m_shown == Shown::Table ||
            m_shown == Shown::Hex);
}

void QuickViewDock::loadMore()
{
    if (canLoadMore())
        fetch(m_data.size(), kChunk);
}

void QuickViewDock::render()
{
    using preview::Kind;
    if (!m_entry)
        return;
    const QString& name = m_entry->name;
    const bool cut = truncated();
    Kind kind = Kind::Text;
    switch (m_mode) {
    case Mode::Auto:
        kind = preview::detect(name, m_contentType, m_data.left(kDetectBytes));
        break;
    case Mode::Text:
        kind = Kind::Text;
        break;
    case Mode::Formatted:
        kind = preview::detect(name, m_contentType, m_data.left(kDetectBytes)) == Kind::Csv ? Kind::Csv
                                                                                            : Kind::Json;
        break;
    case Mode::Hex:
        kind = Kind::Binary;
        break;
    case Mode::Image:
        kind = Kind::Image;
        break;
    }

    QString note;
    if (kind == Kind::Image) {
        if (cut) {
            if (m_total >= 0 && m_total <= kImageLimit) {
                fetch(m_data.size(), m_total - m_data.size()); // the rest of the image
                return;
            }
            showMessage(tr("The image is too large for Quick View (%1, the limit is %2).")
                            .arg(formatSize(m_total), formatSize(kImageLimit)));
            Q_EMIT shownChanged();
            return;
        }
        m_image = QImage::fromData(m_data);
        if (!m_image.isNull()) {
            showImage();
            updateHeader();
            updateStatus();
            Q_EMIT shownChanged();
            return;
        }
        note = tr("Not an image Qt can read; shown as hex.");
        kind = Kind::Binary;
    }

    switch (kind) {
    case Kind::Json: {
        if (cut) {
            note = tr("Load the whole file to format it.");
            showText(preview::decodeText(m_data, true), Shown::Text);
            break;
        }
        QString error;
        if (const auto pretty = preview::prettyJson(m_data, &error)) {
            showText(*pretty, Shown::Json);
        } else {
            note = tr("Not valid JSON: %1").arg(error);
            showText(preview::decodeText(m_data, false), Shown::Text);
        }
        break;
    }
    case Kind::Csv: {
        const QString text = preview::decodeText(m_data, cut);
        const preview::CsvTable t = preview::parseCsv(
            text, preview::sniffDelimiter(name, text.left(kDetectBytes)), cut, kMaxTableRows);
        m_table->clear();
        m_table->setColumnCount(t.columns);
        m_table->setRowCount(int(t.rows.size()));
        QStringList header = t.header;
        while (header.size() < t.columns)
            header.push_back(QString::number(header.size() + 1));
        m_table->setHorizontalHeaderLabels(header);
        for (int r = 0; r < t.rows.size(); ++r) {
            const QStringList& row = t.rows[r];
            for (int c = 0; c < row.size(); ++c)
                m_table->setItem(r, c, new QStandardItem(row[c]));
        }
        m_stack->setCurrentWidget(m_tableView);
        m_shown = Shown::Table;
        m_wrap->hide();
        note = t.truncated ? tr("first %n row(s)", nullptr, int(t.rows.size()))
                           : tr("%n row(s)", nullptr, int(t.rows.size()));
        break;
    }
    case Kind::Binary:
        showText(preview::hexDump(m_data), Shown::Hex);
        break;
    case Kind::Text:
    case Kind::Image:
        if (m_total == 0)
            note = tr("Empty file");
        showText(preview::decodeText(m_data, cut), Shown::Text);
        break;
    }
    updateHeader();
    updateStatus(note);
    Q_EMIT shownChanged();
}

void QuickViewDock::showMessage(const QString& text)
{
    m_shown = Shown::Message;
    m_message->setText(text);
    m_stack->setCurrentWidget(m_message);
    m_more->hide();
    m_wrap->hide();
    m_status->clear();
}

void QuickViewDock::showText(const QString& text, Shown kind)
{
    m_text->setPlainText(text);
    m_stack->setCurrentWidget(m_text);
    m_shown = kind;
    m_wrap->setVisible(kind != Shown::Hex);
}

void QuickViewDock::showImage()
{
    m_shown = Shown::Image;
    m_wrap->hide();
    m_stack->setCurrentWidget(m_imageArea);
    scaleImage();
}

void QuickViewDock::scaleImage()
{
    if (m_image.isNull())
        return;
    const QSize avail = m_imageArea->viewport()->size() - QSize(8, 8);
    QPixmap pixmap = QPixmap::fromImage(m_image);
    if (avail.isValid() && (pixmap.width() > avail.width() || pixmap.height() > avail.height())) {
        // Scale to device pixels so that the picture stays sharp on HiDPI screens.
        const qreal dpr = devicePixelRatioF();
        pixmap = pixmap.scaled(avail * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        pixmap.setDevicePixelRatio(dpr);
    }
    m_imageLabel->setPixmap(pixmap);
}

void QuickViewDock::resizeEvent(QResizeEvent* event)
{
    QDockWidget::resizeEvent(event);
    if (m_shown == Shown::Image)
        scaleImage();
}

void QuickViewDock::updateHeader()
{
    if (!m_entry) {
        m_title->clear();
        m_details->clear();
        return;
    }
    const Entry& e = *m_entry;
    m_title->setText(e.name);
    m_title->setToolTip(e.location.displayString());
    QStringList parts;
    if (!e.isDirectory() && m_total >= 0)
        parts.push_back(formatSize(m_total));
    if (e.modified.isValid())
        parts.push_back(formatDateTime(e.modified));
    if (!m_contentType.isEmpty())
        parts.push_back(m_contentType);
    if (!e.storageClass.isEmpty() && e.storageClass != u"STANDARD")
        parts.push_back(e.storageClass);
    if (!e.versionId.isEmpty() && !e.isLatest)
        parts.push_back(tr("version %1").arg(e.versionId));
    if (m_shown == Shown::Image && !m_image.isNull())
        parts.push_back(QStringLiteral("%1 × %2").arg(m_image.width()).arg(m_image.height()));
    m_details->setText(parts.join(QStringLiteral(" · ")));
    m_details->setToolTip({});
}

void QuickViewDock::updateStatus(const QString& extra)
{
    QStringList parts;
    if (m_ctx)
        parts.push_back(tr("Loading…"));
    else if (truncated() && m_shown != Shown::Image)
        parts.push_back(m_total >= 0
                            ? tr("First %1 of %2").arg(formatSize(m_data.size()), formatSize(m_total))
                            : tr("First %1").arg(formatSize(m_data.size())));
    if (!extra.isEmpty())
        parts.push_back(extra);
    m_status->setText(parts.join(QStringLiteral(" — ")));
    m_more->setVisible(canLoadMore() || (m_ctx && !m_data.isEmpty()));
}

QString QuickViewDock::shownText() const
{
    switch (m_shown) {
    case Shown::Text:
    case Shown::Json:
    case Shown::Hex:
        return m_text->toPlainText();
    case Shown::Message:
    case Shown::Loading:
    case Shown::Nothing:
        return m_message->text();
    case Shown::Table:
    case Shown::Image:
        break;
    }
    return {};
}

QWidget* QuickViewDock::contentArea() const
{
    return m_stack;
}

QString QuickViewDock::cacheKey(const Entry& e) const
{
    return e.location.toString() + u'\n' + e.versionId + u'\n' + e.etag + u'\n' + QString::number(e.size) +
           u'\n' + QString::number(e.modified.toMSecsSinceEpoch());
}

void QuickViewDock::remember()
{
    if (!m_entry || m_data.size() > kImageLimit)
        return;
    const QString key = cacheKey(*m_entry);
    m_cache.insert(key, {m_data, m_total, m_contentType});
    m_cacheOrder.removeOne(key);
    m_cacheOrder.push_back(key);
    while (m_cacheOrder.size() > kMaxCached)
        m_cache.remove(m_cacheOrder.takeFirst());
}

} // namespace s3fm
