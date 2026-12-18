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
    connect(menu->addAction(tr("Edit")), &QAction::triggered, this, [this]() {
        emit editClicked(workflow);
    });
    QAction *deleteAction = new QAction(tr("Delete"), menu);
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
        QString("font-size:16px; font-weight:600; color:%1; background:transparent;")
            .arg(Theme::hex(Theme::textPrimary())));

    durationLabel = new QLabel();
    durationLabel->setProperty("role", "dim");

    // Included apps caption + list.
    QLabel *includedLabel = new QLabel(tr("Included apps"));
    includedLabel->setProperty("role", "caption");

    appsLabel = new QLabel();
    appsLabel->setStyleSheet(
        QString("font-size:12px; color:%1; background:transparent;")
            .arg(Theme::hex(Theme::textSecondary())));
    appsLabel->setWordWrap(true);

    startButton = new QPushButton(tr("Start session"));
    startButton->setProperty("variant", "start");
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
    durationLabel->setText(tr("%n minute(s)", nullptr, int(duration)));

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
        appsText += tr("\n• +%1 more").arg(apps.size() - 3);
    if (appsText.isEmpty())
        appsText = tr("No apps selected");
    appsLabel->setText(appsText);

    iconCircle->setStyleSheet(Theme::badgeFrameCss(12));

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

