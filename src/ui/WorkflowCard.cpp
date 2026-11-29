#include "WorkflowCard.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QLabel>
#include <QMenu>

WorkflowCard::WorkflowCard(const Workflow &wf, QWidget *parent)
    : QFrame(parent), workflow(wf)
{
    workflowName = QString::fromStdString(wf.getName());
    duration = static_cast<int>(wf.getDuration());

    for (const auto &app : wf.getApps()) {
        apps.append(QString::fromStdString(app));
    }

    setupUI();
    setData();
}

void WorkflowCard::setupUI() {
    setObjectName("WorkflowCard");
    setProperty("card", true);
    setProperty("interactive", true);
    setAttribute(Qt::WA_StyledBackground, true);
    // Fixed width keeps the grid tidy; height follows the content so the app
    // list is never squeezed.
    setFixedWidth(280);
    setMinimumHeight(232);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 18);
    mainLayout->setSpacing(12);

    // Top row: icon badge and overflow menu.
    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->setSpacing(8);

    iconCircle = new QFrame();
    iconCircle->setFixedSize(44, 44);

    iconLabel = new QLabel(iconCircle);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setStyleSheet("border:none; background:transparent;");

    QVBoxLayout *iconInnerLayout = new QVBoxLayout(iconCircle);
    iconInnerLayout->setContentsMargins(0, 0, 0, 0);
    iconInnerLayout->addWidget(iconLabel);

    menuButton = new QPushButton();
    menuButton->setProperty("variant", "flat");
    menuButton->setFixedSize(32, 32);
    menuButton->setIcon(IconProvider::tintedIcon("view-more-symbolic",
                                                 Theme::textSecondary(), 16));
    menuButton->setIconSize(QSize(16, 16));
    menuButton->setCursor(Qt::PointingHandCursor);
    menuButton->setStyleSheet("QPushButton::menu-indicator { image:none; width:0; }");

    QMenu *menu = new QMenu(this);
    QAction *deleteAction = new QAction("Delete", menu);
    menu->addAction(deleteAction);
    menuButton->setMenu(menu);

    connect(deleteAction, &QAction::triggered, this, [this]() {
        emit deleteClicked(workflow);
    });

    topLayout->addWidget(iconCircle);
    topLayout->addStretch();
    topLayout->addWidget(menuButton);

    // Workflow name + duration.
    nameLabel = new QLabel();
    nameLabel->setStyleSheet(
        QString("font-size:16px; font-weight:700; color:%1; background:transparent;")
            .arg(Theme::hex(Theme::textPrimary())));

    durationLabel = new QLabel();
    durationLabel->setProperty("role", "dim");

    // Included apps caption + list.
    QLabel *includedLabel = new QLabel("INCLUDED APPS");
    includedLabel->setStyleSheet(
        "font-size:10px; font-weight:700; letter-spacing:1px; background:transparent;");
    includedLabel->setProperty("role", "dim");

    appsLabel = new QLabel();
    appsLabel->setStyleSheet(
        QString("font-size:12px; color:%1; background:transparent;")
            .arg(Theme::hex(Theme::textSecondary())));
    appsLabel->setWordWrap(true);

    startButton = new QPushButton("Start Session");
    startButton->setProperty("variant", "suggested");
    startButton->setIcon(IconProvider::tintedIcon("media-playback-start-symbolic",
                                                  QColor("#ffffff"), 16));
    startButton->setIconSize(QSize(16, 16));
    startButton->setFixedHeight(38);
    startButton->setCursor(Qt::PointingHandCursor);

    connect(startButton, &QPushButton::clicked, this, [this]() {
        emit startSessionClicked(workflow);
    });

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(nameLabel);
    mainLayout->addWidget(durationLabel);
    mainLayout->addSpacing(2);
    mainLayout->addWidget(includedLabel);
    mainLayout->addWidget(appsLabel);
    mainLayout->addStretch();
    mainLayout->addWidget(startButton);
}

void WorkflowCard::setData() {
    nameLabel->setText(workflowName);
    durationLabel->setText(QString("%1 minutes").arg(duration));

    QString appsText;
    int count = qMin(static_cast<int>(apps.size()), 3);
    for (int i = 0; i < count; ++i) {
        if (i > 0) appsText += "\n";
        QString appName = apps.at(i);
        if (appName.length() > 20)
            appName = appName.left(18) + "…";
        appsText += "• " + appName;
    }
    if (apps.size() > 3)
        appsText += QString("\n• +%1 more").arg(apps.size() - 3);
    if (appsText.isEmpty())
        appsText = "No apps selected";
    appsLabel->setText(appsText);

    const QColor bgColor = getColorForWorkflow(workflowName);
    iconCircle->setStyleSheet(
        QString("background-color:%1; border-radius:12px; border:none;").arg(bgColor.name()));

    const QString iconFromWorkflow = QString::fromStdString(workflow.getIcon());
    if (!iconFromWorkflow.isEmpty()) {
        iconLabel->setPixmap(QPixmap());
        iconLabel->setText(iconFromWorkflow);
    } else {
        iconLabel->setPixmap(QPixmap());
        iconLabel->setText(workflowName.left(1).toUpper());
    }
    iconLabel->setStyleSheet(Theme::badgeTextCss(iconLabel->text(), 22));
}

QColor WorkflowCard::getColorForWorkflow(const QString &name) {
    QString lowerName = name.toLower();

    if (lowerName.contains("code") || lowerName.contains("program"))
        return QColor(50, 50, 50);
    if (lowerName.contains("design"))
        return QColor(255, 87, 34);
    if (lowerName.contains("read"))
        return QColor(255, 193, 7);
    if (lowerName.contains("email") || lowerName.contains("mail"))
        return QColor(66, 133, 244);

    const QColor defaultColors[] = {
        QColor(102, 187, 106), QColor(66, 133, 244), QColor(171, 71, 188),
        QColor(255, 112, 67),  QColor(38, 166, 154)
    };
    return defaultColors[qHash(name) % 5];
}
