#include "WorkflowSetupPage.h"
#include "AppPaths.h"
#include "AppCatalog.h"
#include <QTimer>
#include "EmojiSelector.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QVBoxLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QListWidget>
#include <QStackedWidget>
#include <QDir>
#include <QSettings>
#include <QFile>
#include <QIcon>
#include <QSize>
#include <QPushButton>
#include <QButtonGroup>
#include <QDebug>
#include <QLineEdit>
#include <QMessageBox>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QCheckBox>
#include <QSet>
#include <QFont>

// Resolve icon paths from .desktop entries, handling env vars and common icon locations.

WorkflowSetupPage::WorkflowSetupPage(QWidget *parent, bool templateEditor)
    : QWidget(parent), templateEditor(templateEditor), selectedEmoji("🚀")
{
    qDebug() << "[WorkflowSetupPage] Initializing";

    // Broaden icon lookup paths so QIcon::fromTheme can find Snap/Flatpak/pixmaps assets.
    QStringList themePaths = QIcon::themeSearchPaths();
    themePaths << "/usr/share/icons" << "/usr/share/pixmaps" << "/var/lib/snapd/desktop/icons";
    themePaths.removeDuplicates();
    QIcon::setThemeSearchPaths(themePaths);
    if (QIcon::themeName().isEmpty()) {
        QIcon::setThemeName("hicolor");
    }

    // Root layout --------------------------------------------------------
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(28, 24, 28, 28);
    rootLayout->setSpacing(16);

    // Page heading -------------------------------------------------------
    QVBoxLayout *headingBox = new QVBoxLayout();
    headingBox->setSpacing(2);
    headingLabel = new QLabel(templateEditor ? tr("New template") : tr("New session"));
    headingLabel->setProperty("role", "heading");
    QLabel *headingSub = new QLabel(tr("Choose the apps to allow, then set how long you want to focus."));
    headingSub->setProperty("role", "subtitle");
    headingBox->addWidget(headingLabel);
    headingBox->addWidget(headingSub);
    rootLayout->addLayout(headingBox);

    // Segmented switcher -------------------------------------------------
    QFrame *segmentBar = new QFrame();
    segmentBar->setProperty("segment", true);
    segmentBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    QHBoxLayout *segmentLayout = new QHBoxLayout(segmentBar);
    segmentLayout->setContentsMargins(3, 3, 3, 3);
    segmentLayout->setSpacing(3);

    QPushButton *appSetupTab = new QPushButton(tr("App Setup"));
    appSetupTab->setProperty("segment", true);
    appSetupTab->setCheckable(true);
    appSetupTab->setChecked(true);
    appSetupTab->setCursor(Qt::PointingHandCursor);

    QPushButton *durationSetupTab = new QPushButton(tr("Duration Setup"));
    durationSetupTab->setProperty("segment", true);
    durationSetupTab->setCheckable(true);
    durationSetupTab->setCursor(Qt::PointingHandCursor);

    QButtonGroup *segmentGroup = new QButtonGroup(this);
    segmentGroup->setExclusive(true);
    segmentGroup->addButton(appSetupTab, 0);
    segmentGroup->addButton(durationSetupTab, 1);

    segmentLayout->addWidget(appSetupTab);
    segmentLayout->addWidget(durationSetupTab);

    QHBoxLayout *segmentRow = new QHBoxLayout();
    segmentRow->addWidget(segmentBar);
    segmentRow->addStretch();
    rootLayout->addLayout(segmentRow);

    // Content card -------------------------------------------------------
    QFrame *mainCard = new QFrame();
    mainCard->setProperty("card", true);
    QVBoxLayout *cardLayout = new QVBoxLayout(mainCard);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(0);

    stacked = new QStackedWidget();
    cardLayout->addWidget(stacked);
    rootLayout->addWidget(mainCard, 1);

    // Setup both pages.
    setupAppSetupPage();
    setupDurationSetupPage();
    stacked->setCurrentIndex(0);

    // Bottom action bar --------------------------------------------------
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(12);

    QPushButton *backButton = new QPushButton(tr("Back"));
    backButton->setMinimumSize(100, 38);
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QPushButton::clicked, this, &WorkflowSetupPage::onBackClicked);

    QPushButton *actionButton = new QPushButton(tr("Next"));
    actionButton->setProperty("variant", "suggested");
    actionButton->setMinimumSize(150, 38);
    actionButton->setCursor(Qt::PointingHandCursor);
    actionButton->setIcon(IconProvider::tintedIcon("go-next-symbolic", QColor("#ffffff"), 16));
    actionButton->setIconSize(QSize(16, 16));

    buttonLayout->addWidget(backButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(actionButton);
    rootLayout->addLayout(buttonLayout);

    // Tab switching ------------------------------------------------------
    auto setMode = [this, templateEditor, actionButton, appSetupTab, durationSetupTab](int mode) {
        stacked->setCurrentIndex(mode);
        // The tabs are an exclusive group: check the active one (unchecking
        // the other is not possible and left tr("App Setup") highlighted).
        (mode == 0 ? appSetupTab : durationSetupTab)->setChecked(true);
        if (mode == 0) {
            actionButton->setText(tr("Next"));
            Theme::setVariant(actionButton, "suggested");
            actionButton->setIcon(IconProvider::tintedIcon("go-next-symbolic",
                                                           QColor("#ffffff"), 16));
        } else {
            actionButton->setText(templateEditor ? tr("Save template") : tr("Start Tracking"));
            Theme::setVariant(actionButton, templateEditor ? "suggested" : "start");
            actionButton->setIcon(IconProvider::tintedIcon(templateEditor ? "document-save-symbolic"
                                                                          : "media-playback-start-symbolic",
                                                           QColor("#ffffff"), 16));
        }
    };

    connect(appSetupTab, &QPushButton::clicked, this, [setMode]() { setMode(0); });
    connect(durationSetupTab, &QPushButton::clicked, this, [setMode]() { setMode(1); });

    connect(actionButton, &QPushButton::clicked, this, [this, setMode]() {
        if (stacked->currentIndex() == 0)
            setMode(1);
        else
            onStartWorkflowClicked();
    });

    // Building ~130 rows with icons takes ~300 ms: do it right after the
    // window is shown instead of delaying startup.
    QTimer::singleShot(0, this, [this]() {
        loadLinuxApps();
        filterApps(appSearchInput->text());
        updateSelectedAppsList();
    });
}

