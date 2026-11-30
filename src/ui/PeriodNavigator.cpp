#include "PeriodNavigator.h"

#include "IconProvider.h"
#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>

namespace {

QPushButton *stepButton(const char *icon, const QString &tip)
{
    auto *b = new QPushButton;
    b->setProperty("variant", "step");
    b->setFixedSize(28, 28);
    b->setIconSize(QSize(16, 16));
    b->setIcon(IconProvider::tintedIcon(icon, Theme::textSecondary(), 16));
    b->setToolTip(tip);
    b->setAccessibleName(tip);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

PeriodNavigator::PeriodNavigator(QWidget *parent)
    : QWidget(parent)
{
    auto *l = new QHBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(6);

    m_prev = stepButton("go-previous-symbolic", tr("Previous week"));
    m_next = stepButton("go-next-symbolic", tr("Next week"));
    m_label = new QLabel;
    m_label->setProperty("role", "section");
    m_label->setAlignment(Qt::AlignCenter);
    // Wide enough for "16 – 22 Nov" so the arrows don't jump while stepping.
    m_label->setMinimumWidth(QFontMetrics(m_label->font()).horizontalAdvance("28 Sep – 4 Oct") + 16);

    l->addWidget(m_prev);
    l->addWidget(m_label);
    l->addWidget(m_next);

    connect(m_prev, &QPushButton::clicked, this, [this] { setOffset(m_offset - 1); });
    connect(m_next, &QPushButton::clicked, this, [this] { setOffset(m_offset + 1); });
    refresh();
}

void PeriodNavigator::setOffset(int offset)
{
    offset = qMin(0, offset);
    if (offset == m_offset)
        return;
    m_offset = offset;
    refresh();
    emit changed();
}

QDate PeriodNavigator::weekStart() const
{
    const QDate today = QDate::currentDate();
    return today.addDays(-(today.dayOfWeek() - 1)).addDays(7 * m_offset);
}

QDate PeriodNavigator::weekEnd() const
{
    return isCurrentWeek() ? QDate::currentDate() : weekStart().addDays(6);
}

QString PeriodNavigator::label() const
{
    if (m_offset == 0)
        return tr("This week");
    if (m_offset == -1)
        return tr("Last week");
    const QDate a = weekStart();
    const QDate b = a.addDays(6);
    return a.month() == b.month()
               ? QString("%1 – %2").arg(a.day()).arg(QLocale().toString(b, "d MMM"))
               : QString("%1 – %2").arg(QLocale().toString(a, "d MMM"), QLocale().toString(b, "d MMM"));
}

void PeriodNavigator::refresh()
{
    m_label->setText(label());
    m_next->setEnabled(m_offset < 0);
}
