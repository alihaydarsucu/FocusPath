#pragma once

// Interface language: English (built in) or Turkish (focuspath_tr.qm).
// The choice is saved in QSettings; until the user picks one, Turkish
// systems start in Turkish and everything else in English.

#include <QString>
#include <QStringList>

namespace Language {

/// "en" or "tr".
QStringList available();
/// Name of a language in that language ("English", "Türkçe").
QString nativeName(const QString &code);

/// The saved choice, or an empty string if the user hasn't picked one.
QString saved();
/// The saved choice, else the best match for the system locale.
QString current();
void save(const QString &code);

/// Installs the translators and the default QLocale for `code`. Widgets
/// built afterwards use it; existing ones keep their text.
void apply(const QString &code);
/// The language last passed to apply().
QString applied();

} // namespace Language
