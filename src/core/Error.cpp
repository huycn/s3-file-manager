#include "core/Error.h"

#include <QCoreApplication>
#include <QStringList>

namespace s3fm {

namespace {
struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::Error)
};
} // namespace

QString errorCodeName(ErrorCode code)
{
    switch (code) {
    case ErrorCode::Unknown:
        return QStringLiteral("Unknown");
    case ErrorCode::NotFound:
        return QStringLiteral("NotFound");
    case ErrorCode::AccessDenied:
        return QStringLiteral("AccessDenied");
    case ErrorCode::AlreadyExists:
        return QStringLiteral("AlreadyExists");
    case ErrorCode::NotEmpty:
        return QStringLiteral("NotEmpty");
    case ErrorCode::InvalidArgument:
        return QStringLiteral("InvalidArgument");
    case ErrorCode::Network:
        return QStringLiteral("Network");
    case ErrorCode::Timeout:
        return QStringLiteral("Timeout");
    case ErrorCode::Cancelled:
        return QStringLiteral("Cancelled");
    case ErrorCode::Unsupported:
        return QStringLiteral("Unsupported");
    case ErrorCode::Io:
        return QStringLiteral("Io");
    case ErrorCode::Authentication:
        return QStringLiteral("Authentication");
    case ErrorCode::Conflict:
        return QStringLiteral("Conflict");
    case ErrorCode::Throttled:
        return QStringLiteral("Throttled");
    }
    return QStringLiteral("Unknown");
}

Error Error::make(ErrorCode code, QString message, QString detail)
{
    Error e;
    e.code = code;
    e.message = std::move(message);
    e.detail = std::move(detail);
    e.retryable = code == ErrorCode::Network || code == ErrorCode::Timeout || code == ErrorCode::Throttled;
    return e;
}

Error Error::cancelled()
{
    return make(ErrorCode::Cancelled, Tr::tr("Operation cancelled"));
}

QString Error::toString() const
{
    QString text = message.isEmpty() ? errorCodeName(code) : message;
    if (!detail.isEmpty())
        text += QStringLiteral(" (%1)").arg(detail);
    if (!requestId.isEmpty())
        text += QStringLiteral(" [request id: %1]").arg(requestId);
    return text;
}

QString Error::technicalDetails() const
{
    QStringList lines;
    lines.push_back(Tr::tr("Error: %1").arg(errorCodeName(code)));
    if (!detail.isEmpty())
        lines.push_back(Tr::tr("Details: %1").arg(detail));
    if (!requestId.isEmpty())
        lines.push_back(Tr::tr("Request ID: %1").arg(requestId));
    if (!extendedRequestId.isEmpty())
        lines.push_back(Tr::tr("Extended request ID: %1").arg(extendedRequestId));
    return lines.join(u'\n');
}

QString errorHint(const Error& error)
{
    if (!error.hint.isEmpty())
        return error.hint;
    switch (error.code) {
    case ErrorCode::NotFound:
        return Tr::tr("It may have been moved or deleted. Refresh the panel (Ctrl+R) and try again.");
    case ErrorCode::AccessDenied:
        return Tr::tr("Check the permissions of the file or folder, or of the connection's credentials.");
    case ErrorCode::AlreadyExists:
        return Tr::tr("Choose another name, or delete or rename the existing item first.");
    case ErrorCode::NotEmpty:
        return Tr::tr("Delete or move its contents first.");
    case ErrorCode::Network:
        return Tr::tr("Check the network connection, the endpoint address of the connection and any proxy, "
                      "then try again.");
    case ErrorCode::Timeout:
        return Tr::tr("The network or the server is slow. Try again; for large files lower the number of "
                      "parallel transfers in Transfers > Transfer Settings.");
    case ErrorCode::Io:
        return Tr::tr("Check that the disk is available, not full and writable.");
    case ErrorCode::Authentication:
        return Tr::tr("Check the credentials in Connections > Manage Connections.");
    case ErrorCode::Throttled:
        return Tr::tr("Wait a moment and try again, or lower the number of parallel transfers in "
                      "Transfers > Transfer Settings.");
    case ErrorCode::Unknown:
    case ErrorCode::InvalidArgument:
    case ErrorCode::Cancelled:
    case ErrorCode::Unsupported:
    case ErrorCode::Conflict:
        break;
    }
    return {};
}

} // namespace s3fm
