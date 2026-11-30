#include "AboutDialog.h"

#include "AppInfo.h"
#include "AppPaths.h"
#include "DesktopIntegration.h"
#include "Theme.h"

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

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("About FocusPath");
    setModal(true);
    setFixedWidth(480);

    auto *root = new QVBoxLayout(this);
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

    auto *version = dim(QString("Version %1").arg(AppInfo::Version));
    version->setAlignment(Qt::AlignHCenter);
    root->addWidget(version);
    root->addSpacing(10);

    auto *blurb = new QLabel("Track focus sessions and see where your attention went.");
    blurb->setWordWrap(true);
    blurb->setAlignment(Qt::AlignHCenter);
    root->addWidget(blurb);

    auto *credits = dim("Made by Ali Haydar Sucu, Alpdoğan Kurt, Burak Semih Bileci and "
                        "Mehmet Fatih Şenal. Released under the MIT licence.");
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

    auto *dataTitle = new QLabel("Your data");
    dataTitle->setStyleSheet("font-weight:600;");
    auto *dataPath = dim(shortPath(AppPaths::dataDir()));
    dataPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *openData = new QPushButton("Open");
    openData->setProperty("variant", "flat");
    openData->setCursor(Qt::PointingHandCursor);
    connect(openData, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::dataDir()));
    });
    auto *dataBox = new QVBoxLayout;
    dataBox->setSpacing(2);
    dataBox->addWidget(dataTitle);
    dataBox->addWidget(dataPath);
    grid->addLayout(dataBox, 0, 0, 1, 2);
    grid->addWidget(openData, 0, 2, Qt::AlignVCenter);

    if (DesktopIntegration::isAppImage()) {
        auto *menuTitle = new QLabel("Applications menu");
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
                    QMessageBox::warning(this, "Could not add FocusPath", error);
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
    root->addWidget(details);
    root->addSpacing(18);

    // Actions ------------------------------------------------------------
    auto *actions = new QHBoxLayout;
    auto *tour = new QPushButton("Show welcome tour");
    tour->setCursor(Qt::PointingHandCursor);
    connect(tour, &QPushButton::clicked, this, [this] {
        emit tourRequested();
        accept();
    });
    auto *site = new QPushButton("Website");
    site->setProperty("variant", "flat");
    site->setCursor(Qt::PointingHandCursor);
    connect(site, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl(QString::fromLatin1(AppInfo::Homepage)));
    });
    auto *close = new QPushButton("Close");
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
    menuState->setText(in ? "FocusPath is in your applications menu."
                          : "Add this AppImage to your applications menu.");
    menuButton->setText(in ? "Remove" : "Add");
}