void WorkflowSetupPage::setupAppSetupPage()
{
    QWidget *appPage = new QWidget();
    QVBoxLayout *pageLayout = new QVBoxLayout(appPage);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    // Search input.
    appSearchInput = new QLineEdit();
    appSearchInput->setPlaceholderText(tr("Search applications…"));
    appSearchInput->setClearButtonEnabled(true);
    appSearchInput->setFixedHeight(40);
    appSearchInput->addAction(IconProvider::tintedIcon("edit-find-symbolic",
                                                       Theme::textMuted(), 16),
                              QLineEdit::LeadingPosition);
    connect(appSearchInput, &QLineEdit::textChanged, this, &WorkflowSetupPage::filterApps);
    pageLayout->addWidget(appSearchInput);

    // Two columns: suggestions and allowed apps.
    QHBoxLayout *appsContentLayout = new QHBoxLayout();
    appsContentLayout->setSpacing(16);

    QVBoxLayout *suggestionsContainer = new QVBoxLayout();
    suggestionsContainer->setSpacing(8);
    QLabel *suggestionsLabel = new QLabel(tr("Suggestions"));
    suggestionsLabel->setProperty("role", "caption");
    suggestionsContainer->addWidget(suggestionsLabel);

    suggestionsListWidget = new QListWidget();
    suggestionsListWidget->setMinimumHeight(250);
    suggestionsListWidget->setSpacing(2);
    suggestionsListWidget->setCursor(Qt::PointingHandCursor);
    // A click anywhere on a row adds the app, not only on its Add button.
    connect(suggestionsListWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const QString appName = item->data(Qt::UserRole + 1).toString();
        if (!appName.isEmpty())
            onAppAddClicked(appName);
    });
    suggestionsContainer->addWidget(suggestionsListWidget, 1);

    QVBoxLayout *selectedContainer = new QVBoxLayout();
    selectedContainer->setSpacing(8);
    QLabel *selectedLabel = new QLabel(tr("Allowed apps"));
    selectedLabel->setProperty("role", "caption");
    selectedContainer->addWidget(selectedLabel);

    selectedAppsListWidget = new QListWidget();
    selectedAppsListWidget->setMinimumHeight(250);
    selectedAppsListWidget->setSpacing(2);
    selectedContainer->addWidget(selectedAppsListWidget, 1);

    appsContentLayout->addLayout(suggestionsContainer, 1);
    appsContentLayout->addLayout(selectedContainer, 1);
    pageLayout->addLayout(appsContentLayout, 1);

    // Info banner.
    QFrame *info = new QFrame();
    info->setProperty("banner", true);
    QHBoxLayout *infoLayout = new QHBoxLayout(info);
    infoLayout->setContentsMargins(12, 10, 12, 10);
    infoLayout->setSpacing(10);

    QLabel *infoIcon = new QLabel();
    infoIcon->setPixmap(IconProvider::tintedPixmap("dialog-information-symbolic",
                                                   Theme::accentText(), 16));

    QLabel *infoLabel = new QLabel(tr("FocusPath monitors your active window. Time spent "
                                      "outside the allowed apps is recorded as distraction time."));
    infoLabel->setWordWrap(true);
    infoLabel->setStyleSheet(QString("color:%1; background:transparent;")
                                 .arg(Theme::hex(Theme::textSecondary())));

    infoLayout->addWidget(infoIcon, 0, Qt::AlignTop);
    infoLayout->addWidget(infoLabel, 1);
    pageLayout->addWidget(info);

    stacked->addWidget(appPage);
}

