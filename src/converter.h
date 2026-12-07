#pragma once
#include <QString>

namespace Converter {
struct Result {
    bool ok = false;
    bool kept = false;   // the original file was kept because the converted one would have been larger
    qint64 size = 0;
    QString error;
};
// level: 1 (most degraded, min. 720p) ... 10 (best, original size)
Result run(const QString &src, const QString &dst, int level);
// Estimate: really encodes the image (in memory) but writes no file. Uses the default output format.
Result estimate(const QString &src, int level);
QString defaultExt(const QString &src);   // e.g. ".jpg"
QString saveFilter();                     // file filter for the save dialog
bool isImageName(const QString &name);
}
