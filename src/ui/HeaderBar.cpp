#include "HeaderBar.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QWindow>

namespace {

/// A flat window-control button (minimize / maximize / close) that recolors its
/// symbolic icon on hover. The close button turns red.
class WindowControlButton : public QPushButton
{
public:
    explicit WindowControlButton(const QString &iconName, QWidget *parent = nullptr)
        : QPushButton(parent), m_iconName(iconName)
    {
        setProperty("headercontrol", true);
        setFixedSize(26, 26);
        setCursor(Qt::ArrowCursor);
        setFlat(true);
        applyIcon();
    }

protected:
    void enterEvent(QEnterEvent *event) override
    {
        QPushButton::enterEvent(event);
        m_hovered = true;
        applyIcon();
    }
    void leaveEvent(QEvent *event) override
    {
        QPushButton::leaveEvent(event);
        m_hovered = false;
        applyIcon();
    }

private:
    void applyIcon()
    {
        QColor tint = m_hovered ? Theme::textPrimary() : Theme::textSecondary();
        if (m_hovered && m_iconName == "window-close-symbolic")
            tint = QColor("#ffffff");
        setIcon(IconProvider::tintedIcon(m_iconName, tint, 16));
    }

    QString m_iconName;
    bool m_hovered = false;
};

} // namespace

HeaderBar::HeaderBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("HeaderBar");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(Theme::Metrics::headerHeight);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 0, 8, 0);
    layout->setSpacing(10);

    auto *titleBox = new QWidget(this);
    auto *titleLayout = new QVBoxLayout(titleBox);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);

    titleLabel = new QLabel(this);
    titleLabel->setObjectName("HeaderTitle");
    subtitleLabel = new QLabel(this);
    subtitleLabel->setObjectName("HeaderSubtitle");
    subtitleLabel->hide();

    titleLayout->addWidget(titleLabel);
    titleLayout->addWidget(subtitleLabel);

    layout->addWidget(titleBox);
    layout->addStretch();

    actionLayout = new QHBoxLayout();
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(6);
    layout->addLayout(actionLayout);

    if (Theme::nativeFrame)
        return; // the system title bar has the window controls

    layout->addSpacing(6);

    auto *minBtn = new WindowControlButton("window-minimize-symbolic", this);
    auto *maxBtn = new WindowControlButton("window-maximize-symbolic", this);
    auto *closeBtn = new WindowControlButton("window-close-symbolic", this);
    closeBtn->setProperty("headercontrol", "close");

    connect(minBtn, &QPushButton::clicked, this, [this]() { window()->showMinimized(); });
    connect(maxBtn, &QPushButton::clicked, this, [this]() {
        window()->isMaximized() ? window()->showNormal() : window()->showMaximized();
    });
    connect(closeBtn, &QPushButton::clicked, this, [this]() { window()->close(); });

    layout->addWidget(minBtn);
    layout->addWidget(maxBtn);
    layout->addWidget(closeBtn);
}

void HeaderBar::setTitle(const QString &title)
{
    titleLabel->setText(title);
}

void HeaderBar::setSubtitle(const QString &subtitle)
{
    subtitleLabel->setText(subtitle);
    subtitleLabel->setVisible(!subtitle.isEmpty());
}

void HeaderBar::addAction(QWidget *widget)
{
    actionLayout->addWidget(widget);
}

void HeaderBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && window() && window()->windowHandle()) {
        window()->windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}