void WorkflowSetupPage::setupDurationSetupPage()
{
    QWidget *durationPage = new QWidget();
    QVBoxLayout *pageLayout = new QVBoxLayout(durationPage);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    // ---- Duration card -------------------------------------------------
    QFrame *durationCard = new QFrame();
    durationCard->setProperty("card", true);
    QVBoxLayout *durationLayout = new QVBoxLayout(durationCard);
    durationLayout->setContentsMargins(20, 18, 20, 20);
    durationLayout->setSpacing(12);

    QHBoxLayout *durationHeader = new QHBoxLayout();
    QLabel *durationLabel = new QLabel(tr("Session duration"));
    durationLabel->setProperty("role", "section");
    timeLabel = new QLabel(QCoreApplication::translate("Duration", "%1m").arg(45));
    timeLabel->setStyleSheet(
        QString("font-size:22px; font-weight:600; color:%1;")
            .arg(Theme::hex(Theme::accentText())));
    durationHeader->addWidget(durationLabel);
    durationHeader->addStretch();
    durationHeader->addWidget(timeLabel);
    durationLayout->addLayout(durationHeader);

    durationSlider = new CustomSlider(Qt::Horizontal);
    durationSlider->setRange(5, 180);
    durationSlider->setValue(45);
    durationSlider->setFixedHeight(28);
    connect(durationSlider, &QSlider::valueChanged, this, &WorkflowSetupPage::updateDurationLabel);
    durationLayout->addWidget(durationSlider);

    QHBoxLayout *sliderRangeLayout = new QHBoxLayout();
    QLabel *minLabel = new QLabel(tr("5 minutes"));
    minLabel->setProperty("role", "dim");
    QLabel *maxLabel = new QLabel(tr("3 hours"));
    maxLabel->setProperty("role", "dim");
    sliderRangeLayout->addWidget(minLabel);
    sliderRangeLayout->addStretch();
    sliderRangeLayout->addWidget(maxLabel);
    durationLayout->addLayout(sliderRangeLayout);

    QHBoxLayout *presetsLayout = new QHBoxLayout();
    presetsLayout->setSpacing(8);
    auto makePreset = [this, presetsLayout](const QString &text, int minutes) {
        auto *button = new QPushButton(text);
        button->setProperty("variant", "pill");
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, minutes]() {
            durationSlider->setValue(minutes);
        });
        presetsLayout->addWidget(button);
    };
    makePreset(tr("Pomodoro · 25m"), 25);
    makePreset(tr("Deep Work · 45m"), 45);
    makePreset(tr("Long · 60m"), 60);
    presetsLayout->addStretch();
    durationLayout->addLayout(presetsLayout);

    // Pomodoro cycles: work -> break -> work until the user stops.
    pomodoroCheckbox = new QCheckBox(tr("Pomodoro cycles"));
    pomodoroCheckbox->setStyleSheet(
        QString("color:%1;").arg(Theme::hex(Theme::textSecondary())));
    durationLayout->addWidget(pomodoroCheckbox);

    breakRow = new QWidget();
    QVBoxLayout *breakLayout = new QVBoxLayout(breakRow);
    breakLayout->setContentsMargins(0, 0, 0, 0);
    breakLayout->setSpacing(6);
    QHBoxLayout *breakHeader = new QHBoxLayout();
    QLabel *breakTitle = new QLabel(tr("Break duration"));
    breakTitle->setProperty("role", "section");
    breakLabel = new QLabel(QCoreApplication::translate("Duration", "%1m").arg(5));
    breakLabel->setStyleSheet(QString("font-size:22px; font-weight:600; color:%1;")
                                  .arg(Theme::hex(Theme::accentText())));
    breakHeader->addWidget(breakTitle);
    breakHeader->addStretch();
    breakHeader->addWidget(breakLabel);
    breakLayout->addLayout(breakHeader);
    breakSlider = new CustomSlider(Qt::Horizontal);
    breakSlider->setRange(1, 60);
    breakSlider->setValue(5);
    breakSlider->setFixedHeight(28);
    connect(breakSlider, &QSlider::valueChanged, this, [this](int minutes) {
        breakLabel->setText(QCoreApplication::translate("Duration", "%1m").arg(minutes));
    });
    breakLayout->addWidget(breakSlider);
    QLabel *breakHint = new QLabel(tr("Every 4th break is 3× longer."));
    breakHint->setProperty("role", "dim");
    breakLayout->addWidget(breakHint);
    breakRow->setVisible(false);
    durationLayout->addWidget(breakRow);
    connect(pomodoroCheckbox, &QCheckBox::toggled, breakRow, &QWidget::setVisible);

    pageLayout->addWidget(durationCard);

    // ---- Details card --------------------------------------------------
    QFrame *detailsCard = new QFrame();
    detailsCard->setProperty("card", true);
    QVBoxLayout *detailsLayout = new QVBoxLayout(detailsCard);
    detailsLayout->setContentsMargins(20, 18, 20, 20);
    detailsLayout->setSpacing(12);

    QLabel *nameLabel = new QLabel(templateEditor ? tr("Template name") : tr("Session name"));
    nameLabel->setProperty("role", "section");
    detailsLayout->addWidget(nameLabel);

    workflowNameInput = new QLineEdit();
    workflowNameInput->setPlaceholderText(tr("e.g. Morning coding session"));
    workflowNameInput->setFixedHeight(40);
    detailsLayout->addWidget(workflowNameInput);

    QLabel *emojiLabel = new QLabel(tr("Session icon"));
    emojiLabel->setProperty("role", "section");
    detailsLayout->addWidget(emojiLabel);

    QHBoxLayout *emojiLayout = new QHBoxLayout();
    emojiLayout->setSpacing(12);

    selectedEmojiLabel = new QLabel(selectedEmoji);
    selectedEmojiLabel->setFixedSize(44, 44);
    selectedEmojiLabel->setAlignment(Qt::AlignCenter);
    selectedEmojiLabel->setStyleSheet(
        QString("background:%1; border:1px solid %2; border-radius:10px; font-family:%3; font-size:22px;")
            .arg(Theme::hex(Theme::accentSoft()), Theme::hex(Theme::border()), Theme::emojiFamilies()));

    QFont emojiFont;
    emojiFont.setFamilies({"Noto Color Emoji", "Apple Color Emoji",
                           "Segoe UI Emoji", "Sans Serif"});
    emojiFont.setPointSize(22);
    selectedEmojiLabel->setFont(emojiFont);
    emojiLayout->addWidget(selectedEmojiLabel);

    QPushButton *emojiButton = new QPushButton(tr("Choose icon"));
    emojiButton->setCursor(Qt::PointingHandCursor);
    emojiButton->setMinimumHeight(36);
    connect(emojiButton, &QPushButton::clicked, this, &WorkflowSetupPage::onEmojiButtonClicked);
    emojiLayout->addWidget(emojiButton);
    emojiLayout->addStretch();
    detailsLayout->addLayout(emojiLayout);

    templateCheckbox = new QCheckBox(tr("Save as a template"));
    templateCheckbox->setStyleSheet(
        QString("color:%1;").arg(Theme::hex(Theme::textSecondary())));
    templateCheckbox->setVisible(!templateEditor);
    detailsLayout->addWidget(templateCheckbox);

    pageLayout->addWidget(detailsCard);
    pageLayout->addStretch();

    stacked->addWidget(durationPage);
}

