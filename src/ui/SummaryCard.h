#pragma once

// Small statistics surface used across the dashboard and reports:
//   [icon]  Title
//   VALUE
//   caption
// Styled through the global theme (QFrame[card="true"]).

#include <QFrame>

class QLabel;

class SummaryCard : public QFrame
{
    Q_OBJECT

public:
    explicit SummaryCard(const QString &title,
                         const QString &value,
                         const QString &caption = QString(),
                         const QString &iconName = QString(),
                         QWidget *parent = nullptr);

    void setValue(const QString &value);
    void setCaption(const QString &caption);
    /// Drops the card surface, for a cell inside a larger panel.
    void setFlat(bool flat);

private:
    QLabel *valueLabel;
    QLabel *captionLabel;
};
