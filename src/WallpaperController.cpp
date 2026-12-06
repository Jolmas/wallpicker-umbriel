#include "WallpaperController.h"


#include <QCryptographicHash>
#include <QDBusInterface>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QRegion>
#include <QScreen>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThread>
#include <QUrl>
#include <QtConcurrent>

#ifdef HAVE_LIBHEIF
#include <libheif/heif.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace {

const QSet<QString> kVideoExts = {
    QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("webm"), QStringLiteral("mov"),
    QStringLiteral("avi"), QStringLiteral("m4v"), QStringLiteral("flv"), QStringLiteral("ts"),
    QStringLiteral("ogv"), QStringLiteral("wmv")
};
const QSet<QString> kImageExts = {
    QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("webp"),
    QStringLiteral("gif"), QStringLiteral("bmp"), QStringLiteral("tga"), QStringLiteral("avif"),
    QStringLiteral("jxl"), QStringLiteral("jfif"), QStringLiteral("tif"), QStringLiteral("tiff"),
    QStringLiteral("svg"), QStringLiteral("heic"), QStringLiteral("heif")
};
// Formats most wallpaper daemons cannot load directly. When applying one of
// these we hand the backend a cached JPEG rendering instead.
const QSet<QString> kConvertForApplyExts = {
    QStringLiteral("heic"), QStringLiteral("heif"), QStringLiteral("avif"), QStringLiteral("jxl"),
    QStringLiteral("jfif"), QStringLiteral("tga"), QStringLiteral("tif"), QStringLiteral("tiff"),
    QStringLiteral("svg")
};

QString configDirPath() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return (base.isEmpty() ? (QDir::homePath() + QStringLiteral("/.config")) : base) + QStringLiteral("/umbriel-wallpicker");
}

QString configFilePath() {
    return configDirPath() + QStringLiteral("/config.json");
}

QString cacheDirPath() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    return (base.isEmpty() ? (QDir::homePath() + QStringLiteral("/.cache")) : base) + QStringLiteral("/umbriel-wallpicker");
}

QString thumbsDirPath() {
    return cacheDirPath() + QStringLiteral("/thumbs");
}

QString previewsDirPath() {
    return cacheDirPath() + QStringLiteral("/previews");
}

QString indexFilePath() {
    return cacheDirPath() + QStringLiteral("/index.json");
}

QString lastSelectedPathFile() {
    return cacheDirPath() + QStringLiteral("/last_selected.txt");
}

QString titleCase(const QString &raw) {
    QString s = raw;
    s.replace(QLatin1Char('-'), QLatin1Char(' '));
    s.replace(QLatin1Char('_'), QLatin1Char(' '));
    QStringList words = s.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (QString &w : words) {
        if (!w.isEmpty()) {
            w[0] = w[0].toUpper();
        }
    }
    return words.join(QLatin1Char(' '));
}

#ifdef HAVE_LIBHEIF
bool isHeifPath(const QString &path) {
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QStringLiteral("heic") || ext == QStringLiteral("heif");
}
#endif

bool isSvgPath(const QString &path) {
    return QFileInfo(path).suffix().compare(QStringLiteral("svg"), Qt::CaseInsensitive) == 0;
}

bool needsBackendConversion(const QString &path) {
    return kConvertForApplyExts.contains(QFileInfo(path).suffix().toLower());
}

QSize wallpaperRenderTarget() {
    if (const QScreen *screen = QGuiApplication::primaryScreen()) {
        const QSize s = screen->size();
        if (s.isValid() && s.width() > 0)
            return s;
    }
    return QSize(3840, 2160);
}

#ifdef HAVE_LIBHEIF
QImage decodeHeifWithLibheif(const QString &src) {
    const QByteArray path = QFile::encodeName(src);
    heif_context *ctx = heif_context_alloc();
    if (!ctx)
        return {};

    QImage out;
    heif_image_handle *handle = nullptr;
    heif_image *image = nullptr;

    do {
        heif_error err = heif_context_read_from_file(ctx, path.constData(), nullptr);
        if (err.code != heif_error_Ok)
            break;
        err = heif_context_get_primary_image_handle(ctx, &handle);
        if (err.code != heif_error_Ok)
            break;
        err = heif_decode_image(handle, &image, heif_colorspace_RGB, heif_chroma_interleaved_RGBA, nullptr);
        if (err.code != heif_error_Ok)
            break;

        const int w = heif_image_get_width(image, heif_channel_interleaved);
        const int h = heif_image_get_height(image, heif_channel_interleaved);
        int stride = 0;
        const uint8_t *data = heif_image_get_plane_readonly(image, heif_channel_interleaved, &stride);
        if (!data || w <= 0 || h <= 0 || stride < w * 4)
            break;

        out = QImage(w, h, QImage::Format_RGBA8888);
        for (int y = 0; y < h; ++y) {
            std::memcpy(out.scanLine(y), data + static_cast<size_t>(y) * stride, static_cast<size_t>(w) * 4);
        }
        out.setDevicePixelRatio(1.0);
    } while (false);

    if (image)
        heif_image_release(image);
    if (handle)
        heif_image_handle_release(handle);
    heif_context_free(ctx);
    return out;
}
#endif

