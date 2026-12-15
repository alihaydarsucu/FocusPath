#include "AboutDialog.h"

#include "AppInfo.h"
#include "AppPaths.h"
#include "DesktopIntegration.h"
#include "Language.h"
#include "Theme.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QLabel *dim(const QString &text)
{
    auto *l = new QLabel(text);
    l->setProperty("role", "dim");
    l->setWordWrap(true);
    return l;
}

QString shortPath(QString path)
{
    if (path.startsWith(QDir::homePath()))
        path.replace(0, QDir::homePath().size(), "~");
    return path;
}

} // namespace

AboutDialog::AboutDialog(bool canChangeLanguage, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("About FocusPath"));
    setModal(true);

    auto *root = new QVBoxLayout(this);
    // Fixed width and a height that follows the content. Fixing only the width
    // left the height resizable, and dragging the bottom edge made the
    // compositor slide the window sideways.
    setMinimumWidth(480);
    setMaximumWidth(480);
    root->setSizeConstraint(QLayout::SetFixedSize);
    root->setContentsMargins(28, 28, 28, 22);
    root->setSpacing(6);

    auto *logo = new QLabel;
    logo->setPixmap(QIcon(":/icons/focuspath.svg").pixmap(QSize(64, 64), devicePixelRatioF()));
    root->addWidget(logo, 0, Qt::AlignHCenter);
    root->addSpacing(6);

    auto *name = new QLabel("FocusPath");
    name->setProperty("role", "title");
    name->setAlignment(Qt::AlignHCenter);
    root->addWidget(name);

    auto *version = dim(QString(tr("Version %1")).arg(AppInfo::Version));
    version->setAlignment(Qt::AlignHCenter);
    root->addWidget(version);
    root->addSpacing(10);

    auto *blurb = new QLabel(tr("Track focus sessions and see where your attention went."));
    blurb->setWordWrap(true);
    blurb->setAlignment(Qt::AlignHCenter);
    root->addWidget(blurb);

    auto *credits = dim(tr("Made by Ali Haydar Sucu, Alpdoğan Kurt, Burak Semih Bileci and "
                        "Mehmet Fatih Şenal. Released under the MIT licence."));
    credits->setAlignment(Qt::AlignHCenter);
    root->addWidget(credits);
    root->addSpacing(16);

    // Details ------------------------------------------------------------
    auto *details = new QFrame;
    details->setProperty("card", true);
    auto *grid = new QGridLayout(details);
    grid->setContentsMargins(16, 12, 12, 12);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(10);
    grid->setColumnStretch(1, 1);

    auto *dataTitle = new QLabel(tr("Your data"));
    dataTitle->setStyleSheet("font-weight:600;");
    auto *dataPath = dim(shortPath(AppPaths::dataDir()));
    dataPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *openData = new QPushButton(tr("Open"));
    openData->setProperty("variant", "flat");
    openData->setCursor(Qt::PointingHandCursor);
    connect(openData, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::dataDir()));
    });
    auto *dataBox = new QVBoxLayout;
    dataBox->setSpacing(2);
    dataBox->addWidget(dataTitle);
    dataBox->addWidget(dataPath);
    auto *privacy = dim(tr("FocusPath collects no data. It never connects to the internet; your "
                           "sessions stay in this folder."));
    privacy->setWordWrap(true);
    dataBox->addSpacing(4);
    dataBox->addWidget(privacy);
    grid->addLayout(dataBox, 0, 0, 1, 2);
    grid->addWidget(openData, 0, 2, Qt::AlignVCenter);

    if (DesktopIntegration::isAppImage()) {
        auto *menuTitle = new QLabel(tr("Applications menu"));
        menuTitle->setStyleSheet("font-weight:600;");
        menuState = dim(QString());
        menuButton = new QPushButton;
        menuButton->setProperty("variant", "flat");
        menuButton->setCursor(Qt::PointingHandCursor);
        connect(menuButton, &QPushButton::clicked, this, [this] {
            if (DesktopIntegration::isInMenu()) {
                DesktopIntegration::removeFromMenu();
            } else {
                const QString error = DesktopIntegration::addToMenu();
                if (!error.isEmpty())
                    QMessageBox::warning(this, tr("Could not add FocusPath"), error);
            }
            refreshMenuRow();
        });
        auto *menuBox = new QVBoxLayout;
        menuBox->setSpacing(2);
        menuBox->addWidget(menuTitle);
        menuBox->addWidget(menuState);
        grid->addLayout(menuBox, 1, 0, 1, 2);
        grid->addWidget(menuButton, 1, 2, Qt::AlignVCenter);
        refreshMenuRow();
    }

    auto *languageTitle = new QLabel(tr("Language"));
    languageTitle->setStyleSheet("font-weight:600;");
    auto *languageNote = dim(canChangeLanguage ? tr("FocusPath reopens this window in the new language.")
                                               : tr("Available after the current session ends."));
    auto *language = new QComboBox;
    for (const QString &code : Language::available())
        language->addItem(Language::nativeName(code), code);
    language->setCurrentIndex(language->findData(Language::applied()));
    language->setEnabled(canChangeLanguage);
    connect(language, &QComboBox::activated, this, [this, language] {
        const QString code = language->currentData().toString();
        if (code == Language::applied())
            return;
        emit languageChosen(code);
        accept();
    });
    auto *languageBox = new QVBoxLayout;
    languageBox->setSpacing(2);
    languageBox->addWidget(languageTitle);
    languageBox->addWidget(languageNote);
    const int languageRow = grid->rowCount();
    grid->addLayout(languageBox, languageRow, 0, 1, 2);
    grid->addWidget(language, languageRow, 2, Qt::AlignVCenter);

    auto *themeTitle = new QLabel(tr("Appearance"));
    themeTitle->setStyleSheet("font-weight:600;");
    auto *themeNote = dim(canChangeLanguage ? tr("FocusPath reopens this window with the new look.")
                                            : tr("Available after the current session ends."));
    auto *theme = new QComboBox;
    theme->addItem(tr("System"), Theme::modeCode(Theme::Mode::System));
    theme->addItem(tr("Light"), Theme::modeCode(Theme::Mode::Light));
    theme->addItem(tr("Dark"), Theme::modeCode(Theme::Mode::Dark));
    theme->setCurrentIndex(theme->findData(Theme::modeCode(Theme::mode())));
    theme->setEnabled(canChangeLanguage);
    connect(theme, &QComboBox::activated, this, [this, theme] {
        const QString code = theme->currentData().toString();
        if (code == Theme::modeCode(Theme::mode()))
            return;
        emit themeChosen(code);
        accept();
    });
    auto *themeBox = new QVBoxLayout;
    themeBox->setSpacing(2);
    themeBox->addWidget(themeTitle);
    themeBox->addWidget(themeNote);
    const int themeRow = grid->rowCount();
    grid->addLayout(themeBox, themeRow, 0, 1, 2);
    grid->addWidget(theme, themeRow, 2, Qt::AlignVCenter);
    root->addWidget(details);
    root->addSpacing(18);

    // Actions ------------------------------------------------------------
    auto *actions = new QHBoxLayout;
    auto *tour = new QPushButton(tr("Show welcome tour"));
    tour->setCursor(Qt::PointingHandCursor);
    connect(tour, &QPushButton::clicked, this, [this] {
        emit tourRequested();
        accept();
    });
    auto *site = new QPushButton(tr("Website"));
    site->setProperty("variant", "flat");
    site->setCursor(Qt::PointingHandCursor);
    connect(site, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl(QString::fromLatin1(AppInfo::Homepage)));
    });
    auto *close = new QPushButton(tr("Close"));
    close->setProperty("variant", "suggested");
    close->setCursor(Qt::PointingHandCursor);
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    actions->addWidget(tour);
    actions->addWidget(site);
    actions->addStretch();
    actions->addWidget(close);
    root->addLayout(actions);
}

void AboutDialog::refreshMenuRow()
{
    const bool in = DesktopIntegration::isInMenu();
    menuState->setText(in ? tr("FocusPath is in your applications menu.")
                          : tr("Add this AppImage to your applications menu."));
    menuButton->setText(in ? tr("Remove") : tr("Add"));
}
