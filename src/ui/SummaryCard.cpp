#include "SummaryCard.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

SummaryCard::SummaryCard(const QString &title,
                         const QString &value,
                         const QString &caption,
                         const QString &iconName,
                         QWidget *parent)
    : QFrame(parent)
{
    setProperty("card", true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);

    if (!iconName.isEmpty()) {
        auto *icon = new QLabel(this);
        icon->setPixmap(IconProvider::tintedPixmap(iconName, Theme::accent(), 16));
        titleRow->addWidget(icon);
    }

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setProperty("role", "dim");
    titleLabel->setStyleSheet(
        QString("font-size:12px; font-weight:600; color:%1;")
            .arg(Theme::hex(Theme::textSecondary())));

    titleRow->addWidget(titleLabel);
    titleRow->addStretch();

    valueLabel = new QLabel(value, this);
    valueLabel->setStyleSheet(
        QString("font-size:24px; font-weight:700; color:%1;")
            .arg(Theme::hex(Theme::textPrimary())));

    captionLabel = new QLabel(caption, this);
    captionLabel->setProperty("role", "dim");
    captionLabel->setWordWrap(true);
    captionLabel->setVisible(!caption.isEmpty());

    layout->addLayout(titleRow);
    layout->addWidget(valueLabel);
    layout->addWidget(captionLabel);
}

void SummaryCard::setValue(const QString &value)
{
    valueLabel->setText(value);
}

void SummaryCard::setCaption(const QString &caption)
{
    captionLabel->setText(caption);
    captionLabel->setVisible(!caption.isEmpty());
}