QImage decodeWithExternalTool(const QString &src) {
    const QString ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (!ffmpeg.isEmpty()) {
        QTemporaryDir dir;
        if (dir.isValid()) {
            const QString out = dir.path() + QStringLiteral("/decoded.png");
            const QStringList args = {
                QStringLiteral("-y"), QStringLiteral("-i"), src,
                QStringLiteral("-frames:v"), QStringLiteral("1"),
                QStringLiteral("-loglevel"), QStringLiteral("error"),
                out
            };
            if (QProcess::execute(ffmpeg, args) == 0) {
                QImage img(out);
                if (!img.isNull())
                    return img;
            }
        }
    }

    const QString heifConvert = QStandardPaths::findExecutable(QStringLiteral("heif-convert"));
    if (!heifConvert.isEmpty()) {
        QTemporaryDir dir;
        if (dir.isValid()) {
            const QString out = dir.path() + QStringLiteral("/decoded.png");
            const QStringList args = {src, out};
            if (QProcess::execute(heifConvert, args) == 0) {
                QImage img(out);
                if (!img.isNull())
                    return img;
            }
        }
    }

    for (const QString &tool : {QStringLiteral("magick"), QStringLiteral("convert")}) {
        const QString exe = QStandardPaths::findExecutable(tool);
        if (exe.isEmpty())
            continue;
        QTemporaryDir dir;
        if (!dir.isValid())
            continue;
        const QString out = dir.path() + QStringLiteral("/decoded.png");
        const QStringList args = {src, out};
        if (QProcess::execute(exe, args) == 0) {
            QImage img(out);
            if (!img.isNull())
                return img;
        }
    }

    return {};
}

// Decode through Qt first (honouring EXIF/HEIF orientation), then fall back to
// libheif and finally to common command-line decoders so HEIC works even when
// the Qt HEIF image plugin is not installed.
QImage loadImageSmart(const QString &src, const QSize &renderTarget = {}) {
    QImageReader reader(src);
    reader.setAutoTransform(true);
    if (renderTarget.isValid() && isSvgPath(src)) {
        const QSize intrinsic = reader.size();
        if (intrinsic.isValid() && intrinsic.width() > 0) {
            reader.setScaledSize(intrinsic.scaled(renderTarget, Qt::KeepAspectRatioByExpanding));
        }
    }
    if (reader.canRead()) {
        const QImage img = reader.read();
        if (!img.isNull())
            return img;
    }

#ifdef HAVE_LIBHEIF
    if (isHeifPath(src)) {
        const QImage img = decodeHeifWithLibheif(src);
        if (!img.isNull())
            return img;
    }
#endif

    return decodeWithExternalTool(src);
}

// Wallpaper backends (awww/swww/swaybg/...) generally cannot read HEIC/HEIF,
// AVIF, JPEG XL, TIFF, TGA, SVG or JFIF. Generate and cache a JPEG copy so
// applying those wallpapers still works.
QString cachedDecodableImage(const QString &src, qint64 mtime) {
    if (!needsBackendConversion(src))
        return src;

    const QString key = src + QLatin1Char('\n') + QString::number(mtime);
    const QByteArray sha = QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
    const QString dir = cacheDirPath() + QStringLiteral("/converted");
    const QString dest = dir + QLatin1Char('/') + QString::fromLatin1(sha) + QStringLiteral(".jpg");

    if (QFileInfo(dest).size() > 0)
        return dest;

    const QImage img = loadImageSmart(src, wallpaperRenderTarget());
    if (img.isNull())
        return src;

    QDir().mkpath(dir);
    const QString tmp = dest + QStringLiteral(".tmp");
    if (img.save(tmp, "JPEG", 95) && QFile::rename(tmp, dest))
        return dest;
    QFile::remove(tmp);
    return src;
}

} // namespace

QVariantMap WallpaperItem::toVariantMap() const {
    return {
        {QStringLiteral("path"), path},
        {QStringLiteral("uri"), uri},
        {QStringLiteral("thumb"), thumb},
        {QStringLiteral("thumbUri"), thumbUri},
        {QStringLiteral("preview"), preview},
        {QStringLiteral("previewUri"), previewUri},
        {QStringLiteral("title"), title},
        {QStringLiteral("filename"), filename},
        {QStringLiteral("category"), category},
        {QStringLiteral("kind"), kind},
        {QStringLiteral("isVideo"), isVideo},
        {QStringLiteral("colorBucket"), colorBucket},
        {QStringLiteral("accent"), accent},
    };
}

QJsonObject WallpaperItem::toJson() const {
    return {
        {QStringLiteral("path"), path},
        {QStringLiteral("uri"), uri},
        {QStringLiteral("thumb"), thumb},
        {QStringLiteral("thumbUri"), thumbUri},
        {QStringLiteral("preview"), preview},
        {QStringLiteral("previewUri"), previewUri},
        {QStringLiteral("title"), title},
        {QStringLiteral("filename"), filename},
        {QStringLiteral("category"), category},
        {QStringLiteral("kind"), kind},
        {QStringLiteral("isVideo"), isVideo},
        {QStringLiteral("colorBucket"), colorBucket},
        {QStringLiteral("accent"), accent},
        {QStringLiteral("mtime"), mtime},
    };
}

WallpaperItem WallpaperItem::fromJson(const QJsonObject &obj) {
    WallpaperItem it;
    it.path = obj.value(QStringLiteral("path")).toString();
    it.uri = obj.value(QStringLiteral("uri")).toString();
    it.thumb = obj.value(QStringLiteral("thumb")).toString();
    it.thumbUri = obj.value(QStringLiteral("thumbUri")).toString();
    it.preview = obj.value(QStringLiteral("preview")).toString();
    it.previewUri = obj.value(QStringLiteral("previewUri")).toString();
    it.title = obj.value(QStringLiteral("title")).toString();
    it.filename = obj.value(QStringLiteral("filename")).toString();
    it.category = obj.value(QStringLiteral("category")).toString();
    it.kind = obj.value(QStringLiteral("kind")).toString();
    it.isVideo = obj.value(QStringLiteral("isVideo")).toBool();
    it.colorBucket = obj.value(QStringLiteral("colorBucket")).toString();
    it.accent = obj.value(QStringLiteral("accent")).toString();
    it.mtime = static_cast<qint64>(obj.value(QStringLiteral("mtime")).toDouble());
    return it;
}