void WorkflowSetupPage::loadLinuxApps()
{
    appIconMap.clear();
    addButtons.clear();
    suggestionsListWidget->clear();

    // AppCatalog already drops NoDisplay/Hidden entries and apps meant for
    // other desktops, and uses the localized name.
    for (const AppEntry &app : AppCatalog::instance().apps()) {
        if (appIconMap.contains(app.name))
            continue;
        const QString icon = IconProvider::resolveAppIconPath(app.icon, app.dir);
        appIconMap.insert(app.name, icon);

        // Built once; filtering only hides rows (rebuilding 200 rows with
        // icons on every keystroke took ~360 ms).
        auto *itemWidget = new QWidget();
        auto *itemLayout = new QHBoxLayout(itemWidget);
        itemLayout->setContentsMargins(8, 4, 8, 4);
        itemLayout->setSpacing(12);

        QIcon appIcon = IconProvider::entryIcon(app);
        if (appIcon.isNull())
            appIcon = QIcon::fromTheme("application-x-executable");
        appIcons.insert(app.name, appIcon); // reused by the allowed-apps list
        auto *iconLabel = new QLabel();
        iconLabel->setPixmap(appIcon.pixmap(QSize(24, 24), devicePixelRatioF()));
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setFixedSize(24, 24);
        itemLayout->addWidget(iconLabel);

        auto *nameLabel = new QLabel(app.name);
        nameLabel->setStyleSheet(QString("font-size:13px; font-weight:500; color:%1;")
                                     .arg(Theme::hex(Theme::textPrimary())));
        itemLayout->addWidget(nameLabel, 1);

        auto *addButton = new QPushButton(tr("Add"));
        addButton->setProperty("variant", "flat");
        addButton->setCursor(Qt::PointingHandCursor);
        addButton->setIcon(IconProvider::tintedIcon("list-add-symbolic", Theme::accentText(), 14));
        addButton->setIconSize(QSize(14, 14));
        const QString appName = app.name;
        connect(addButton, &QPushButton::clicked, this, [this, appName]() { onAppAddClicked(appName); });
        itemLayout->addWidget(addButton);
        addButtons.insert(app.name, addButton);

        auto *item = new QListWidgetItem();
        item->setSizeHint(QSize(0, 56));
        // Search the localized and English names and the desktop id.
        item->setData(Qt::UserRole, (QStringList(app.names) << app.name << app.id).join(' ').toLower());
        item->setData(Qt::UserRole + 1, app.name);
        suggestionsListWidget->addItem(item);
        suggestionsListWidget->setItemWidget(item, itemWidget);
    }
}

