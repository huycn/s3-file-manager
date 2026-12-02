#include "providers/s3/S3Errors.h"

#include "providers/s3/AwsConvert.h"

#include <QCoreApplication>

#include <utility>

namespace s3fm::aws {

namespace {
// Translation context for this file. Q_DECLARE_TR_FUNCTIONS (not a plain helper)
// lets lupdate file every Tr::tr() call under this context, wherever it is called from.
struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::S3Errors)
};
} // namespace

Error toError(const Aws::Client::AWSError<Aws::S3::S3Errors>& error)
{
    using Aws::S3::S3Errors;
    const QString name = fromAws(error.GetExceptionName());
    const QString sdkMessage = fromAws(error.GetMessage());
    const int http = static_cast<int>(error.GetResponseCode());
    const auto& headers = error.GetResponseHeaders();
    const auto header = [&headers](const char* key) {
        const auto it = headers.find(key);
        return it == headers.end() ? QString() : fromAws(it->second);
    };
    const QString bucketRegion = header("x-amz-bucket-region");

    ErrorCode code = ErrorCode::Unknown;
    QString message;
    QString hint;

    if (name == u"InvalidAccessKeyId" || name == u"SignatureDoesNotMatch" || name == u"ExpiredToken" ||
        name == u"InvalidToken" || name == u"TokenRefreshRequired" ||
        error.GetErrorType() == S3Errors::INVALID_ACCESS_KEY_ID ||
        error.GetErrorType() == S3Errors::SIGNATURE_DOES_NOT_MATCH ||
        error.GetErrorType() == S3Errors::UNRECOGNIZED_CLIENT ||
        error.GetErrorType() == S3Errors::MISSING_AUTHENTICATION_TOKEN ||
        error.GetErrorType() == S3Errors::INVALID_CLIENT_TOKEN_ID) {
        code = ErrorCode::Authentication;
        if (name == u"ExpiredToken" || name == u"TokenRefreshRequired" || name == u"InvalidToken") {
            message = Tr::tr("The session credentials have expired");
            hint = Tr::tr("For an AWS SSO profile sign in again (aws sso login --profile <name>); otherwise "
                          "renew the session token in Connections > Manage Connections. Then refresh.");
        } else {
            message = Tr::tr("Authentication failed: check the access key and secret");
            hint = Tr::tr("Correct the access key and secret in Connections > Manage Connections; "
                          "Test Connection there checks them.");
        }
    } else if (name == u"RequestTimeTooSkewed" || error.GetErrorType() == S3Errors::REQUEST_TIME_TOO_SKEWED) {
        code = ErrorCode::Authentication;
        message = Tr::tr("The computer's clock differs too much from the server's time");
        hint = Tr::tr("Set the system clock to the correct time (turn on automatic time synchronization).");
    } else if (error.GetErrorType() == S3Errors::NO_SUCH_KEY || name == u"NoSuchKey") {
        code = ErrorCode::NotFound;
        message = Tr::tr("The object does not exist");
    } else if (error.GetErrorType() == S3Errors::NO_SUCH_BUCKET || name == u"NoSuchBucket") {
        code = ErrorCode::NotFound;
        message = Tr::tr("The bucket does not exist");
        hint = Tr::tr("Check the bucket name; the bucket may have been deleted. Refresh the bucket list.");
    } else if (error.GetErrorType() == S3Errors::NO_SUCH_UPLOAD || name == u"NoSuchUpload") {
        code = ErrorCode::NotFound;
        message = Tr::tr("The multipart upload does not exist");
    } else if (name == u"InvalidObjectState") { // archived (Glacier, Deep Archive): sent as 403
        code = ErrorCode::Conflict;
        message =
            Tr::tr("The object is archived; request a restore (S3 > Restore from Archive) and wait until "
                   "it is available");
    } else if (error.GetErrorType() == S3Errors::ACCESS_DENIED || name == u"AccessDenied" || http == 403) {
        code = ErrorCode::AccessDenied;
        message = Tr::tr("Access denied");
        if (sdkMessage.contains(QStringLiteral("kms"), Qt::CaseInsensitive))
            hint = Tr::tr("The object is encrypted with a KMS key these credentials may not use. Ask for "
                          "kms:Decrypt (and kms:GenerateDataKey for uploads) on that key.");
        else
            hint =
                Tr::tr("These credentials lack a permission for this action, or a bucket policy denies it. "
                       "Ask the bucket owner and give them the request ID below.");
    } else if (error.GetErrorType() == S3Errors::BUCKET_ALREADY_EXISTS ||
               error.GetErrorType() == S3Errors::BUCKET_ALREADY_OWNED_BY_YOU) {
        code = ErrorCode::AlreadyExists;
        message = Tr::tr("The bucket already exists");
        hint = Tr::tr("Bucket names are global on AWS: choose another name.");
    } else if (name == u"BucketNotEmpty") {
        code = ErrorCode::NotEmpty;
        message = Tr::tr("The bucket is not empty");
    } else if (name == u"SlowDown" || error.GetErrorType() == S3Errors::THROTTLING ||
               error.GetErrorType() == S3Errors::SLOW_DOWN || http == 503 || http == 429) {
        code = ErrorCode::Throttled;
        message = Tr::tr("The service is throttling requests; try again later");
    } else if (error.GetErrorType() == S3Errors::NETWORK_CONNECTION) {
        code = ErrorCode::Network;
        message = Tr::tr("Network error: could not reach the endpoint");
    } else if (error.GetErrorType() == S3Errors::REQUEST_TIMEOUT || name == u"RequestTimeout") {
        code = ErrorCode::Timeout;
        message = Tr::tr("The request timed out");
    } else if (name == u"PermanentRedirect" || name == u"AuthorizationHeaderMalformed" || http == 301) {
        code = ErrorCode::InvalidArgument;
        message = Tr::tr("The bucket is in a different region than the one configured");
        hint = bucketRegion.isEmpty()
                   ? Tr::tr("Set the bucket's region in Connections > Manage Connections.")
                   : Tr::tr("The bucket is in %1. Set that region in Connections > Manage Connections.")
                         .arg(bucketRegion);
    } else if (name == u"NotImplemented" || http == 501) {
        code = ErrorCode::Unsupported;
        message = Tr::tr("The service does not support this operation");
        hint = Tr::tr("This S3-compatible service does not offer the feature.");
    } else if (http == 404) {
        code = ErrorCode::NotFound;
        message = Tr::tr("Not found");
    } else if (http == 400 || error.GetErrorType() == S3Errors::INVALID_PARAMETER_VALUE ||
               error.GetErrorType() == S3Errors::INVALID_PARAMETER_COMBINATION ||
               error.GetErrorType() == S3Errors::MALFORMED_QUERY_STRING) {
        code = ErrorCode::InvalidArgument;
        message = Tr::tr("The request was rejected as invalid");
    } else {
        message = Tr::tr("S3 request failed");
    }

    QString detail = name.isEmpty() ? QString() : name;
    if (http > 0)
        detail += (detail.isEmpty() ? QString() : QStringLiteral(", ")) + QStringLiteral("HTTP %1").arg(http);
    if (!sdkMessage.isEmpty() && sdkMessage != name)
        detail += (detail.isEmpty() ? QString() : QStringLiteral(": ")) + sdkMessage;

    Error e = Error::make(code, message, detail);
    e.hint = std::move(hint);
    e.requestId = fromAws(error.GetRequestId());
    if (e.requestId.isEmpty())
        e.requestId = header("x-amz-request-id");
    e.extendedRequestId = header("x-amz-id-2");
    if (error.ShouldRetry())
        e.retryable = true;
    return e;
}

} // namespace s3fm::aws