WallpaperController::WallpaperController(QObject *parent)
    : QObject(parent) {
    umb_theme_init();
    m_colorBuckets = {
        QVariantMap{{QStringLiteral("id"), QStringLiteral("all")}, {QStringLiteral("label"), QStringLiteral("Todos")}, {QStringLiteral("hex"), QStringLiteral("#00000000")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("neutral")}, {QStringLiteral("label"), QStringLiteral("Monocromo")}, {QStringLiteral("hex"), QStringLiteral("#8A929E")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("red")}, {QStringLiteral("label"), QStringLiteral("Rojo")}, {QStringLiteral("hex"), QStringLiteral("#E05260")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("orange")}, {QStringLiteral("label"), QStringLiteral("Naranja")}, {QStringLiteral("hex"), QStringLiteral("#E88B44")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("yellow")}, {QStringLiteral("label"), QStringLiteral("Amarillo")}, {QStringLiteral("hex"), QStringLiteral("#E6C74C")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("green")}, {QStringLiteral("label"), QStringLiteral("Verde")}, {QStringLiteral("hex"), QStringLiteral("#4EBE7A")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("cyan")}, {QStringLiteral("label"), QStringLiteral("Cian")}, {QStringLiteral("hex"), QStringLiteral("#3CC5C9")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("blue")}, {QStringLiteral("label"), QStringLiteral("Azul")}, {QStringLiteral("hex"), QStringLiteral("#3C8CE7")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("purple")}, {QStringLiteral("label"), QStringLiteral("Morado")}, {QStringLiteral("hex"), QStringLiteral("#9B66E0")}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("pink")}, {QStringLiteral("label"), QStringLiteral("Rosa")}, {QStringLiteral("hex"), QStringLiteral("#E26CA8")}},
    };

    m_previewPool.setMaxThreadCount(2);
    m_previewTimer.setSingleShot(true);
    m_previewTimer.setInterval(120);
    connect(&m_previewTimer, &QTimer::timeout, this, &WallpaperController::triggerCurrentPreview);

    loadConfig();
    buildIndex();
    rebuildCategories();
    m_filteredItems = m_allItems;
    m_filteredCache.reserve(m_filteredItems.size());
    for (const auto &it : m_filteredItems) {
        m_filteredCache.append(it.toVariantMap());
    }
    m_currentIndex = m_filteredItems.isEmpty() ? 0 : static_cast<int>(m_filteredItems.size()) / 2;

    QFile lastFile(lastSelectedPathFile());
    if (lastFile.open(QIODevice::ReadOnly)) {
        const QString lastPath = QString::fromUtf8(lastFile.readAll()).trimmed();
        for (int i = 0; i < m_filteredItems.size(); ++i) {
            if (m_filteredItems[i].path == lastPath) {
                m_currentIndex = i;
                break;
            }
        }
    }
}

void WallpaperController::loadConfig() {
    QDir().mkpath(configDirPath());
    m_cfg.wallpaperDir = QDir::homePath() + QStringLiteral("/.local/share/Wallpapers");

    QFile f(configFilePath());
    if (f.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isObject()) {
            const auto obj = doc.object();
            if (obj.contains(QStringLiteral("wallpaper_dir")))
                m_cfg.wallpaperDir = obj.value(QStringLiteral("wallpaper_dir")).toString();
            if (obj.contains(QStringLiteral("notifications")))
                m_cfg.notifications = obj.value(QStringLiteral("notifications")).toBool(false);
            if (obj.contains(QStringLiteral("apply_command")))
                m_cfg.applyCommand = obj.value(QStringLiteral("apply_command")).toString();
            if (obj.contains(QStringLiteral("animated_preview")))
                m_cfg.animatedPreview = obj.value(QStringLiteral("animated_preview")).toBool(true);
            if (obj.contains(QStringLiteral("transition_duration_ms")))
                m_cfg.transitionDurationMs = obj.value(QStringLiteral("transition_duration_ms")).toInt(1100);
            if (obj.contains(QStringLiteral("backdrop_opacity")))
                m_cfg.backdropOpacity = std::clamp(obj.value(QStringLiteral("backdrop_opacity")).toDouble(0.12), 0.0, 0.75);
            if (obj.contains(QStringLiteral("sync_colors")))
                m_syncColors = obj.value(QStringLiteral("sync_colors")).toBool(true);
        }
    } else {
        if (!QDir(m_cfg.wallpaperDir).exists()) {
            const QString alt = QDir::homePath() + QStringLiteral("/Pictures/Wallpapers");
            if (QDir(alt).exists()) {
                m_cfg.wallpaperDir = alt;
            }
        }
        saveConfig();
    }
}

void WallpaperController::saveConfig() const {
    QDir().mkpath(configDirPath());
    QJsonObject obj{
        {QStringLiteral("wallpaper_dir"), m_cfg.wallpaperDir},
        {QStringLiteral("notifications"), m_cfg.notifications},
        {QStringLiteral("apply_command"), m_cfg.applyCommand},
        {QStringLiteral("animated_preview"), m_cfg.animatedPreview},
        {QStringLiteral("transition_duration_ms"), m_cfg.transitionDurationMs},
        {QStringLiteral("backdrop_opacity"), m_cfg.backdropOpacity},
        {QStringLiteral("sync_colors"), m_syncColors},
    };
    QFile f(configFilePath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    }
}

