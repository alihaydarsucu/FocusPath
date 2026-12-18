#include "TemplatesPage.h"
#include "AppPaths.h"
#include "Theme.h"
#include "IconProvider.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QDir>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDebug>
#include <QMessageBox>
#include <QFile>

TemplatesPage::TemplatesPage(QWidget *parent)
    : QWidget(parent), currentSortIndex(0)
{
    setupUI();
    loadFavoriteWorkflows();
    filterAndSortWorkflows();
}

void TemplatesPage::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 24, 28, 28);
    mainLayout->setSpacing(18);

    // Header section.
    QVBoxLayout *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(2);

    QLabel *title = new QLabel(tr("Templates"));
    title->setProperty("role", "heading");

    QLabel *subtitle = new QLabel(tr("Save your favourite setups and reuse them in one click."));
    subtitle->setProperty("role", "subtitle");

    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);

    // Search and sort section.
    QHBoxLayout *controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);

    searchBox = new QLineEdit();
    searchBox->setPlaceholderText(tr("Search templates…"));
    searchBox->setClearButtonEnabled(true);
    searchBox->setFixedHeight(36);
    searchBox->setMaximumWidth(320);
    searchBox->addAction(IconProvider::tintedIcon("edit-find-symbolic",
                                                  Theme::textMuted(), 16),
                         QLineEdit::LeadingPosition);

    connect(searchBox, &QLineEdit::textChanged, this, &TemplatesPage::onSearchTextChanged);

    QLabel *sortLabel = new QLabel(tr("Sort by"));
    sortLabel->setProperty("role", "dim");

    sortCombo = new QComboBox();
    sortCombo->addItem(tr("Name (A–Z)"));
    sortCombo->addItem(tr("Name (Z–A)"));
    sortCombo->addItem(tr("Duration (short–long)"));
    sortCombo->addItem(tr("Duration (long–short)"));
    sortCombo->addItem(tr("Recently created"));
    sortCombo->setFixedHeight(36);
    sortCombo->setFixedWidth(190);
    sortCombo->setCursor(Qt::PointingHandCursor);

    connect(sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TemplatesPage::onSortChanged);

    controlsLayout->addWidget(searchBox);
    controlsLayout->addStretch();
    controlsLayout->addWidget(sortLabel);
    controlsLayout->addWidget(sortCombo);

    // Scroll area for workflow cards.
    scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    cardsContainer = new QWidget();
    cardsLayout = new QGridLayout(cardsContainer);
    cardsLayout->setSpacing(18);
    cardsLayout->setContentsMargins(0, 0, 0, 0);
    cardsLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    scrollArea->setWidget(cardsContainer);

    auto *newButton = new QPushButton(tr("New template"));
    newButton->setProperty("variant", "suggested");
    newButton->setIcon(IconProvider::tintedIcon("list-add-symbolic", QColor("#ffffff"), 16));
    newButton->setMinimumHeight(38);
    newButton->setCursor(Qt::PointingHandCursor);
    connect(newButton, &QPushButton::clicked, this, &TemplatesPage::newTemplateRequested);

    auto *headerLayout = new QHBoxLayout();
    headerLayout->addLayout(titleLayout, 1);
    headerLayout->addWidget(newButton, 0, Qt::AlignVCenter);

    mainLayout->addLayout(headerLayout);
    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(scrollArea, 1);
}

void TemplatesPage::loadFavoriteWorkflows() {
    allWorkflows.clear();

    const QString workflowsDir = AppPaths::workflowsDir();

    QDir dir(workflowsDir);

    // Get all JSON files
    QStringList filters;
    filters << "*.json";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Time);

    for (const QFileInfo &fileInfo : fileList) {
        try {
            Workflow workflow = Workflow::loadWorkflowFromFile(fileInfo.absoluteFilePath());
            
            // Only add favorite workflows
            if (workflow.getIsFavorite()) {
                allWorkflows.append(workflow);
            }
        } catch (...) {
            qDebug() << "Error loading workflow from:" << fileInfo.fileName();
        }
    }

    qDebug() << "Loaded" << allWorkflows.size() << "favorite workflows";
}

