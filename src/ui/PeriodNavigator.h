#pragma once

// "‹  This week  ›" — steps through weeks (Monday to Sunday) for the
// dashboard and history overviews. Never moves past the current week.

#include <QDate>
#include <QWidget>

class QLabel;
class QPushButton;

class PeriodNavigator : public QWidget
{
    Q_OBJECT
public:
    explicit PeriodNavigator(QWidget *parent = nullptr);

    /// 0 = this week, -1 = last week, ...
    int offset() const { return m_offset; }
    void setOffset(int offset);

    /// Monday of the selected week.
    QDate weekStart() const;
    /// Last day of the selected week that has already happened (today for the
    /// current week, Sunday otherwise).
    QDate weekEnd() const;
    bool isCurrentWeek() const { return m_offset == 0; }

    /// "This week", "Last week" or "16 – 22 Nov".
    QString label() const;

signals:
    void changed();

private:
    void refresh();

    int m_offset = 0;
    QPushButton *m_prev{};
    QPushButton *m_next{};
    QLabel *m_label{};
};