QString WallpaperController::cleanCategoryName(const QString &folderName) {
    QString name = folderName;
    name.replace(QLatin1Char('_'), QLatin1Char(' '));
    name.replace(QLatin1Char('-'), QLatin1Char(' '));
    const QStringList parts = name.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() >= 2 && parts[0].compare(QStringLiteral("anime"), Qt::CaseInsensitive) == 0) {
        return titleCase(parts[1]);
    }
    if (parts.size() >= 2) {
        const QString last = parts.last().toLower();
        if (last == QStringLiteral("city") || last == QStringLiteral("wallpapers") || last == QStringLiteral("wallpaper")) {
            return titleCase(parts[0]);
        }
    }
    return titleCase(name);
}

QPair<QString, QString> WallpaperController::classifyColor(const QString &imgPath) {
    QImage img(imgPath);
    if (img.isNull()) {
        return {QStringLiteral("neutral"), QStringLiteral("#C8D0DC")};
    }
    img = img.scaled(64, 64, Qt::IgnoreAspectRatio, Qt::FastTransformation)
              .convertToFormat(QImage::Format_RGB32);

    struct HueBin {
        double weight = 0.0;
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
    };
    std::array<HueBin, 36> bins{}; // 10 degrees per hue bin
    int visiblePixels = 0;
    int chromaticPixels = 0;

    for (int y = 0; y < img.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int r = qRed(line[x]);
            const int g = qGreen(line[x]);
            const int b = qBlue(line[x]);
            QColor c(r, g, b);
            float h = 0.0f, s = 0.0f, v = 0.0f;
            c.getHsvF(&h, &s, &v);
            if (v < 0.08f)
                continue;
            visiblePixels++;
            if (h < 0.0f || s < 0.16f || v < 0.14f)
                continue;
            chromaticPixels++;
            const int binIdx = std::clamp(static_cast<int>(h * 36.0f), 0, 35);
            const double w = std::pow(static_cast<double>(s), 1.6) * (0.35 + 0.65 * static_cast<double>(v));
            bins[binIdx].weight += w;
            bins[binIdx].r += r * w;
            bins[binIdx].g += g * w;
            bins[binIdx].b += b * w;
        }
    }

    // If >82% of visible pixels are neutral/monochrome/dark-gray, keep clean monochrome silver
    if (visiblePixels == 0 || chromaticPixels < std::max(24, visiblePixels * 18 / 100)) {
        return {QStringLiteral("neutral"), QStringLiteral("#C8D0DC")};
    }

    int bestBin = 0;
    double bestWeight = -1.0;
    for (int i = 0; i < 36; ++i) {
        // Smooth over adjacent hue neighbors to avoid bin-boundary splitting
        const double smoothed = bins[i].weight + 0.35 * (bins[(i + 35) % 36].weight + bins[(i + 1) % 36].weight);
        if (smoothed > bestWeight && bins[i].weight > 0.0) {
            bestWeight = smoothed;
            bestBin = i;
        }
    }

    const HueBin &win = bins[bestBin];
    QColor bestColor(
        std::clamp(qRound(win.r / win.weight), 0, 255),
        std::clamp(qRound(win.g / win.weight), 0, 255),
        std::clamp(qRound(win.b / win.weight), 0, 255));

    int hDeg = 0, s = 0, v = 0;
    bestColor.getHsv(&hDeg, &s, &v);
    const QString accentHex = bestColor.name();

    QString bucket = QStringLiteral("pink");
    if (s < 42 || hDeg < 0) {
        bucket = QStringLiteral("neutral");
    } else if (hDeg < 15 || hDeg >= 342) {
        bucket = QStringLiteral("red");
    } else if (hDeg < 40) {
        bucket = QStringLiteral("orange");
    } else if (hDeg < 70) {
        bucket = QStringLiteral("yellow");
    } else if (hDeg < 155) {
        bucket = QStringLiteral("green");
    } else if (hDeg < 195) {
        bucket = QStringLiteral("cyan");
    } else if (hDeg < 252) {
        bucket = QStringLiteral("blue");
    } else if (hDeg < 305) {
        bucket = QStringLiteral("purple");
    }
    return {bucket, accentHex};
}

