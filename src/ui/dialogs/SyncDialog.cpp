#include "ui/dialogs/SyncDialog.h"

#include "core/Async.h"
#include "core/OperationContext.h"
#include "core/Provider.h"
#include "core/ProviderRegistry.h"
#include "models/SyncPlanModel.h"
#include "providers/ContentCompare.h"
#include "transfer/TransferMath.h"
#include "ui/ErrorMessage.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTreeView>
#include <QVBoxLayout>

namespace s3fm {

namespace {

QLabel* pathLabel(const Location& location, QWidget* parent)
{
    auto* label = new QLabel(location.displayString(), parent);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setToolTip(location.displayString());
    label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    return label;
}

} // namespace

SyncDialog::SyncDialog(ProviderRegistry* registry, const Location& left, const Location& right,
                       const SyncOptions& options, QWidget* parent)
    : QDialog(parent), m_registry(registry), m_left(left.asDirectory()), m_right(right.asDirectory()),
      m_base(options)
{
    setWindowTitle(tr("Synchronize Folders"));
    auto* layout = new QVBoxLayout(this);

    auto* form = new QFormLayout;
    form->addRow(tr("Left:"), pathLabel(m_left, this));
    form->addRow(tr("Right:"), pathLabel(m_right, this));
    m_direction = new QComboBox(this);
    m_direction->setObjectName(QStringLiteral("direction"));
    m_direction->addItem(tr("Left → right (update the right folder)"), int(SyncDirection::LeftToRight));
    m_direction->addItem(tr("Right → left (update the left folder)"), int(SyncDirection::RightToLeft));
    m_direction->addItem(tr("Both ways (newer files win)"), int(SyncDirection::Both));
    m_direction->setCurrentIndex(m_direction->findData(int(options.direction)));
    form->addRow(tr("&Direction:"), m_direction);
    layout->addLayout(form);

    m_mirror = new QCheckBox(tr("&Mirror: delete what is not in the source"), this);
    m_mirror->setObjectName(QStringLiteral("mirror"));
    m_mirror->setChecked(options.deleteExtraneous);
    m_mirror->setToolTip(tr("Also replaces a folder by a file of the same name, or the other way round. "
                            "Two-way synchronization never deletes."));
    layout->addWidget(m_mirror);

    m_time = new QCheckBox(tr("Compare modification &times"), this);
    m_time->setObjectName(QStringLiteral("compareTime"));
    m_time->setChecked(options.compare.compareTime);
    m_tolerance = new QSpinBox(this);
    m_tolerance->setObjectName(QStringLiteral("tolerance"));
    m_tolerance->setRange(0, 24 * 3600);
    m_tolerance->setValue(options.compare.timeToleranceSecs);
    m_tolerance->setSuffix(tr(" s", "seconds"));
    auto* toleranceLabel = new QLabel(tr("T&olerance:"), this);
    toleranceLabel->setBuddy(m_tolerance);
    auto* timeRow = new QHBoxLayout;
    timeRow->addWidget(m_time);
    timeRow->addStretch(1);
    timeRow->addWidget(toleranceLabel);
    timeRow->addWidget(m_tolerance);
    layout->addLayout(timeRow);
    connect(m_time, &QCheckBox::toggled, m_tolerance, &QWidget::setEnabled);
    connect(m_time, &QCheckBox::toggled, toleranceLabel, &QWidget::setEnabled);
    m_tolerance->setEnabled(options.compare.compareTime);
    toleranceLabel->setEnabled(options.compare.compareTime);

    m_content = new QCheckBox(tr("Compare the co&ntent of files with the same size"), this);
    m_content->setObjectName(QStringLiteral("compareContent"));
    m_content->setChecked(options.compare.compareContent);
    m_content->setToolTip(tr("Local files are read; S3 objects are compared by ETag and stored checksums. "
                             "S3 times are upload times, so without this check files uploaded after their "
                             "local copy was changed look newer."));
    layout->addWidget(m_content);

    auto* filterRow = new QHBoxLayout;
    m_include = new QLineEdit(options.include.join(QStringLiteral("; ")), this);
    m_include->setObjectName(QStringLiteral("include"));
    m_include->setPlaceholderText(tr("everything"));
    m_include->setClearButtonEnabled(true);
    m_exclude = new QLineEdit(options.exclude.join(QStringLiteral("; ")), this);
    m_exclude->setObjectName(QStringLiteral("exclude"));
    m_exclude->setPlaceholderText(tr("e.g. *.tmp; .git"));
    m_exclude->setClearButtonEnabled(true);
    const QString patternHelp =
        tr("Wildcards separated by ';'. A pattern with '/' matches the relative path, "
           "otherwise the name. Excluded items are neither copied nor deleted.");
    m_include->setToolTip(patternHelp);
    m_exclude->setToolTip(patternHelp);
    auto* includeLabel = new QLabel(tr("&Include:"), this);
    includeLabel->setBuddy(m_include);
    auto* excludeLabel = new QLabel(tr("E&xclude:"), this);
    excludeLabel->setBuddy(m_exclude);
    filterRow->addWidget(includeLabel);
    filterRow->addWidget(m_include, 1);
    filterRow->addWidget(excludeLabel);
    filterRow->addWidget(m_exclude, 1);
    layout->addLayout(filterRow);

    auto* compareRow = new QHBoxLayout;
    m_compareButton = new QPushButton(tr("&Compare"), this);
    m_compareButton->setObjectName(QStringLiteral("compareButton"));
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("status"));
    m_progress = new QProgressBar(this);
    m_progress->setMaximumWidth(200);
    m_progress->setTextVisible(false);
    m_progress->hide();
    compareRow->addWidget(m_compareButton);
    compareRow->addWidget(m_status, 1);
    compareRow->addWidget(m_progress);
    layout->addLayout(compareRow);