void TemplatesPage::displayWorkflows() {
    // Clear existing cards
    QLayoutItem *item;
    while ((item = cardsLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    if (filteredWorkflows.isEmpty()) {
        QFrame *empty = new QFrame();
        empty->setProperty("card", true);
        empty->setMinimumHeight(220);
        auto *emptyLayout = new QVBoxLayout(empty);
        emptyLayout->setContentsMargins(24, 40, 24, 40);
        emptyLayout->setSpacing(10);
        emptyLayout->setAlignment(Qt::AlignCenter);

        QLabel *emptyIcon = new QLabel();
        emptyIcon->setPixmap(IconProvider::tintedPixmap("starred-symbolic",
                                                        Theme::textMuted(), 36));
        emptyIcon->setAlignment(Qt::AlignCenter);

        QLabel *emptyLabel = new QLabel(tr("No templates yet"));
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(
            QString("font-size:16px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        QLabel *emptyHint = new QLabel(
            tr("Create one with New template, or save a session as a template while setting it up."));
        emptyHint->setAlignment(Qt::AlignCenter);
        emptyHint->setWordWrap(true);
        emptyHint->setProperty("role", "dim");

        emptyLayout->addWidget(emptyIcon);
        emptyLayout->addWidget(emptyLabel);
        emptyLayout->addWidget(emptyHint);
        cardsLayout->addWidget(empty, 0, 0, 1, 3);
        return;
    }

    int row = 0;
    int col = 0;
    const int columns = 3;

    for (const Workflow &workflow : filteredWorkflows) {
        WorkflowCard *card = new WorkflowCard(workflow);
        connect(card, &WorkflowCard::startSessionClicked, 
                this, &TemplatesPage::onWorkflowStartRequested);
        connect(card, &WorkflowCard::editClicked,
                this, &TemplatesPage::editTemplateRequested);
        connect(card, &WorkflowCard::deleteClicked,
                this, &TemplatesPage::onWorkflowDeleteRequested);
        
        cardsLayout->addWidget(card, row, col);
        
        col++;
        if (col >= columns) {
            col = 0;
            row++;
        }
    }

    // Add stretch to push cards to top
    cardsLayout->setRowStretch(row + 1, 1);
}

void TemplatesPage::filterAndSortWorkflows() {
    filteredWorkflows = allWorkflows;

    // Filter by search text
    if (!currentSearchText.isEmpty()) {
        QVector<Workflow> filtered;
        for (const Workflow &wf : filteredWorkflows) {
            QString name = QString::fromStdString(wf.getName()).toLower();
            if (name.contains(currentSearchText.toLower())) {
                filtered.append(wf);
            }
        }
        filteredWorkflows = filtered;
    }

    // Sort based on selection
    switch (currentSortIndex) {
        case 0: // Name A-Z
            std::sort(filteredWorkflows.begin(), filteredWorkflows.end(),
                     [](const Workflow &a, const Workflow &b) {
                         return QString::fromStdString(a.getName()).toLower() < 
                                QString::fromStdString(b.getName()).toLower();
                     });
            break;
        case 1: // Name Z-A
            std::sort(filteredWorkflows.begin(), filteredWorkflows.end(),
                     [](const Workflow &a, const Workflow &b) {
                         return QString::fromStdString(a.getName()).toLower() > 
                                QString::fromStdString(b.getName()).toLower();
                     });
            break;
        case 2: // Duration Short-Long
            std::sort(filteredWorkflows.begin(), filteredWorkflows.end(),
                     [](const Workflow &a, const Workflow &b) {
                         return a.getDuration() < b.getDuration();
                     });
            break;
        case 3: // Duration Long-Short
            std::sort(filteredWorkflows.begin(), filteredWorkflows.end(),
                     [](const Workflow &a, const Workflow &b) {
                         return a.getDuration() > b.getDuration();
                     });
            break;
        case 4: // Recently Created
            std::sort(filteredWorkflows.begin(), filteredWorkflows.end(),
                     [](const Workflow &a, const Workflow &b) {
                         return QString::fromStdString(a.getDate()) > 
                                QString::fromStdString(b.getDate());
                     });
            break;
    }

    displayWorkflows();
}

void TemplatesPage::onSearchTextChanged(const QString &text) {
    currentSearchText = text;
    filterAndSortWorkflows();
}

void TemplatesPage::onSortChanged(int index) {
    currentSortIndex = index;
    filterAndSortWorkflows();
}

void TemplatesPage::onWorkflowStartRequested(const Workflow &workflow) {
    // Create a mutable copy to pass to the signal
    Workflow mutableWorkflow = workflow;
    emit startWorkflow(mutableWorkflow);
}

void TemplatesPage::onWorkflowDeleteRequested(const Workflow &workflow) {
    QMessageBox msg(this);
    msg.setWindowTitle(tr("Delete template"));
    msg.setText(tr("Delete the template \u201c%1\u201d?").arg(QString::fromStdString(workflow.getName())));
    msg.setInformativeText(tr("Past sessions started from it are kept."));
    msg.setIcon(QMessageBox::Warning);

    QPushButton *yesBtn = msg.addButton(tr("Delete"), QMessageBox::DestructiveRole);
    msg.addButton(tr("Cancel"), QMessageBox::RejectRole);
    msg.exec();

    if (msg.clickedButton() != yesBtn) return;

    QFile::remove(workflow.getFilePath());
    refreshWorkflows();
}

void TemplatesPage::refreshWorkflows() {
    loadFavoriteWorkflows();
    filterAndSortWorkflows();
}