bool WallpaperController::generateThumbnail(const QString &src, const QString &dest, bool isVideo) {
    QDir().mkpath(QFileInfo(dest).absolutePath());
    if (isVideo) {
        const QString ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
        if (ffmpeg.isEmpty())
            return false;
        auto run = [&](const QString &ss) {
            QStringList args = {
                QStringLiteral("-y"), QStringLiteral("-ss"), ss,
                QStringLiteral("-i"), src,
                QStringLiteral("-vframes"), QStringLiteral("1"),
                QStringLiteral("-vf"), QStringLiteral("scale=-2:480:flags=lanczos"),
                QStringLiteral("-q:v"), QStringLiteral("3"),
                dest, QStringLiteral("-loglevel"), QStringLiteral("error")
            };
            const int rc = QProcess::execute(ffmpeg, args);
            return rc == 0 && QFileInfo(dest).size() > 0;
        };
        return run(QStringLiteral("1.5")) || run(QStringLiteral("0"));
    }

    QImage img = loadImageSmart(src, QSize(960, 480));
    if (img.isNull())
        return false;
    img = img.scaled(960, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return img.save(dest, "JPEG", 88);
}

bool WallpaperController::generateAnimatedPreview(const QString &src, const QString &dest) {
    if (QFileInfo(dest).size() > 0)
        return true;
    const QString ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (ffmpeg.isEmpty())
        return false;
    QDir().mkpath(QFileInfo(dest).absolutePath());
    const QString tmp = dest + QStringLiteral(".tmp.webp");
    auto run = [&](const QString &ss) {
        QStringList args = {
            QStringLiteral("-y"), QStringLiteral("-ss"), ss,
            QStringLiteral("-t"), QStringLiteral("2.8"),
            QStringLiteral("-i"), src,
            QStringLiteral("-vf"), QStringLiteral("fps=15,crop=min(iw\\,ih*350/390):ih,scale=380:424:flags=lanczos"),
            QStringLiteral("-vcodec"), QStringLiteral("libwebp_anim"),
            QStringLiteral("-lossless"), QStringLiteral("0"),
            QStringLiteral("-compression_level"), QStringLiteral("3"),
            QStringLiteral("-q:v"), QStringLiteral("82"),
            QStringLiteral("-loop"), QStringLiteral("0"),
            tmp, QStringLiteral("-loglevel"), QStringLiteral("error")
        };
        const int rc = QProcess::execute(ffmpeg, args);
        return rc == 0 && QFileInfo(tmp).size() > 0;
    };
    if (run(QStringLiteral("1.0")) || run(QStringLiteral("0.0"))) {
        QFile::remove(dest);
        return QFile::rename(tmp, dest);
    }
    QFile::remove(tmp);
    return false;
}

void WallpaperController::buildIndex() {
    QDir().mkpath(cacheDirPath());
    QDir().mkpath(thumbsDirPath());
    QDir().mkpath(previewsDirPath());

    QHash<QString, WallpaperItem> existing;
    QFile idxFile(indexFilePath());
    if (idxFile.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(idxFile.readAll());
        if (doc.isArray()) {
            for (const auto &v : doc.array()) {
                WallpaperItem it = WallpaperItem::fromJson(v.toObject());
                if (!it.path.isEmpty())
                    existing.insert(it.path, it);
            }
        }
    }

    const QDir rootDir(m_cfg.wallpaperDir);
    if (!rootDir.exists()) {
        m_allItems.clear();
        return;
    }

    QStringList candidates;
    QDirIterator it(m_cfg.wallpaperDir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        const QString ext = QFileInfo(p).suffix().toLower();
        if (kVideoExts.contains(ext) || kImageExts.contains(ext)) {
            candidates.append(p);
        }
    }
    std::sort(candidates.begin(), candidates.end());

    const QString rootPath = rootDir.absolutePath();
    QList<WallpaperItem> indexed;
    indexed.reserve(candidates.size());
    QStringList needsWork;
    bool dirty = (candidates.size() != existing.size());

    // Fast path: check cached entries sequentially (< 1ms when nothing changed)
    for (const QString &filePath : candidates) {
        const QFileInfo fi(filePath);
        const qint64 mtime = fi.lastModified().toSecsSinceEpoch();
        const QString relPath = QDir(rootPath).relativeFilePath(fi.absolutePath());
        QString category;
        if (relPath != QStringLiteral(".") && !relPath.isEmpty()) {
            category = cleanCategoryName(relPath.section(QLatin1Char('/'), 0, 0));
        }
        const auto found = existing.constFind(filePath);
        if (found != existing.cend()
            && found->mtime == mtime
            && found->category == category
            && QFileInfo::exists(found->thumb)) {
            WallpaperItem cached = *found;
            cached.previewUri = QFileInfo(cached.preview).size() > 0
                ? QUrl::fromLocalFile(cached.preview).toString()
                : QString();
            indexed.append(std::move(cached));
        } else {
            dirty = true;
            needsWork.append(filePath);
        }
    }

    if (!needsWork.isEmpty()) {
        auto indexOne = [&](const QString &filePath) -> std::optional<WallpaperItem> {
            const QFileInfo fi(filePath);
            const QString ext = fi.suffix().toLower();
            const bool isVideo = kVideoExts.contains(ext);
            const qint64 mtime = fi.lastModified().toSecsSinceEpoch();

            const QByteArray sha = QCryptographicHash::hash(filePath.toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
            const QString thumbPath = thumbsDirPath() + QLatin1Char('/') + QString::fromLatin1(sha) + QStringLiteral(".jpg");
            const QString previewPath = previewsDirPath() + QLatin1Char('/') + QString::fromLatin1(sha) + QStringLiteral(".webp");

            const QString relPath = QDir(rootPath).relativeFilePath(fi.absolutePath());
            QString category;
            if (relPath != QStringLiteral(".") && !relPath.isEmpty()) {
                category = cleanCategoryName(relPath.section(QLatin1Char('/'), 0, 0));
            }

            if (!QFileInfo::exists(thumbPath)) {
                if (!generateThumbnail(filePath, thumbPath, isVideo))
                    return std::nullopt;
            }

            const auto [bucket, accent] = classifyColor(thumbPath);
            WallpaperItem item;
            item.path = filePath;
            item.uri = QUrl::fromLocalFile(filePath).toString();
            item.thumb = thumbPath;
            item.thumbUri = QUrl::fromLocalFile(thumbPath).toString();
            item.preview = previewPath;
            item.previewUri = QFileInfo(previewPath).size() > 0 ? QUrl::fromLocalFile(previewPath).toString() : QString();
            item.title = titleCase(fi.completeBaseName());
            item.filename = fi.fileName();
            item.category = category;
            item.kind = isVideo ? QStringLiteral("MP4") : QStringLiteral("IMG");
            item.isVideo = isVideo;
            item.colorBucket = bucket;
            item.accent = accent;
            item.mtime = mtime;
            return item;
        };

        QThreadPool indexPool;
        indexPool.setMaxThreadCount(std::min(4, std::max(1, QThread::idealThreadCount())));
        const auto results = QtConcurrent::blockingMapped(&indexPool, needsWork, indexOne);
        for (const auto &opt : results) {
            if (opt.has_value()) {
                indexed.append(*opt);
            }
        }
        std::sort(indexed.begin(), indexed.end(), [](const WallpaperItem &a, const WallpaperItem &b) {
            return a.path < b.path;
        });
    }

    m_allItems = std::move(indexed);

    // Only write index.json to disk when wallpapers actually changed
    if (dirty || !QFileInfo::exists(indexFilePath())) {
        QJsonArray arr;
        for (const auto &item : m_allItems) {
            arr.append(item.toJson());
        }
        QFile out(indexFilePath());
        if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            out.write(QJsonDocument(arr).toJson(QJsonDocument::Compact));
        }
    }
}

void WallpaperController::rebuildCategories() {
    QStringList cats;
    QSet<QString> seen;
    for (const auto &item : m_allItems) {
        if (!item.category.isEmpty() && !seen.contains(item.category)) {
            seen.insert(item.category);
            cats.append(item.category);
        }
    }
    m_categories = cats.isEmpty() ? QStringList{} : (QStringList{QStringLiteral("Todos")} + cats);
}

QVariantMap WallpaperController::itemAt(int index) const {
    if (index < 0 || index >= m_filteredCache.size())
        return {};
    return m_filteredCache.at(index).toMap();
}

void WallpaperController::setSelectedCategory(const QString &val) {
    if (m_selectedCategory != val) {
        m_selectedCategory = val;
        emit selectedCategoryChanged();
        refilter();
    }
}

void WallpaperController::setSelectedColor(const QString &val) {
    if (m_selectedColor != val) {
        m_selectedColor = val;
        emit selectedColorChanged();
        refilter();
    }
}

void WallpaperController::setSearchQuery(const QString &val) {
    if (m_searchQuery != val) {
        m_searchQuery = val;
        emit searchQueryChanged();
        refilter();
    }
}

void WallpaperController::setCurrentIndex(int val) {
    if (m_filteredItems.isEmpty()) {
        val = 0;
    } else {
        const int count = static_cast<int>(m_filteredItems.size());
        val = ((val % count) + count) % count;
    }
    if (m_currentIndex != val) {
        m_currentIndex = val;
        emit currentIndexChanged();
    }
    m_previewTimer.start();
}

void WallpaperController::refilter() {
    const QString q = m_searchQuery.trimmed().toLower();
    m_filteredItems.clear();
    m_filteredCache.clear();
    for (const auto &item : m_allItems) {
        if (hasCategories() && m_selectedCategory != QStringLiteral("Todos") && item.category != m_selectedCategory)
            continue;
        if (m_selectedColor != QStringLiteral("all") && item.colorBucket != m_selectedColor)
            continue;
        if (!q.isEmpty() && !item.title.toLower().contains(q) && !item.filename.toLower().contains(q) && !item.category.toLower().contains(q))
            continue;
        m_filteredItems.append(item);
        m_filteredCache.append(item.toVariantMap());
    }
    m_currentIndex = m_filteredItems.isEmpty() ? 0 : static_cast<int>(m_filteredItems.size()) / 2;
    emit wallpapersChanged();
    emit currentIndexChanged();
    m_previewTimer.start();
}

void WallpaperController::triggerInitialPreview() {
    QTimer::singleShot(120, this, &WallpaperController::triggerCurrentPreview);
}

void WallpaperController::triggerCurrentPreview() {
    if (m_filteredItems.isEmpty() || !m_cfg.animatedPreview)
        return;
    const int idx = m_currentIndex;
    if (idx >= 0 && idx < m_filteredItems.size()) {
        requestPreview(m_filteredItems[idx].path);
        for (int n : {idx - 1, idx + 1}) {
            if (n >= 0 && n < m_filteredItems.size()) {
                requestPreview(m_filteredItems[n].path);
            }
        }
    }
}

void WallpaperController::requestPreview(const QString &itemPath) {
    if (!m_cfg.animatedPreview)
        return;

    QString previewPath;
    bool isVideo = false;
    for (const auto &it : m_allItems) {
        if (it.path == itemPath) {
            previewPath = it.preview;
            isVideo = it.isVideo;
            break;
        }
    }
    if (!isVideo || previewPath.isEmpty())
        return;

    if (QFileInfo(previewPath).size() > 0) {
        emit previewReady(itemPath, QUrl::fromLocalFile(previewPath).toString());
        return;
    }

    {
        QMutexLocker lock(&m_previewMutex);
        if (m_previewInflight.contains(itemPath))
            return;
        m_previewInflight.insert(itemPath);
    }

    m_previewPool.start([this, itemPath, previewPath]() {
        const bool ok = generateAnimatedPreview(itemPath, previewPath);
        {
            QMutexLocker lock(&m_previewMutex);
            m_previewInflight.remove(itemPath);
        }
        if (ok) {
            const QString uri = QUrl::fromLocalFile(previewPath).toString();
            QMetaObject::invokeMethod(
                this,
                [this, itemPath, uri]() {
                    for (auto &it : m_allItems) {
                        if (it.path == itemPath) {
                            it.previewUri = uri;
                            break;
                        }
                    }
                    for (int i = 0; i < m_filteredItems.size(); ++i) {
                        if (m_filteredItems[i].path == itemPath) {
                            m_filteredItems[i].previewUri = uri;
                            QVariantMap m = m_filteredCache[i].toMap();
                            m.insert(QStringLiteral("previewUri"), uri);
                            m_filteredCache[i] = m;
                            break;
                        }
                    }
                    emit previewReady(itemPath, uri);
                },
                Qt::QueuedConnection);
        }
    });
}

void WallpaperController::applyByIndex(int idx) {
    if (idx < 0 || idx >= m_filteredItems.size())
        return;

    const WallpaperItem item = m_filteredItems[idx];
    emit requestClose();

    QFile lastOut(lastSelectedPathFile());
    if (lastOut.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        lastOut.write(item.path.toUtf8());
    }

    applyWallpaper(item);

    if (m_cfg.notifications) {
        const QString ns = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
        if (!ns.isEmpty()) {
            QProcess::startDetached(ns, {QStringLiteral("-a"), QStringLiteral("Wallpicker"), QStringLiteral("-i"), item.thumb, QStringLiteral("Fondo cambiado"), item.title});
        }
    }

    QGuiApplication::quit();
}

void WallpaperController::setAnimatedPreviewEnabled(bool v) {
    if (m_cfg.animatedPreview != v) {
        m_cfg.animatedPreview = v;
        saveConfig();
        emit animatedPreviewChanged();
        if (v)
            m_previewTimer.start();
    }
}

void WallpaperController::setNotificationsEnabled(bool v) {
    if (m_cfg.notifications != v) {
        m_cfg.notifications = v;
        saveConfig();
        emit notificationsChanged();
    }
}

void WallpaperController::setTransitionDurationMs(int v) {
    v = std::clamp(v, 300, 2500);
    if (m_cfg.transitionDurationMs != v) {
        m_cfg.transitionDurationMs = v;
        saveConfig();
        emit transitionDurationChanged();
    }
}

void WallpaperController::setBackdropOpacity(double v) {
    v = std::clamp(v, 0.0, 0.75);
    if (std::abs(m_cfg.backdropOpacity - v) > 0.001) {
        m_cfg.backdropOpacity = v;
        saveConfig();
        emit backdropOpacityChanged();
    }
}


QString WallpaperController::iconGlyph(const QString &name) const {
    const QString n = name.toLower();
    if (n.contains(QStringLiteral("folder"))) return QStringLiteral("📁");
    if (n.contains(QStringLiteral("search"))) return QStringLiteral("⌕");
    if (n.contains(QStringLiteral("shuffle")) || n.contains(QStringLiteral("random"))) return QStringLiteral("⤮");
    if (n.contains(QStringLiteral("configure")) || n.contains(QStringLiteral("settings"))) return QStringLiteral("⚙");
    if (n.contains(QStringLiteral("close"))) return QStringLiteral("✕");
    if (n.contains(QStringLiteral("grid")) || n.contains(QStringLiteral("all"))) return QStringLiteral("▦");
    return QStringLiteral("•");
}

void WallpaperController::applyWallpaper(const WallpaperItem &item) const {
    const QString applyPath = cachedDecodableImage(item.path, item.mtime);
    const QByteArray p = QFile::encodeName(applyPath);
    const QString applyUri = QUrl::fromLocalFile(applyPath).toString();
    const gboolean isVideo = item.isVideo ? TRUE : FALSE;

    QString cmd = m_cfg.applyCommand.trimmed();
    if (!cmd.isEmpty()) {
        cmd.replace(QStringLiteral("{path}"), applyPath);
        cmd.replace(QStringLiteral("{uri}"), applyUri);
        QProcess::startDetached(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), cmd});
        if (m_syncColors) {
            UmbPalette pal;
            if (umb_theme_extract_palette(p.constData(), &pal)) {
                umb_theme_sync_all_themes(&pal);
            }
        }
        return;
    }

    umb_theme_apply_wallpaper(p.constData(), isVideo, m_syncColors ? TRUE : FALSE);
}
void WallpaperController::clearPreviewCache() {
    QDir prevDir(previewsDirPath());
    for (const QString &f : prevDir.entryList(QDir::Files)) {
        prevDir.remove(f);
    }
    for (auto &it : m_allItems) {
        it.previewUri.clear();
    }
    buildIndex();
    rebuildCategories();
    emit categoriesChanged();
    emit hasCategoriesChanged();
    refilter();
}