    m_model = new SyncPlanModel(this);
    m_filter = new SyncPlanFilter(this);
    m_filter->setSourceModel(m_model);
    m_view = new QTreeView(this);
    m_view->setObjectName(QStringLiteral("plan"));
    m_view->setAccessibleName(tr("Planned changes"));
    m_view->setModel(m_filter);
    m_view->setRootIsDecorated(false);
    m_view->setUniformRowHeights(true);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    m_view->setAllColumnsShowFocus(true);
    m_view->header()->setStretchLastSection(false);
    m_view->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_view->header()->setSectionResizeMode(SyncPlanModel::PathColumn, QHeaderView::Stretch);
    m_view->installEventFilter(this);
    connect(m_view, &QWidget::customContextMenuRequested, this, &SyncDialog::showContextMenu);
    layout->addWidget(m_view, 1);

    auto* bottomRow = new QHBoxLayout;
    m_showUnchanged = new QCheckBox(tr("Show &unchanged items"), this);
    m_showUnchanged->setObjectName(QStringLiteral("showUnchanged"));
    connect(m_showUnchanged, &QCheckBox::toggled, m_filter, &SyncPlanFilter::setShowUnchanged);
    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("summary"));
    m_summary->setWordWrap(true);
    m_summary->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    bottomRow->addWidget(m_showUnchanged);
    bottomRow->addWidget(m_summary, 1);
    layout->addLayout(bottomRow);

    auto* note = new QLabel(tr("<small>Nothing changes until you click Synchronize: the list above is a dry "
                               "run. Uncheck rows to skip them, or right-click to choose another action. "
                               "The work runs in the Transfers panel.</small>"),
                            this);
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_syncButton = buttons->addButton(tr("&Synchronize"), QDialogButtonBox::AcceptRole);
    m_syncButton->setObjectName(QStringLiteral("syncButton"));
    connect(buttons, &QDialogButtonBox::accepted, this, &SyncDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SyncDialog::reject);
    layout->addWidget(buttons);

    connect(m_compareButton, &QPushButton::clicked, this,
            [this] { isComparing() ? stopCompare() : compare(); });
    connect(m_direction, &QComboBox::currentIndexChanged, this, &SyncDialog::directionChanged);
    connect(m_mirror, &QCheckBox::toggled, this, &SyncDialog::directionChanged);
    for (QCheckBox* box : {m_time, m_content})
        connect(box, &QCheckBox::toggled, this, &SyncDialog::compareOptionsChanged);
    connect(m_tolerance, &QSpinBox::valueChanged, this, &SyncDialog::compareOptionsChanged);
    for (QLineEdit* edit : {m_include, m_exclude})
        connect(edit, &QLineEdit::textChanged, this, &SyncDialog::compareOptionsChanged);
    connect(m_model, &SyncPlanModel::actionsChanged, this, &SyncDialog::updateState);

    m_mirror->setEnabled(options.isOneWay());
    resize(960, 640);
    updateState();
}

