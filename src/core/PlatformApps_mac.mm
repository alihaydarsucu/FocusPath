#include "PlatformApps.h"

#include <QDir>
#include <QFileInfo>
#include <QSet>

#include <algorithm>

#import <Foundation/Foundation.h>

namespace {

QString toQString(id value)
{
    return [value isKindOfClass:[NSString class]] ? QString::fromNSString(value) : QString();
}

QStringList applicationDirs()
{
    const QString home = QDir::homePath();
    return {QStringLiteral("/Applications"), QStringLiteral("/Applications/Utilities"),
            QStringLiteral("/System/Applications"),
            QStringLiteral("/System/Applications/Utilities"),
            // Safari lives here since macOS 13; /Applications only has a link,
            // which the scan below doesn't find.
            QStringLiteral("/System/Cryptexes/App/System/Applications"), home + "/Applications"};
}

} // namespace

QList<AppEntry> PlatformApps::scan()
{
    QList<AppEntry> apps;
    QSet<QString> seen;
    @autoreleasepool {
        for (const QString &dirPath : applicationDirs()) {
            // One level of folders too: /Applications/Microsoft Office/*.app
            QStringList bundles;
            QDir dir(dirPath);
            for (const QFileInfo &fi : dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                if (fi.suffix() == QLatin1String("app"))
                    bundles << fi.absoluteFilePath();
                else
                    for (const QFileInfo &inner :
                         QDir(fi.absoluteFilePath()).entryInfoList({"*.app"}, QDir::Dirs))
                        bundles << inner.absoluteFilePath();
            }

            for (const QString &path : bundles) {
                NSBundle *bundle = [NSBundle bundleWithPath:path.toNSString()];
                if (!bundle)
                    continue;
                NSDictionary *info = bundle.infoDictionary;
                const QString bundleId = toQString(bundle.bundleIdentifier).toLower();
                if (bundleId.isEmpty() || seen.contains(bundleId))
                    continue;
                // Background agents have no Dock icon and never take focus.
                if ([info[@"LSUIElement"] boolValue] || [info[@"LSBackgroundOnly"] boolValue])
                    continue;
                seen.insert(bundleId);

                AppEntry e;
                e.id = bundleId;
                e.exec = toQString(info[@"CFBundleExecutable"]);
                e.wmClass = e.exec;
                const QString display = toQString(
                    [NSFileManager.defaultManager displayNameAtPath:path.toNSString()]);
                e.name = display.endsWith(QLatin1String(".app")) ? display.chopped(4) : display;
                if (e.name.isEmpty())
                    e.name = QFileInfo(path).completeBaseName();
                e.names = {e.name, QFileInfo(path).completeBaseName(),
                           toQString(info[@"CFBundleName"])};
                e.names.removeAll(QString());
                e.icon = path;
                e.dir = dirPath;
                apps << e;
            }
        }
    }
    std::sort(apps.begin(), apps.end(), [](const AppEntry &a, const AppEntry &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
    return apps;
}