void WallpaperController::selectRandom() {
    if (m_filteredItems.isEmpty())
        return;
    const int idx = QRandomGenerator::global()->bounded(static_cast<int>(m_filteredItems.size()));
    setCurrentIndex(idx);
    applyByIndex(idx);
}

void WallpaperController::chooseFolder() {
    if (m_pickingFolder)
        return;

    QString bin = QStandardPaths::findExecutable(QStringLiteral("kdialog"));
    QStringList args;
    if (!bin.isEmpty()) {
        args = {QStringLiteral("--title"), QStringLiteral("Seleccionar carpeta de fondos"), QStringLiteral("--getexistingdirectory"), m_cfg.wallpaperDir};
    } else {
        bin = QStandardPaths::findExecutable(QStringLiteral("zenity"));
        if (bin.isEmpty())
            return;
        args = {QStringLiteral("--file-selection"), QStringLiteral("--directory"), QStringLiteral("--title=Seleccionar carpeta de fondos"), QStringLiteral("--filename=") + m_cfg.wallpaperDir + QLatin1Char('/')};
    }

    m_pickingFolder = true;
    emit pickingFolderChanged();

    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString chosen = (exitStatus == QProcess::NormalExit && exitCode == 0)
            ? QString::fromUtf8(proc->readAllStandardOutput()).trimmed()
            : QString();
        proc->deleteLater();

        if (!chosen.isEmpty() && QDir(chosen).exists()) {
            m_cfg.wallpaperDir = chosen;
            saveConfig();
            emit wallpaperDirChanged();
            buildIndex();
            m_selectedCategory = QStringLiteral("Todos");
            m_selectedColor = QStringLiteral("all");
            m_searchQuery.clear();
            rebuildCategories();
            emit categoriesChanged();
            emit hasCategoriesChanged();
            emit selectedCategoryChanged();
            emit selectedColorChanged();
            emit searchQueryChanged();
            refilter();
        }

        m_pickingFolder = false;
        emit pickingFolderChanged();
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc]() {
        proc->deleteLater();
        m_pickingFolder = false;
        emit pickingFolderChanged();
    });

    // Give the LayerOverlay 60ms to hide before kdialog maps its window
    QTimer::singleShot(60, this, [proc, bin, args]() {
        proc->start(bin, args);
    });
}