SyncDialog::~SyncDialog()
{
    if (m_ctx)
        m_ctx->cancel();
}

SyncOptions SyncDialog::options() const
{
    SyncOptions o = m_base;
    o.direction = SyncDirection(m_direction->currentData().toInt());
    o.deleteExtraneous = m_mirror->isChecked();
    o.compare.compareTime = m_time->isChecked();
    o.compare.timeToleranceSecs = m_tolerance->value();
    o.compare.compareContent = m_content->isChecked();
    o.include = transfer::PathFilter::splitPatterns(m_include->text());
    o.exclude = transfer::PathFilter::splitPatterns(m_exclude->text());
    return o;
}

const SyncPlan& SyncDialog::plan() const
{
    return m_model->plan();
}

bool SyncDialog::hasPlan() const
{
    return m_model->hasPlan();
}

void SyncDialog::compare()
{
    if (isComparing())
        return;
    auto leftProvider = m_registry->providerFor(m_left);
    auto rightProvider = m_registry->providerFor(m_right);
    if (!leftProvider || !rightProvider) {
        m_status->setText(tr("No provider for this location"));
        return;
    }
    QSettings settings;
    save(settings, options());

    auto ctx = std::make_shared<OperationContext>();
    m_ctx = ctx;
    m_stale = false;
    m_model->clear();
    m_compareButton->setText(tr("Sto&p"));
    m_progress->setRange(0, 0);
    m_progress->show();
    m_status->setText(tr("Scanning…"));
    for (QWidget* w : std::initializer_list<QWidget*>{m_direction, m_mirror, m_time, m_tolerance, m_content,
                                                      m_include, m_exclude})
        w->setEnabled(false);
    updateState();

    QPointer<SyncDialog> guard(this);
    ctx->setProgressHandler([guard](qint64 done, qint64 total) {
        // Posted to the application object: the dialog may be gone when it arrives.
        QMetaObject::invokeMethod(
            qApp,
            [guard, done, total] {
                if (guard)
                    guard->showProgress(done, total);
            },
            Qt::QueuedConnection);
    });
    runIo([leftProvider, rightProvider, left = m_left, right = m_right, o = options(), ctx,
           comparer = makeContentComparer(m_registry)] {
        return planSync(*leftProvider, left, *rightProvider, right, o, comparer, *ctx);
    }).then(this, [this, ctx](const Result<SyncPlan>& result) {
        if (ctx == m_ctx)
            onPlanned(result);
    });
}

void SyncDialog::stopCompare()
{
    if (m_ctx)
        m_ctx->cancel();
}

void SyncDialog::showProgress(qint64 done, qint64 total)
{
    if (!isComparing())
        return;
    if (total < 0) {
        m_status->setText(tr("Scanning… %n item(s)", nullptr, int(qMin<qint64>(done, INT_MAX))));
        return;
    }
    m_status->setText(tr("Comparing contents… %1 of %2").arg(done).arg(total));
    m_progress->setRange(0, int(qMin<qint64>(total, INT_MAX)));
    m_progress->setValue(int(qMin<qint64>(done, INT_MAX)));
}

