#pragma once

#include "core/Entry.h"
#include "core/Error.h"
#include "core/Preview.h"

#include <QDockWidget>
#include <QHash>
#include <QImage>
#include <QTimer>

#include <memory>
#include <optional>

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QStandardItemModel;
class QTableView;

namespace s3fm {

class OperationContext;
class ProviderRegistry;
struct ReadChunk;

// Quick View (View menu, Ctrl+Shift+Q): shows the file under the cursor of the active panel
// without opening it. Only the beginning of a file is read (a Range GET on S3; Load More
// reads further), images up to kImageLimit are read whole. Text, pretty JSON, CSV as a
// table, images and hex. Nothing is read while the dock is hidden.
class QuickViewDock : public QDockWidget
{
    Q_OBJECT

public:
    enum class Mode
    {
        Auto,
        Text,
        Formatted, // JSON indented, CSV as a table
        Hex,
        Image,
    };
    // What the dock shows right now.
    enum class Shown
    {
        Nothing,
        Message, // folder, error, too large, …
        Loading,
        Text,
        Json,
        Table,
        Image,
        Hex,
    };

    static constexpr qint64 kChunk = qint64{256} * 1024;
    static constexpr qint64 kImageLimit = qint64{16} * 1024 * 1024;

    explicit QuickViewDock(ProviderRegistry* registry, QWidget* parent = nullptr);
    ~QuickViewDock() override;

    // Shows `entry` once the cursor rests for a moment (nullopt: nothing).
    void setEntry(const std::optional<Entry>& entry);
    Mode mode() const { return m_mode; }
    void setMode(Mode mode);
    // Reads the next kChunk bytes of the current file.
    void loadMore();
    void setDelay(int ms) { m_delay.setInterval(ms); }

    // Inspection (tests).
    Shown shown() const { return m_shown; }
    QString shownText() const; // text, JSON, hex or the message
    QStandardItemModel* table() const { return m_table; }
    QImage image() const { return m_image; }
    qint64 loadedBytes() const { return m_data.size(); }
    bool canLoadMore() const;
    std::optional<Entry> entry() const { return m_entry; }
    // The content area (keeps the normal colours when the header colours are on).
    QWidget* contentArea() const;

Q_SIGNALS:
    // The current entry is on screen (content, or a message such as an error).
    void shownChanged();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    struct Cached
    {
        QByteArray data;
        qint64 total = -1;
        QString contentType;
    };

    void start();
    void fetch(qint64 offset, qint64 length);
    void onRead(const Result<ReadChunk>& result, qint64 offset);
    void render();
    void showMessage(const QString& text);
    void showText(const QString& text, Shown kind);
    void showImage();
    void updateHeader();
    void updateStatus(const QString& extra = {});
    void scaleImage();
    bool truncated() const;
    QString cacheKey(const Entry& e) const;
    void remember();

    ProviderRegistry* m_registry;
    QTimer m_delay;
    std::optional<Entry> m_pending;
    bool m_dirty = false; // m_pending not shown yet
    std::optional<Entry> m_entry;
    Mode m_mode = Mode::Auto;
    Shown m_shown = Shown::Nothing;
    std::shared_ptr<OperationContext> m_ctx;

    QByteArray m_data;
    qint64 m_total = -1;
    QString m_contentType;
    QImage m_image;

    QHash<QString, Cached> m_cache;
    QStringList m_cacheOrder; // least recently used first

    QLabel* m_title;
    QLabel* m_details;
    QComboBox* m_modeBox;
    QCheckBox* m_wrap;
    QStackedWidget* m_stack;
    QLabel* m_message;
    QPlainTextEdit* m_text;
    QTableView* m_tableView;
    QStandardItemModel* m_table;
    QScrollArea* m_imageArea;
    QLabel* m_imageLabel;
    QLabel* m_status;
    QPushButton* m_more;
};

} // namespace s3fm
