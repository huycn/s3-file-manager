#pragma once

#include "core/Entry.h"
#include "core/Error.h"
#include "core/Location.h"

#include <QMimeData>
#include <QPointer>

#include <memory>

class QWidget;

namespace s3fm {

class Provider;

// What a panel drag carries (task 10.7).
//
// * Inside this process the drop target reads entries()/sourceDir() directly (qobject_cast),
//   so drags between panels never download anything.
// * Local entries are also plain file:// URLs and paths for other applications.
// * Remote (S3) entries offer text/uri-list too, but only download when another application
//   asks for it: export() fetches them into a private temporary folder (removed when the
//   program exits) and answers with those files. The drag starts the download early as soon
//   as it leaves our windows (startExport()); a drop elsewhere then waits for it with a
//   progress dialog. text/plain holds the s3:// URIs.
class EntryMimeData : public QMimeData
{
    Q_OBJECT

public:
    // Marks our drags; the data is the process id (another s3fm instance gets the URLs).
    static QString entriesFormat();
    // Largest download a drag to another application may start (files above it: an error
    // asking to copy to a local folder instead). Default 1 GiB.
    static qint64 maxExportBytes();
    static void setMaxExportBytes(qint64 bytes);

    EntryMimeData(EntryList entries, Location sourceDir, std::shared_ptr<Provider> provider);
    ~EntryMimeData() override;

    // Entries from a drag in this process, or nullptr (other application / instance).
    static const EntryMimeData* fromThisProcess(const QMimeData* data);

    const EntryList& entries() const { return m_entries; }
    const Location& sourceDir() const { return m_sourceDir; }
    bool isRemote() const { return m_remote; }

    // Parent for the download progress dialog.
    void setDialogParent(QWidget* parent) { m_dialogParent = parent; }
    // Remote only: starts downloading in the background (no-op if started).
    void startExport();
    // Remote only: waits for the download (progress dialog after a moment, with Cancel) and
    // returns the local files, or an error.
    Result<QList<QUrl>> exportedUrls() const;
    bool exportRequested() const;
    // Why a requested export failed (not when cancelled); empty otherwise.
    QString exportError() const;
    // Call when the drag is over: an export nobody asked for is cancelled and its files removed.
    void dragFinished();
    // The folder an export downloads into (empty before startExport()).
    QString exportDir() const;

    QStringList formats() const override;
    bool hasFormat(const QString& mimeType) const override;

protected:
    QVariant retrieveData(const QString& mimeType, QMetaType type) const override;

private:
    struct Export;
    EntryList m_entries;
    Location m_sourceDir;
    std::shared_ptr<Provider> m_provider;
    bool m_remote = false;
    std::shared_ptr<Export> m_export;
    QPointer<QWidget> m_dialogParent;
};

} // namespace s3fm