void WorkflowSetupPage::filterApps(const QString &searchText)
{
    const QString needle = searchText.trimmed().toLower();
    for (int i = 0; i < suggestionsListWidget->count(); ++i) {
        QListWidgetItem *item = suggestionsListWidget->item(i);
        item->setHidden(!needle.isEmpty() && !item->data(Qt::UserRole).toString().contains(needle));
    }
}

void WorkflowSetupPage::onAppAddClicked(const QString &appName)
{
    if (!selectedApps.contains(appName)) {
        selectedApps.append(appName);
        qDebug() << "Added app:" << appName;
        updateSelectedAppsList();
    }
}

void WorkflowSetupPage::onAppRemoveClicked(const QString &appName)
{
    qDebug() << "[WorkflowSetupPage] Removing app" << appName;
    selectedApps.removeAll(appName);
    updateSelectedAppsList();
}

void WorkflowSetupPage::updateAddButtons()
{
    const QIcon addIcon = IconProvider::tintedIcon("list-add-symbolic", Theme::accentText(), 14);
    const QIcon addedIcon = IconProvider::tintedIcon("object-select-symbolic", Theme::textMuted(), 14);
    for (auto it = addButtons.constBegin(); it != addButtons.constEnd(); ++it) {
        QPushButton *button = it.value();
        const bool added = selectedApps.contains(it.key());
        button->setEnabled(!added);
        button->setText(added ? tr("Added") : tr("Add"));
        button->setIcon(added ? addedIcon : addIcon);
    }
}

