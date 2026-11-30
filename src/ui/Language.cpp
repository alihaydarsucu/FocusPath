#include "Language.h"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace {

QTranslator *appTranslator = nullptr;
QTranslator *qtTranslator = nullptr;
QString appliedCode = QStringLiteral("en");

void removeTranslators()
{
    for (QTranslator **t : {&appTranslator, &qtTranslator}) {
        if (*t) {
            QCoreApplication::removeTranslator(*t);
            delete *t;
            *t = nullptr;
        }
    }
}

/// Qt's own strings (OK, Cancel, ...). System Qt installs keep them in
/// QLibraryInfo's path; the AppImage ships them next to the binary.
bool loadQtTranslation(QTranslator *t, const QLocale &locale)
{
    const QStringList dirs = {
        QLibraryInfo::path(QLibraryInfo::TranslationsPath),
        QCoreApplication::applicationDirPath() + "/../translations",   // AppImage, tar.gz
        QCoreApplication::applicationDirPath() + "/translations",      // Windows
        QCoreApplication::applicationDirPath() + "/../Resources/translations", // macOS
    };
    for (const QString &dir : dirs)
        if (t->load(locale, "qtbase", "_", dir))
            return true;
    return false;
}

} // namespace

QStringList Language::available()
{
    return {"en", "tr"};
}

QString Language::nativeName(const QString &code)
{
    return code == QLatin1String("tr") ? QStringLiteral("Türkçe") : QStringLiteral("English");
}

QString Language::saved()
{
    const QString code = QSettings().value("language").toString();
    return available().contains(code) ? code : QString();
}

QString Language::current()
{
    const QString code = saved();
    if (!code.isEmpty())
        return code;
    return QLocale::system().language() == QLocale::Turkish ? QStringLiteral("tr")
                                                            : QStringLiteral("en");
}

void Language::save(const QString &code)
{
    QSettings().setValue("language", code);
}

QString Language::applied()
{
    return appliedCode;
}

void Language::apply(const QString &code)
{
    removeTranslators();
    appliedCode = code == QLatin1String("tr") ? code : QStringLiteral("en");
    if (code == QLatin1String("tr")) {
        const QLocale locale(QLocale::Turkish, QLocale::Turkey);
        QLocale::setDefault(locale);
        appTranslator = new QTranslator;
        if (appTranslator->load(QStringLiteral(":/i18n/focuspath_tr.qm")))
            QCoreApplication::installTranslator(appTranslator);
        qtTranslator = new QTranslator;
        if (loadQtTranslation(qtTranslator, locale))
            QCoreApplication::installTranslator(qtTranslator);
    } else {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
        // Source text is English; this only adds plural forms.
        appTranslator = new QTranslator;
        if (appTranslator->load(QStringLiteral(":/i18n/focuspath_en.qm")))
            QCoreApplication::installTranslator(appTranslator);
    }
}