void WallpaperController::closePicker() {
    QGuiApplication::quit();
}


void WallpaperController::setSyncColorsEnabled(bool v) {
    if (m_syncColors != v) {
        m_syncColors = v;
        saveConfig();
        emit syncColorsChanged();
    }
}

QString WallpaperController::transition() const {
    const UmbThemeSettings *rs = umb_theme_get_settings();
    return QString::fromUtf8(rs ? rs->transition : "wave");
}

void WallpaperController::setTransition(const QString &v) {
    UmbThemeSettings rs = *umb_theme_get_settings();
    QByteArray b = v.toUtf8();
    snprintf(rs.transition, sizeof(rs.transition), "%s", umb_theme_sanitize_transition(b.constData()));
    if (QString::fromUtf8(umb_theme_get_settings()->transition) != QString::fromUtf8(rs.transition)) {
        umb_theme_set_settings(&rs);
        umb_theme_save_settings();
        emit transitionChanged();
    } else {
        // still persist normalized value
        umb_theme_set_settings(&rs);
        umb_theme_save_settings();
        emit transitionChanged();
    }
}

bool WallpaperController::lightMode() const { return umb_theme_get_settings()->light_mode; }
void WallpaperController::setLightMode(bool v) { UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.light_mode==v) return; rs.light_mode=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }

