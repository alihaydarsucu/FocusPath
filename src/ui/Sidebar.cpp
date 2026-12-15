#include "Sidebar.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSvgRenderer>
#include <QVBoxLayout>

namespace {

/// Renders the light-on-dark wordmark at the given height, keeping its aspect.
QPixmap darkWordmark(int height)
{
    QSvgRenderer renderer(QStringLiteral(":/pictures/FocusPath-dark.svg"));
    const QSize def = renderer.defaultSize();
    if (!renderer.isValid() || def.isEmpty())
        return {};
    const int width = qRound(height * double(def.width()) / def.height());
    QPixmap pm(width, height);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    renderer.render(&p, QRectF(0, 0, width, height));
    return pm;
}

} // namespace

Sidebar::Sidebar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("Sidebar");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(Theme::Metrics::sidebarWidth);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 12, 10, 12);
    layout->setSpacing(4);

    // Brand --------------------------------------------------------------
    brandRow = new QWidget(this);
    auto *brandLayout = new QHBoxLayout(brandRow);
    brandLayout->setContentsMargins(6, 4, 6, 10);
    brandLayout->setSpacing(10);

    auto *logo = new QLabel(brandRow);
    // The navy wordmark disappears on the dark sidebar; use the light variant.
    QPixmap logoPix = Theme::isDark() ? darkWordmark(26)
                                      : QPixmap(":/pictures/FocusPath.png");
    if (!logoPix.isNull())
        logo->setPixmap(Theme::isDark() ? logoPix
                                        : logoPix.scaledToHeight(26, Qt::SmoothTransformation));

    auto *brandName = new QLabel("FocusPath", brandRow);
    brandName->setObjectName("SidebarBrand");

    brandLayout->addWidget(logo);
    brandLayout->addWidget(brandName);
    brandLayout->addStretch();
    layout->addWidget(brandRow);

    layout->addSpacing(6);

    // Navigation ---------------------------------------------------------
    buttons = {
        makeNavButton("view-grid-symbolic",            tr("Dashboard"),      0),
        makeNavButton("document-new-symbolic",         tr("Workflow Setup"), 1),
        makeNavButton("document-open-recent-symbolic", tr("History"),        2),
        makeNavButton("starred-symbolic",              tr("Templates"),      3),
    };

    for (auto *b : buttons)
        layout->addWidget(b);

    layout->addStretch();

    // About sits apart from the sections: it opens a dialog, not a page.
    aboutButton = new QPushButton(tr("About"), this);
    aboutButton->setProperty("nav", true);
    aboutButton->setCursor(Qt::PointingHandCursor);
    aboutButton->setIcon(IconProvider::tintedIcon("help-about-symbolic", Theme::textSecondary(), 17));
    aboutButton->setIconSize(QSize(17, 17));
    aboutButton->setMinimumHeight(36);
    connect(aboutButton, &QPushButton::clicked, this, &Sidebar::aboutRequested);
    layout->addWidget(aboutButton);

    setCurrentIndex(0);
}

QPushButton *Sidebar::makeNavButton(const QString &icon, const QString &text, int index)
{
    auto *button = new QPushButton(this);
    button->setProperty("nav", true);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setText(text);
    button->setIcon(IconProvider::toggleIcon(icon, Theme::textSecondary(),
                                             Theme::accentText(), 17));
    button->setIconSize(QSize(17, 17));
    button->setMinimumHeight(36);

    connect(button, &QPushButton::clicked, this, [this, index]() {
        setCurrentIndex(index);
        emit pageRequested(index);
    });

    return button;
}

void Sidebar::setCompact(bool compact)
{
    if (compact == m_compact)
        return;
    m_compact = compact;
    setFixedWidth(compact ? Theme::Metrics::sidebarCompactWidth : Theme::Metrics::sidebarWidth);
    brandRow->setVisible(!compact);
    for (QPushButton *b : buttons + QVector<QPushButton *>{aboutButton}) {
        if (compact) {
            b->setAccessibleName(b->text());
            b->setToolTip(b->text());
            b->setText(QString());
        } else {
            b->setText(b->accessibleName());
            b->setToolTip(QString());
        }
    }
}

void Sidebar::clearSelection()
{
    currentIndex = -1;
    for (QPushButton *b : buttons) {
        b->setAutoExclusive(false); // an exclusive group can't be fully unchecked
        b->setChecked(false);
        b->setAutoExclusive(true);
    }
}

void Sidebar::setCurrentIndex(int index)
{
    if (index < 0 || index >= buttons.size())
        return;
    currentIndex = index;
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setChecked(i == index);
}