void WorkflowSetupPage::updateSelectedAppsList()
{
    updateAddButtons();
    selectedAppsListWidget->clear();

    if (selectedApps.isEmpty()) {
        QLabel *emptyLabel = new QLabel(tr("No apps selected yet"));
        emptyLabel->setProperty("role", "dim");
        emptyLabel->setAlignment(Qt::AlignCenter);

        QListWidgetItem *item = new QListWidgetItem();
        item->setSizeHint(QSize(0, 80));
        selectedAppsListWidget->addItem(item);
        selectedAppsListWidget->setItemWidget(item, emptyLabel);
        return;
    }

    for (const QString &appName : selectedApps) {
        const QString &iconName = appIconMap.value(appName);

        // Create item widget
        QWidget *itemWidget = new QWidget();
        QHBoxLayout *itemLayout = new QHBoxLayout(itemWidget);
        itemLayout->setContentsMargins(8, 4, 8, 4);
        itemLayout->setSpacing(12);

        // Same icon object as the suggestions list, so both always match.
        QIcon appIcon = appIcons.value(appName);
        if (appIcon.isNull())
            appIcon = QFile::exists(iconName) ? QIcon(iconName) : QIcon::fromTheme(iconName);
        if (appIcon.isNull())
            appIcon = QIcon::fromTheme("application-x-executable");
        QLabel *iconLabel = new QLabel();
        iconLabel->setPixmap(appIcon.pixmap(QSize(24, 24), devicePixelRatioF()));
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setFixedSize(24, 24);
        itemLayout->addWidget(iconLabel);

        // App name
        QLabel *nameLabel = new QLabel(appName);
        nameLabel->setStyleSheet(
            QString("font-size:13px; font-weight:500; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        itemLayout->addWidget(nameLabel, 1);

        // Remove button
        QPushButton *removeButton = new QPushButton(tr("Remove"));
        removeButton->setProperty("variant", "flat");
        removeButton->setCursor(Qt::PointingHandCursor);
        removeButton->setIcon(IconProvider::tintedIcon("window-close-symbolic",
                                                       Theme::destructiveText(), 14));
        removeButton->setIconSize(QSize(14, 14));
        connect(removeButton, &QPushButton::clicked, this, [this, appName]() {
            onAppRemoveClicked(appName);
        });
        itemLayout->addWidget(removeButton);

        QListWidgetItem *item = new QListWidgetItem();
        item->setSizeHint(QSize(0, 56));
        selectedAppsListWidget->addItem(item);
        selectedAppsListWidget->setItemWidget(item, itemWidget);
    }
}

void WorkflowSetupPage::updateDurationLabel(int totalMinutes)
{
    int hours = totalMinutes / 60;
    int minutes = totalMinutes % 60;

    QString timeText;
    if (hours > 0 && minutes > 0) {
        timeText = QCoreApplication::translate("Duration", "%1h %2m").arg(hours).arg(minutes);
    } else if (hours > 0) {
        timeText = QCoreApplication::translate("Duration", "%1h").arg(hours);
    } else {
        timeText = QCoreApplication::translate("Duration", "%1m").arg(minutes);
    }

    timeLabel->setText(timeText);
    qDebug() << "[WorkflowSetupPage] Duration updated to" << timeText;
}

void WorkflowSetupPage::onEmojiButtonClicked()
{
    EmojiSelector selector(selectedEmoji, this);
    if (selector.exec() == QDialog::Accepted) {
        selectedEmoji = selector.getSelectedEmoji();
        updateEmojiDisplay();
        qDebug() << "[WorkflowSetupPage] Emoji selected" << selectedEmoji;
    }
}

void WorkflowSetupPage::updateEmojiDisplay()
{
    if (selectedEmojiLabel) {
        selectedEmojiLabel->setText(selectedEmoji);

        // Apply proper emoji font (same as EmojiSelector)
        QFont emojiFont;
        emojiFont.setFamilies({"Noto Color Emoji", "Apple Color Emoji", "Segoe UI Emoji", "Sans Serif"});
        emojiFont.setPointSize(22);
        selectedEmojiLabel->setFont(emojiFont);
        qDebug() << "[WorkflowSetupPage] Emoji display updated" << selectedEmoji;
    }
}

void WorkflowSetupPage::createWorkflow(int totalMinutes, bool isFavorite)
{
    qDebug() << "[WorkflowSetupPage] Creating workflow" << totalMinutes << "minutes" << "favorite" << isFavorite;
    if (selectedApps.isEmpty()) {
        QMessageBox::warning(
            this,
            tr("Workflow Creation Failed"),
            tr("You must add at least one application to your workflow.")
        );
        return;
    }

    QString workflowName = workflowNameInput->text().trimmed();
    
    Workflow w = workflowName.isEmpty()
                     ? Workflow(totalMinutes, isFavorite)
                     : Workflow(workflowName.toStdString(), totalMinutes, isFavorite);

    for (const QString &appName : selectedApps) {
        w.addApp(appName.toStdString());
    }

    qDebug() << "[WorkflowSetupPage] Selected apps" << selectedApps;

    w.setIcon(selectedEmoji.toStdString());
    if (pomodoroCheckbox && pomodoroCheckbox->isChecked()) {
        w.setPomodoro(true);
        w.setBreakMinutes(breakSlider->value());
    }

    // The session record itself is written by MainWindow when tracking
    // starts. Here we only keep a reusable template when asked to.
    if (isFavorite) {
        QString filePath = editedPath;
        if (filePath.isEmpty())
            filePath = QString("%1/template_%2.json")
                           .arg(AppPaths::workflowsDir(), QString::fromStdString(w.fileStamp()));
        else
            w.setDate(editedDate);
        if (!Workflow::saveWorkflowToFile(w, filePath)) {
            QMessageBox::warning(this, tr("Could not save the template"),
                                 tr("Could not write %1").arg(filePath));
            return;
        }
        templateCheckbox->setChecked(false);
    }
    if (templateEditor) {
        emit templateSaved();
        return;
    }

    emit startWorkflow(w);
    w.print();
}

void WorkflowSetupPage::onBackClicked()
{
    qDebug() << "[WorkflowSetupPage] Back requested";
    emit backToDashboard();
}

void WorkflowSetupPage::onStartWorkflowClicked()
{
    qDebug() << "[WorkflowSetupPage] Start workflow clicked";
    createWorkflow(durationSlider->value(), templateEditor || templateCheckbox->isChecked());
}

void WorkflowSetupPage::loadTemplateWorkflow(const Workflow &workflow)
{
    qDebug() << "[WorkflowSetupPage] Loading template" << QString::fromStdString(workflow.getName());
    editedPath = workflow.getFilePath();
    editedDate = workflow.getDate();
    headingLabel->setText(tr("Edit template"));
    workflowNameInput->setText(QString::fromStdString(workflow.getName()));
    durationSlider->setValue(static_cast<int>(workflow.getDuration()));
    updateDurationLabel(durationSlider->value());
    if (pomodoroCheckbox)
        pomodoroCheckbox->setChecked(workflow.getPomodoro());
    if (breakSlider)
        breakSlider->setValue(workflow.getBreakMinutes());

    selectedApps.clear();
    for (const auto &app : workflow.getApps()) {
        selectedApps.append(QString::fromStdString(app));
    }

    if (!workflow.getIcon().empty())
        selectedEmoji = QString::fromStdString(workflow.getIcon());
    updateEmojiDisplay();
}