bool WallpaperController::tgQuickshell() const { return umb_theme_get_settings()->quickshell; }
void WallpaperController::setTgQuickshell(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.quickshell==v) return; rs.quickshell=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgWaybar() const { return umb_theme_get_settings()->waybar; }
void WallpaperController::setTgWaybar(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.waybar==v) return; rs.waybar=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgKitty() const { return umb_theme_get_settings()->kitty; }
void WallpaperController::setTgKitty(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.kitty==v) return; rs.kitty=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgFoot() const { return umb_theme_get_settings()->foot; }
void WallpaperController::setTgFoot(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.foot==v) return; rs.foot=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgGhostty() const { return umb_theme_get_settings()->ghostty; }
void WallpaperController::setTgGhostty(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.ghostty==v) return; rs.ghostty=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgAlacritty() const { return umb_theme_get_settings()->alacritty; }
void WallpaperController::setTgAlacritty(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.alacritty==v) return; rs.alacritty=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgStarship() const { return umb_theme_get_settings()->starship; }
void WallpaperController::setTgStarship(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.starship==v) return; rs.starship=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgHyprland() const { return umb_theme_get_settings()->hyprland; }
void WallpaperController::setTgHyprland(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.hyprland==v) return; rs.hyprland=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgNiri() const { return umb_theme_get_settings()->niri; }
void WallpaperController::setTgNiri(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.niri==v) return; rs.niri=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgGtk() const { return umb_theme_get_settings()->gtk34; }
void WallpaperController::setTgGtk(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.gtk34==v) return; rs.gtk34=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgHyprlock() const { return umb_theme_get_settings()->hyprlock; }
void WallpaperController::setTgHyprlock(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.hyprlock==v) return; rs.hyprlock=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgDunst() const { return umb_theme_get_settings()->notif; }
void WallpaperController::setTgDunst(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.notif==v) return; rs.notif=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgRofi() const { return umb_theme_get_settings()->rofi; }
void WallpaperController::setTgRofi(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.rofi==v) return; rs.rofi=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgBtop() const { return umb_theme_get_settings()->btop; }
void WallpaperController::setTgBtop(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.btop==v) return; rs.btop=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgCava() const { return umb_theme_get_settings()->cava; }
void WallpaperController::setTgCava(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.cava==v) return; rs.cava=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgYazi() const { return umb_theme_get_settings()->yazi; }
void WallpaperController::setTgYazi(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.yazi==v) return; rs.yazi=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgPywalfox() const { return umb_theme_get_settings()->pywalfox; }
void WallpaperController::setTgPywalfox(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.pywalfox==v) return; rs.pywalfox=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgNeovim() const { return umb_theme_get_settings()->neovim; }
void WallpaperController::setTgNeovim(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.neovim==v) return; rs.neovim=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgVesktop() const { return umb_theme_get_settings()->vesktop; }
void WallpaperController::setTgVesktop(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.vesktop==v) return; rs.vesktop=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgAgs() const { return umb_theme_get_settings()->ags; }
void WallpaperController::setTgAgs(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.ags==v) return; rs.ags=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgEww() const { return umb_theme_get_settings()->eww; }
void WallpaperController::setTgEww(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.eww==v) return; rs.eww=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgPolybar() const { return umb_theme_get_settings()->polybar; }
void WallpaperController::setTgPolybar(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.polybar==v) return; rs.polybar=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgSwaync() const { return umb_theme_get_settings()->swaync; }
void WallpaperController::setTgSwaync(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.swaync==v) return; rs.swaync=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgWezterm() const { return umb_theme_get_settings()->wezterm; }
void WallpaperController::setTgWezterm(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.wezterm==v) return; rs.wezterm=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgDiscordClients() const { return umb_theme_get_settings()->discord_clients; }
void WallpaperController::setTgDiscordClients(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.discord_clients==v) return; rs.discord_clients=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
bool WallpaperController::tgHook() const { return umb_theme_get_settings()->hook; }
void WallpaperController::setTgHook(bool v){ UmbThemeSettings rs=*umb_theme_get_settings(); if((bool)rs.hook==v) return; rs.hook=v?TRUE:FALSE; umb_theme_set_settings(&rs); umb_theme_save_settings(); emit themeSettingsChanged(); }
