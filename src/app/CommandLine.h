#pragma once

#include "connections/ConnectionProfile.h"
#include "core/Error.h"
#include "core/Location.h"

#include <QList>
#include <QStringList>

namespace s3fm {

// Command line of the program (task 10.9):
//
//   s3fm [options] [left] [right]
//
// `left` opens in the left panel, `right` in the right one (also -l/--left, -r/--right).
// Locations are local folders or files (relative to the working directory, ~ for home,
// file:// URLs), s3://bucket/prefix (bucket on the connection named by -c/--connection,
// else the first AWS connection, else the first one), s3://<connection-id>/<bucket>/<key>,
// or https:// URLs of S3 buckets and objects. A file or object opens its folder with it
// selected. -t/--new-tab opens them in new tabs instead of replacing the restored ones.
struct CommandLine
{
    enum class Outcome
    {
        Run,   // start the program
        Exit,  // print `message` (help, version) and exit with 0
        Error, // print `message` and exit with 2
    };

    Outcome outcome = Outcome::Run;
    QString message;
    QString left;
    QString right;
    QString connection;
    bool newTab = false;
};

// `arguments` as QCoreApplication::arguments() gives them (program name first).
CommandLine parseCommandLine(const QStringList& arguments);

// Turns one location argument into a Location (see above). Local paths must exist; S3
// addresses are checked when the panel opens them. `connection` is a connection name or id
// (empty: the default rules).
Result<Location> resolveStartupLocation(const QString& argument, const QString& connection,
                                        const QList<ConnectionProfile>& profiles, const QString& workingDirectory);

} // namespace s3fm
