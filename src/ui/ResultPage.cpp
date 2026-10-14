#include "ResultPage.h"

#include "Theme.h"
#include "IconProvider.h"
#include "SummaryCard.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStringList>
#include <QSvgRenderer>
#include <QVBoxLayout>

ResultPage::ResultPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void ResultPage::setupUI()
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ---- Scrollable content -------------------------------------------
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget();
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    // Header.
    auto *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(2);

    auto *title = new QLabel("Session report");
    title->setProperty("role", "heading");

    auto *metaRow = new QHBoxLayout();
    metaRow->setSpacing(8);
    workflowNameLabel = new QLabel("—");
    workflowNameLabel->setStyleSheet(
        QString("font-size:13px; font-weight:700; color:%1;")
            .arg(Theme::hex(Theme::textSecondary())));
    statusLabel = new QLabel("Awaiting workflow results");
    statusLabel->setProperty("role", "dim");
    metaRow->addWidget(workflowNameLabel);
    metaRow->addWidget(statusLabel);
    metaRow->addStretch();

    titleLayout->addWidget(title);
    titleLayout->addLayout(metaRow);
    layout->addLayout(titleLayout);

    // Metric cards (3 x 2).
    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(16);

    focusCard = new SummaryCard("Focused time", "—", "time in tracked apps",
                                "appointment-new-symbolic");
    unfocusCard = new SummaryCard("Unfocused time", "—", "time elsewhere",
                                  "appointment-missed-symbolic");
    focusRateCard = new SummaryCard("Focus rate", "—", "share of the session",
                                    "object-select-symbolic");
    distractionCard = new SummaryCard("Distractions", "—", "context switches",
                                      "dialog-warning-symbolic");
    longestFocusCard = new SummaryCard("Longest focus", "—", "uninterrupted",
                                       "media-playback-start-symbolic");
    longestDistractCard = new SummaryCard("Longest distraction", "—", "away from task",
                                          "media-playback-pause-symbolic");

    grid->addWidget(focusCard, 0, 0);
    grid->addWidget(unfocusCard, 0, 1);
    grid->addWidget(focusRateCard, 0, 2);
    grid->addWidget(distractionCard, 1, 0);
    grid->addWidget(longestFocusCard, 1, 1);
    grid->addWidget(longestDistractCard, 1, 2);
    for (int c = 0; c < 3; ++c)
        grid->setColumnStretch(c, 1);

    layout->addLayout(grid);

    auto makeChartCard = [](const QString &title, const QString &iconName, int chartHeight,
                            QSvgWidget *&out) -> QFrame * {
        auto *card = new QFrame();
        card->setProperty("card", true);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 18);
        cardLayout->setSpacing(10);

        auto *head = new QHBoxLayout();
        head->setSpacing(8);
        auto *icon = new QLabel();
        icon->setPixmap(IconProvider::tintedPixmap(iconName, Theme::accent(), 16));
        auto *label = new QLabel(title);
        label->setProperty("role", "section");
        head->addWidget(icon);
        head->addWidget(label);
        head->addStretch();
        cardLayout->addLayout(head);

        out = new QSvgWidget(card);
        out->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        out->setFixedHeight(chartHeight);
        cardLayout->addWidget(out);
        return card;
    };

    layout->addWidget(makeChartCard("Usage table", "view-list-symbolic", 340, usageChart));
    layout->addWidget(makeChartCard("Timeline", "document-open-recent-symbolic", 340, timelineChart));

    auto *chartRow = new QHBoxLayout();
    chartRow->setSpacing(16);
    chartRow->addWidget(makeChartCard("App distribution", "view-app-grid-symbolic", 300, pieChart), 1);
    chartRow->addWidget(makeChartCard("Attention stats", "power-profile-performance-symbolic",
                                      300, statsChart), 1);
    layout->addLayout(chartRow);

    // Session details.
    auto *detailsCard = new QFrame();
    detailsCard->setProperty("card", true);
    auto *detailsLayout = new QVBoxLayout(detailsCard);
    detailsLayout->setContentsMargins(18, 16, 18, 18);
    detailsLayout->setSpacing(12);

    auto *detailsTitle = new QLabel("Session details");
    detailsTitle->setProperty("role", "section");
    detailsLayout->addWidget(detailsTitle);

    auto *detailsGrid = new QGridLayout();
    detailsGrid->setHorizontalSpacing(16);
    detailsGrid->setVerticalSpacing(10);
    detailsGrid->setColumnStretch(1, 1);

    auto *appsTitle = new QLabel("Tracked apps");
    appsTitle->setProperty("role", "dim");
    appsLabel = new QLabel("—");
    appsLabel->setWordWrap(true);
    appsLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto *logTitle = new QLabel("Log file");
    logTitle->setProperty("role", "dim");
    logPathLabel = new QLabel("—");
    logPathLabel->setWordWrap(true);
    logPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    detailsGrid->addWidget(appsTitle, 0, 0, Qt::AlignTop);
    detailsGrid->addWidget(appsLabel, 0, 1);
    detailsGrid->addWidget(logTitle, 1, 0, Qt::AlignTop);
    detailsGrid->addWidget(logPathLabel, 1, 1);
    detailsLayout->addLayout(detailsGrid);

    layout->addWidget(detailsCard);
    layout->addStretch();

    scrollArea->setWidget(content);
    rootLayout->addWidget(scrollArea, 1);

    // ---- Footer --------------------------------------------------------
    auto *footer = new QWidget(this);
    auto *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(28, 12, 28, 18);

    auto *backBtn = new QPushButton("Back to dashboard");
    backBtn->setProperty("variant", "suggested");
    backBtn->setIcon(IconProvider::tintedIcon("go-previous-symbolic", QColor("#ffffff"), 16));
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, &ResultPage::backRequested);

    footerLayout->addStretch();
    footerLayout->addWidget(backBtn);
    rootLayout->addWidget(footer);
}