void SyncDialog::onPlanned(const Result<SyncPlan>& result)
{
    m_ctx.reset();
    m_compareButton->setText(tr("&Compare"));
    m_progress->hide();
    const bool oneWay = SyncDirection(m_direction->currentData().toInt()) != SyncDirection::Both;
    for (QWidget* w : std::initializer_list<QWidget*>{m_direction, m_time, m_content, m_include, m_exclude})
        w->setEnabled(true);
    m_mirror->setEnabled(oneWay);
    m_tolerance->setEnabled(m_time->isChecked());
    if (!result) {
        m_status->setText(result.error().isCancelled() ? tr("Comparison cancelled")
                                                       : inlineErrorText(windowTitle(), result.error()));
        updateState();
        Q_EMIT compareFinished();
        return;
    }
    const SyncPlan& plan = result.value();
    QStringList notes;
    notes.push_back(tr("%n item(s) compared", nullptr, int(plan.items.size())));
    if (plan.unverified > 0)
        notes.push_back(tr("%n not verified by content", nullptr, plan.unverified));
    if (plan.errors > 0)
        notes.push_back(tr("%n content check(s) failed", nullptr, plan.errors));
    m_status->setText(notes.join(tr(", ", "list separator in the sync status")));
    m_model->setPlan(plan);
    m_view->setFocus();
    if (m_filter->rowCount() > 0)
        m_view->setCurrentIndex(m_filter->index(0, 0));
    Q_EMIT compareFinished();
}

void SyncDialog::directionChanged()
{
    const SyncOptions o = options();
    m_mirror->setEnabled(o.isOneWay() && !isComparing());
    if (m_model->hasPlan())
        m_model->setOptions(o); // no new scan needed
    updateState();
}

void SyncDialog::compareOptionsChanged()
{
    if (m_model->hasPlan())
        m_stale = true;
    updateState();
}

void SyncDialog::updateState()
{
    const bool comparing = isComparing();
    QString summary;
    bool canSync = false;
    if (comparing) {
        summary.clear();
    } else if (!m_model->hasPlan()) {
        summary = tr("Click Compare to see what would change.");
    } else if (m_stale) {
        summary = tr("The comparison options changed: compare again.");
    } else {
        const SyncSummary s = summarizeSync(m_model->plan());
        summary = s.toString();
        canSync = s.hasWork();
    }
    m_summary->setText(summary);
    m_syncButton->setEnabled(canSync);
    m_syncButton->setDefault(canSync);
    m_compareButton->setDefault(!canSync);
}

QList<int> SyncDialog::selectedRows() const
{
    QList<int> rows;
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    for (const QModelIndex& i : selected)
        rows.push_back(m_filter->mapToSource(i).row());
    if (rows.isEmpty() && m_view->currentIndex().isValid())
        rows.push_back(m_filter->mapToSource(m_view->currentIndex()).row());
    std::sort(rows.begin(), rows.end());
    return rows;
}

void SyncDialog::setSelectedAction(SyncAction action)
{
    for (int row : selectedRows()) {
        if (isSyncActionValid(m_model->plan().items[row], action))
            m_model->setAction(row, action);
    }
}

void SyncDialog::resetSelectedActions()
{
    for (int row : selectedRows())
        m_model->resetAction(row);
}

void SyncDialog::toggleSelected()
{
    const QList<int> rows = selectedRows();
    if (rows.isEmpty())
        return;
    const bool allChecked = std::all_of(rows.cbegin(), rows.cend(), [this](int row) {
        return m_model->plan().items[row].action != SyncAction::None;
    });
    for (int row : rows) {
        const QModelIndex index = m_model->index(row, SyncPlanModel::ActionColumn);
        if (m_model->flags(index) & Qt::ItemIsUserCheckable)
            m_model->setData(index, allChecked ? Qt::Unchecked : Qt::Checked, Qt::CheckStateRole);
    }
}

