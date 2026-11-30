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

    // No icon tile: the label names the number, an icon would only repeat it.
    Q_UNUSED(iconName);

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setProperty("role", "caption");

    titleRow->addWidget(titleLabel);
    titleRow->addStretch();

    valueLabel = new QLabel(value, this);
    valueLabel->setStyleSheet(
        QString("font-size:22px; font-weight:600; color:%1;")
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

void SummaryCard::setFlat(bool flat)
{
    setProperty("card", !flat);
    if (flat)
        layout()->setContentsMargins(0, 4, 0, 4);
    style()->unpolish(this);
    style()->polish(this);
}

void SummaryCard::setCaption(const QString &caption)
{
    captionLabel->setText(caption);
    captionLabel->setVisible(!caption.isEmpty());
}
