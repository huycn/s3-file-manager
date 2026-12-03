#include "providers/s3/AwsSdk.h"

#include "core/Logging.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <aws/core/Aws.h>
#include <aws/core/utils/logging/LogLevel.h>

#include <cstdio>

namespace s3fm {

struct AwsSdkGuard::Impl
{
    Aws::SDKOptions options;
    QByteArray logPrefix; // options.loggingOptions.defaultLogPrefix points here
};

AwsSdkGuard::AwsSdkGuard() : d(std::make_unique<Impl>())
{
    d->options.loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Off;
    if (qEnvironmentVariableIsSet("S3FM_AWS_TRACE")) {
        // The trace has request headers: signatures, session tokens and SSE-C keys. Write it
        // to a new private folder instead of the working directory, and say where.
        QTemporaryDir dir(QDir::tempPath() + QStringLiteral("/s3fm-aws-trace-XXXXXX"));
        if (dir.isValid()) {
            dir.setAutoRemove(false);
            d->logPrefix = QFile::encodeName(dir.filePath(QStringLiteral("aws_sdk_")));
            d->options.loggingOptions.defaultLogPrefix = d->logPrefix.constData();
            d->options.loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Trace;
            std::fprintf(stderr, "AWS SDK trace log (contains secrets): %s\n", qPrintable(dir.path()));
        }
    }
    Aws::InitAPI(d->options);
    qCDebug(lcS3) << "AWS SDK initialised";
}

AwsSdkGuard::~AwsSdkGuard()
{
    Aws::ShutdownAPI(d->options);
    qCDebug(lcS3) << "AWS SDK shut down";
}

} // namespace s3fm