void SyncDialog::showContextMenu(const QPoint& pos)
{
    const QList<int> rows = selectedRows();
    if (rows.isEmpty() || isComparing())
        return;
    QMenu menu(this);
    auto add = [&](const QString& text, SyncAction action) {
        QAction* a = menu.addAction(text, this, [this, action] { setSelectedAction(action); });
        a->setEnabled(std::any_of(rows.cbegin(), rows.cend(), [this, action](int row) {
            return isSyncActionValid(m_model->plan().items[row], action);
        }));
    };
    add(tr("Copy to the &Right"), SyncAction::CopyToRight);
    add(tr("Copy to the &Left"), SyncAction::CopyToLeft);
    add(tr("Delete on the Ri&ght"), SyncAction::DeleteRight);
    add(tr("Delete on the L&eft"), SyncAction::DeleteLeft);
    menu.addSeparator();
    add(tr("S&kip"), SyncAction::None);
    menu.addAction(tr("Back to the Proposed &Action"), this, &SyncDialog::resetSelectedActions);
    menu.exec(m_view->viewport()->mapToGlobal(pos));
}

bool SyncDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_view && event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if ((key->key() == Qt::Key_Space || key->key() == Qt::Key_Insert) &&
            key->modifiers() == Qt::NoModifier) {
            toggleSelected();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void SyncDialog::accept()
{
    if (isComparing() || !m_model->hasPlan() || m_stale)
        return;
    const SyncSummary s = summarizeSync(m_model->plan());
    if (!s.hasWork())
        return;
    const int deletions = s.deleteLeft + s.deleteRight;
    if (deletions > 0) {
        const auto answer =
            QMessageBox::question(this, windowTitle(),
                                  tr("The synchronization deletes %n item(s) (folders with everything in "
                                     "them). Deleted files cannot "
                                     "be restored unless the bucket keeps versions. Continue?",
                                     nullptr, deletions),
                                  QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes)
            return;
    }
    QSettings settings;
    save(settings, options());
    QDialog::accept();
}

void SyncDialog::done(int result)
{
    stopCompare();
    QDialog::done(result);
}

SyncOptions SyncDialog::load(QSettings& settings)
{
    SyncOptions o;
    settings.beginGroup(QStringLiteral("sync"));
    o.direction = syncDirectionFromName(settings.value(QStringLiteral("direction")).toString());
    o.deleteExtraneous = settings.value(QStringLiteral("mirror"), o.deleteExtraneous).toBool();
    o.compare.compareTime = settings.value(QStringLiteral("time"), o.compare.compareTime).toBool();
    o.compare.timeToleranceSecs =
        settings.value(QStringLiteral("toleranceSecs"), o.compare.timeToleranceSecs).toInt();
    o.compare.compareContent = settings.value(QStringLiteral("content"), o.compare.compareContent).toBool();
    o.include = settings.value(QStringLiteral("include")).toStringList();
    o.exclude = settings.value(QStringLiteral("exclude")).toStringList();
    settings.endGroup();
    return o;
}

void SyncDialog::save(QSettings& settings, const SyncOptions& options)
{
    settings.beginGroup(QStringLiteral("sync"));
    settings.setValue(QStringLiteral("direction"), syncDirectionName(options.direction));
    settings.setValue(QStringLiteral("mirror"), options.deleteExtraneous);
    settings.setValue(QStringLiteral("time"), options.compare.compareTime);
    settings.setValue(QStringLiteral("toleranceSecs"), options.compare.timeToleranceSecs);
    settings.setValue(QStringLiteral("content"), options.compare.compareContent);
    settings.setValue(QStringLiteral("include"), options.include);
    settings.setValue(QStringLiteral("exclude"), options.exclude);
    settings.endGroup();
}

} // namespace s3fm
