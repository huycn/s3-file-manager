// Stands in for a crashing s3fm in tst_privatefiles: makes a PrivateTempDir with the
// prefix and root given as arguments, prints its path and exits without cleaning up.

#include "core/PrivateFiles.h"

#include <QCoreApplication>

#include <cstdio>
#include <cstdlib>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    if (argc != 3)
        return 2;
    const s3fm::PrivateTempDir dir(QString::fromLocal8Bit(argv[1]), QString::fromLocal8Bit(argv[2]));
    if (!dir.isValid())
        return 1;
    std::fputs(qPrintable(dir.path()), stdout);
    std::fflush(stdout);
    std::_Exit(0); // no destructors: the folder and its lock file stay behind
}
