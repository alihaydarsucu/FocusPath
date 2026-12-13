#include "IconProvider.h"
#include "AppCatalog.h"

#include <QDir>
#include <QDirIterator>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QPainter>
#include <QStringList>
#include <QSvgRenderer>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shobjidl.h>
#include <wrl/client.h>
#endif

namespace IconProvider {

namespace {

QHash<QString, QString> &pathCache()
{
    static QHash<QString, QString> cache;
    return cache;
}

/// Locate the SVG backing a symbolic icon by walking the icon theme search
/// paths. Cached because this runs for every nav button.
QString findSymbolicSvg(const QString &name)
{
    auto &cache = pathCache();
    auto it = cache.constFind(name);
    if (it != cache.constEnd())
        return it.value();

    const QStringList roots = QIcon::themeSearchPaths();
    const QStringList themes = {QIcon::themeName(), QIcon::fallbackThemeName(),
                                QStringLiteral("Adwaita"), QStringLiteral("hicolor")};

    // Bundled copies first (Adwaita symbolic icons, see
    // resources/icons/symbolic): Windows, macOS and non-GNOME desktops have
    // no Adwaita theme installed.
    QString found;
    const QString bundled = QStringLiteral(":/icons/symbolic/%1.svg").arg(name);
    if (QFile::exists(bundled))
        found = bundled;
    for (const QString &root : roots) {
        if (!found.isEmpty())
            break;
        for (const QString &theme : themes) {
            if (theme.isEmpty())
                continue;
            const QString base = root + "/" + theme;
            if (!QDir(base).exists())
                continue;

            // Common symbolic locations, newest layouts first.
            const QStringList candidates = {
                base + "/symbolic/" + name + ".svg",
                base + "/scalable/" + name + ".svg",
            };
            for (const QString &c : candidates) {
                if (QFile::exists(c)) { found = c; break; }
            }
            if (found.isEmpty()) {
                QDirIterator dit(base + "/symbolic",
                                 QStringList() << name + ".svg",
                                 QDir::Files, QDirIterator::Subdirectories);
                if (dit.hasNext())
                    found = dit.next();
            }
            if (!found.isEmpty())
                break;
        }
        if (!found.isEmpty())
            break;
    }

    cache.insert(name, found);
    return found;
}

} // namespace

void configure()
{
    const QString current = QIcon::themeName();
    if (current.isEmpty() || current == QLatin1String("hicolor"))
        QIcon::setThemeName(QStringLiteral("Adwaita"));
    if (QIcon::fallbackThemeName().isEmpty())
        QIcon::setFallbackThemeName(QStringLiteral("Adwaita"));

    QStringList paths = QIcon::themeSearchPaths();
    for (const QString &extra : {QStringLiteral("/usr/share/icons"),
                                 QStringLiteral("/usr/local/share/icons"),
                                 QDir::homePath() + "/.local/share/icons"}) {
        if (QDir(extra).exists() && !paths.contains(extra))
            paths << extra;
    }
    QIcon::setThemeSearchPaths(paths);
}

QIcon themeIcon(const QString &name)
{
    return QIcon::fromTheme(name);
}

QPixmap tintedPixmap(const QString &name, const QColor &color, int size)
{
    const QString svg = findSymbolicSvg(name);
    const qreal dpr = qApp ? qApp->devicePixelRatio() : 1.0;

    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    if (svg.isEmpty())
        return pm;

    QSvgRenderer renderer(svg);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&p, QRectF(0, 0, size, size));
    // Keep only the icon's alpha and paint the requested color through it.
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(QRectF(0, 0, size, size), color);
    p.end();

    return pm;
}

QIcon toggleIcon(const QString &name, const QColor &off, const QColor &on, int size)
{
    QIcon icon;
    icon.addPixmap(tintedPixmap(name, off, size), QIcon::Normal, QIcon::Off);
    icon.addPixmap(tintedPixmap(name, on, size), QIcon::Normal, QIcon::On);
    icon.addPixmap(tintedPixmap(name, on, size), QIcon::Active, QIcon::On);
    return icon;
}

QIcon tintedIcon(const QString &name, const QColor &color, int size)
{
    QIcon icon;
    icon.addPixmap(tintedPixmap(name, color, size));
    return icon;
}

QString resolveAppIconPath(const QString &rawIcon, const QString &desktopDir)
{
    if (rawIcon.isEmpty()) return QString();

    QString icon = rawIcon;

    const QString snap = qEnvironmentVariable("SNAP");
    if (!snap.isEmpty()) {
        icon.replace("${SNAP}", snap);
        icon.replace("$SNAP", snap);
    }
    const QString home = QDir::homePath();
    icon.replace("${HOME}", home);
    icon.replace("$HOME", home);

    auto exists = [](const QString &path) { return !path.isEmpty() && QFile::exists(path); };

    if (QDir::isAbsolutePath(icon) && exists(icon)) return icon;

    if (!QDir::isAbsolutePath(icon) && icon.contains('/')) {
        const QString candidate = QDir(desktopDir).filePath(icon);
        if (exists(candidate)) return candidate;
    }

    QStringList searchRoots = {
        desktopDir,
        "/usr/share/pixmaps",
        "/usr/share/icons/hicolor/64x64/apps",
        "/usr/share/icons/hicolor/48x48/apps",
        "/var/lib/snapd/desktop/icons"
    };
    QStringList extensions = {"", ".png", ".svg", ".xpm"};

    for (const QString &root : searchRoots) {
        for (const QString &ext : extensions) {
            const QString candidate = QDir(root).filePath(icon + ext);
            if (exists(candidate)) return candidate;
        }
    }

    return rawIcon;  // Fallback to theme name; handled by QIcon::fromTheme
}

#ifdef Q_OS_WIN
/// Icon of a Microsoft Store app, "shell:AppsFolder\\<app id>".
static QIcon shellItemIcon(const QString &item)
{
    Microsoft::WRL::ComPtr<IShellItemImageFactory> factory;
    HBITMAP bitmap = nullptr;
    if (FAILED(SHCreateItemFromParsingName(item.toStdWString().c_str(), nullptr,
                                           IID_PPV_ARGS(&factory)))
        || FAILED(factory->GetImage({64, 64}, SIIGBF_ICONONLY, &bitmap)))
        return {};
    QImage image = QImage::fromHBITMAP(bitmap);
    DeleteObject(bitmap);
    // Qt drops the alpha channel of an HBITMAP; the shell fills it in.
    image.reinterpretAsFormat(QImage::Format_ARGB32_Premultiplied);
    return QIcon(QPixmap::fromImage(image));
}
#endif

QIcon entryIcon(const AppEntry &entry)
{
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    if (entry.icon.isEmpty())
        return {};
#ifdef Q_OS_WIN
    if (entry.icon.startsWith(QLatin1String("shell:")))
        return shellItemIcon(entry.icon);
#endif
    static QFileIconProvider provider;
    return provider.icon(QFileInfo(entry.icon));
#else
    const QString path = resolveAppIconPath(entry.icon, entry.dir);
    return QFile::exists(path) ? QIcon(path) : QIcon::fromTheme(path);
#endif
}

QIcon appIcon(const QString &nameOrId)
{
    static QHash<QString, QIcon> cache;
    const auto cached = cache.constFind(nameOrId);
    if (cached != cache.cend())
        return *cached;
    QIcon icon;
    if (const AppEntry *e = AppCatalog::instance().find(nameOrId))
        icon = entryIcon(*e);
    cache.insert(nameOrId, icon);
    return icon;
}

} // namespace IconProvider