void ResultPage::showResults(const AppUsageAnalyzer::AppUsageResult &usage,
                             const AttentionAnalyzer::AttentionStats &attention,
                             const QString &logFile,
                             const std::vector<std::string> &trackedApps,
                             const SessionCharts &charts)
{
    statusLabel->setText("Analysis complete");

    focusCard->setValue(formatMs(usage.listedTime));
    unfocusCard->setValue(formatMs(usage.unlistedTime));
    focusRateCard->setValue(QString::number(usage.listedPercent, 'f', 1) + "%");
    focusRateCard->setCaption(QString("unfocused %1%").arg(usage.unlistedPercent, 0, 'f', 1));
    distractionCard->setValue(QString::number(attention.distractionCount));
    longestFocusCard->setValue(formatMs(attention.longestFocusMs));
    longestDistractCard->setValue(formatMs(attention.longestDistractionMs));

    QStringList apps;
    for (const auto &a : trackedApps)
        apps << QString::fromStdString(a);
    appsLabel->setText(apps.isEmpty() ? "No tracked apps (all apps counted)" : apps.join(", "));
    logPathLabel->setText(logFile);

    auto loadSvg = [](QSvgWidget *w, const std::string &svg) {
        if (!w)
            return;
        QByteArray arr(svg.c_str(), static_cast<int>(svg.size()));
        w->load(arr);
        if (auto *renderer = w->renderer())
            renderer->setAspectRatioMode(Qt::KeepAspectRatio);
    };

    loadSvg(usageChart, charts.usageTable.svgContent);
    loadSvg(timelineChart, charts.timeline.svgContent);
    loadSvg(pieChart, charts.pieChart.svgContent);
    loadSvg(statsChart, charts.statsBox.svgContent);
}

void ResultPage::showMessage(const QString &message)
{
    statusLabel->setText(message);
}

QString ResultPage::formatMs(long long ms)
{
    if (ms <= 0) return "0s";
    long long seconds = ms / 1000;
    long long minutes = seconds / 60;
    long long hours = minutes / 60;
    seconds %= 60;
    minutes %= 60;

    if (hours > 0) {
        return QString("%1h %2m %3s").arg(hours).arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));
    }
    if (minutes > 0) {
        return QString("%1m %2s").arg(minutes).arg(seconds, 2, 10, QChar('0'));
    }
    return QString::number(seconds) + "s";
}

void ResultPage::setWorkflowName(const QString &name)
{
    workflowNameLabel->setText(name);
}
