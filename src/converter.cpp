#include "converter.h"
#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QRegularExpression>

namespace Converter {
namespace {
struct Level { int side; int quality; };   // short side in px (0 = original), quality
const Level LV[10] = {{720,20},{720,35},{900,40},{1080,50},{1080,65},{1440,72},{1440,80},{2160,85},{2160,92},{0,98}};

QString fmtOf(const QString &path) {
    const QString s = QFileInfo(path).suffix().toLower();
    if (s == "jpeg") return "jpg";
    if (s == "tif") return "tiff";
    return s;
}
void posterize(QImage &img, int q) {
    if (q >= 95) return;
    const int k = q >= 85 ? 4 : q >= 65 ? 8 : q >= 45 ? 16 : 32;
    img = img.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        QRgb *p = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const QRgb c = p[x];
            auto f = [k](int v) { return qMin(255, ((v + k / 2) / k) * k); };
            p[x] = qRgba(f(qRed(c)), f(qGreen(c)), f(qBlue(c)), qAlpha(c));
        }
    }
}
}

bool isImageName(const QString &name) {
    static const QRegularExpression re(R"(\.(jpe?g|png|webp|avif|gif|bmp|tiff?|svg|heic|heif)$)",
                                       QRegularExpression::CaseInsensitiveOption);
    return re.match(name).hasMatch();
}

QString defaultExt(const QString &src) {
    const QString f = fmtOf(src);
    const QString e = QFileInfo(src).suffix();
    if (f == "jpg" || f == "png" || f == "webp" || f == "tiff") return "." + e;
    if (f == "svg") return ".png";
    return ".jpg";
}

QString saveFilter() {
    const auto sup = QImageWriter::supportedImageFormats();
    QStringList ext = {"*.jpg", "*.jpeg", "*.png"};
    if (sup.contains("webp")) ext << "*.webp";
    if (sup.contains("tiff")) ext << "*.tiff" << "*.tif";
    return QString("Images (%1)").arg(ext.join(' '));
}

struct Encoded { QByteArray bytes; bool resized = false; QString error; };

static Encoded encode(const QString &src, const QString &f, int level) {
    Encoded e;
    level = qBound(1, level, 10);
    const Level lv = LV[level - 1];

    QImageReader rd(src);
    rd.setAutoTransform(true);
    QImage img = rd.read();
    if (img.isNull()) { e.error = rd.errorString(); return e; }

    const int s = qMin(img.width(), img.height());
    if (lv.side && s > lv.side) {
        const int w = qRound(double(img.width()) * lv.side / s);
        const int h = qRound(double(img.height()) * lv.side / s);
        img = img.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        e.resized = true;
    }

    QBuffer buf(&e.bytes);
    buf.open(QIODevice::WriteOnly);
    QImageWriter wr(&buf, f == "jpg" ? QByteArray("jpeg") : f.toLatin1());
    if (f == "jpg") {
        if (img.hasAlphaChannel()) {
            QImage bg(img.size(), QImage::Format_RGB32);
            bg.fill(Qt::white);
            QPainter p(&bg);
            p.drawImage(0, 0, img);
            p.end();
            img = bg;
        }
        wr.setQuality(lv.quality);
    } else if (f == "webp") {
        wr.setQuality(lv.quality);
    } else if (f == "png") {
        posterize(img, lv.quality);
    } else if (f == "tiff") {
        posterize(img, lv.quality);
        wr.setCompression(1);   // LZW
    } else {
        e.error = "Unsupported output format: " + f;
        return e;
    }
    if (!wr.write(img)) e.error = wr.errorString();
    return e;
}

Result estimate(const QString &src, int level) {
    Result res;
    const QString f = fmtOf(defaultExt(src));
    const Encoded e = encode(src, f, level);
    if (!e.error.isEmpty()) { res.error = e.error; return res; }
    const qint64 orig = QFileInfo(src).size();
    res.kept = fmtOf(src) == f && !e.resized && e.bytes.size() >= orig;
    res.size = res.kept ? orig : e.bytes.size();
    res.ok = true;
    return res;
}

Result run(const QString &src, const QString &dst, int level) {
    Result res;
    const QString f = fmtOf(dst);
    const Encoded e = encode(src, f, level);
    if (!e.error.isEmpty()) { res.error = e.error; return res; }
    const QByteArray &bytes = e.bytes;

    // Same format, not resized and the result is not smaller: keep the original file.
    const qint64 origSize = QFileInfo(src).size();
    res.kept = fmtOf(src) == f && !e.resized && bytes.size() >= origSize;
    if (res.kept) {
        if (QFileInfo(src).canonicalFilePath() != QFileInfo(dst).canonicalFilePath()) {
            QFile::remove(dst);
            if (!QFile::copy(src, dst)) { res.error = "Cannot write " + dst; return res; }
        }
        res.size = origSize;
    } else {
        QFile out(dst);
        if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size()) {
            res.error = "Cannot write " + dst + ": " + out.errorString();
            return res;
        }
        res.size = bytes.size();
    }
    res.ok = true;
    return res;
}
}
