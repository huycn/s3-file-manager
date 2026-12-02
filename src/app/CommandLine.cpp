#include "app/CommandLine.h"

#include "connections/AddressResolver.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QUrl>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::CommandLine)
};

bool isRemote(const QString& text)
{
    return text.startsWith(QStringLiteral("s3:"), Qt::CaseInsensitive) ||
           text.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive) ||
           text.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive);
}

} // namespace

CommandLine parseCommandLine(const QStringList& arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(Tr::tr("Dual-panel file manager for Amazon S3 and S3-compatible storage."));
    const QCommandLineOption help = parser.addHelpOption();
    const QCommandLineOption version = parser.addVersionOption();
    const QCommandLineOption left({QStringLiteral("l"), QStringLiteral("left")},
                                  Tr::tr("Open <location> in the left panel."), QStringLiteral("location"));
    const QCommandLineOption right({QStringLiteral("r"), QStringLiteral("right")},
                                   Tr::tr("Open <location> in the right panel."), QStringLiteral("location"));
    const QCommandLineOption newTab({QStringLiteral("t"), QStringLiteral("new-tab")},
                                    Tr::tr("Open the locations in new tabs, keeping the tabs of the last session."));
    const QCommandLineOption connection(
        {QStringLiteral("c"), QStringLiteral("connection")},
        Tr::tr("Connection (name or id) for s3://bucket/… addresses that do not name one."), QStringLiteral("name"));
    parser.addOptions({left, right, newTab, connection});
    parser.addPositionalArgument(
        QStringLiteral("left"),
        Tr::tr("Location for the left panel: a local folder or file, s3://bucket/prefix, "
               "s3://<connection>/<bucket>/<prefix>, or an https:// URL of an S3 bucket or object."),
        QStringLiteral("[left]"));
    parser.addPositionalArgument(QStringLiteral("right"), Tr::tr("Location for the right panel."),
                                 QStringLiteral("[right]"));

    CommandLine out;
    if (!parser.parse(arguments)) {
        out.outcome = CommandLine::Outcome::Error;
        out.message = parser.errorText();
        return out;
    }
    if (parser.isSet(help) || parser.isSet(QStringLiteral("help-all"))) {
        out.outcome = CommandLine::Outcome::Exit;
        out.message = parser.helpText();
        return out;
    }
    if (parser.isSet(version)) {
        out.outcome = CommandLine::Outcome::Exit;
        out.message = QStringLiteral("%1 %2").arg(QCoreApplication::applicationName(),
                                                  QCoreApplication::applicationVersion());
        return out;
    }
    QStringList positional = parser.positionalArguments();
    out.left = parser.value(left);
    out.right = parser.value(right);
    if (out.left.isEmpty() && !positional.isEmpty())
        out.left = positional.takeFirst();
    if (out.right.isEmpty() && !positional.isEmpty())
        out.right = positional.takeFirst();
    if (!positional.isEmpty()) {
        out.outcome = CommandLine::Outcome::Error;
        out.message = Tr::tr("Too many locations: %1").arg(positional.join(QStringLiteral(" ")));
        return out;
    }
    out.connection = parser.value(connection);
    out.newTab = parser.isSet(newTab);
    return out;
}

Result<Location> resolveStartupLocation(const QString& argument, const QString& connection,
                                        const QList<ConnectionProfile>& profiles, const QString& workingDirectory)
{
    const QString text = argument.trimmed();
    if (text.isEmpty())
        return Error::make(ErrorCode::InvalidArgument, Tr::tr("Empty location"));

    if (isRemote(text)) {
        Location current;
        if (!connection.isEmpty()) {
            for (const ConnectionProfile& p : profiles) {
                if (p.id == connection || p.name.compare(connection, Qt::CaseInsensitive) == 0) {
                    current = Location::s3(p.id);
                    break;
                }
            }
            if (!current.isValid())
                return Error::make(ErrorCode::NotFound, Tr::tr("No connection named \"%1\"").arg(connection));
        }
        // "S3://" and "s3:/x" as some tools print them.
        QString normalized = text;
        if (normalized.startsWith(QStringLiteral("s3:"), Qt::CaseInsensitive)) {
            QString rest = normalized.mid(3);
            while (rest.startsWith(u'/'))
                rest.remove(0, 1);
            normalized = QStringLiteral("s3://") + rest;
        }
        const Location l = resolveAddress(normalized, current, profiles);
        if (l.isValid())
            return l;
        if (profiles.isEmpty())
            return Error::make(ErrorCode::NotFound,
                               Tr::tr("%1 needs an S3 connection; add one in Connections > Manage Connections.")
                                   .arg(text));
        return Error::make(ErrorCode::InvalidArgument, Tr::tr("Not an S3 address: %1").arg(text));
    }

    QString path = text;
    if (path.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
        const QUrl url(path);
        if (!url.isLocalFile())
            return Error::make(ErrorCode::InvalidArgument, Tr::tr("Not a local file URL: %1").arg(text));
        path = url.toLocalFile();
    } else if (!QDir::isAbsolutePath(path) && path != u"~" && !path.startsWith(QStringLiteral("~/"))) {
        path = QDir(workingDirectory).absoluteFilePath(path);
    }
    const Location l = Location::local(path);
    if (!l.isValid())
        return Error::make(ErrorCode::InvalidArgument, Tr::tr("Invalid location: %1").arg(text));
    if (!l.localPath().isEmpty() && !QFileInfo::exists(l.localPath()))
        return Error::make(ErrorCode::NotFound, Tr::tr("No such file or folder: %1").arg(l.displayString()));
    return l;
}

} // namespace s3fm
