#include "WorkflowSetupPage.h"
#include "AppPaths.h"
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
static QString resolveIconPath(const QString &rawIcon, const QString &desktopDir)
{
    if (rawIcon.isEmpty()) return QString();

    QString icon = rawIcon;

    const QString snap = qEnvironmentVariable("SNAP");
    if (!snap.isEmpty()) {
        icon.replace("${SNAP}", snap);
        icon.replace("$SNAP", snap);
    }
    const QString home = QDir::homePath();
    icon.replace("${HOME}", home);
    icon.replace("$HOME", home);

    auto exists = [](const QString &path) { return !path.isEmpty() && QFile::exists(path); };

    if (QDir::isAbsolutePath(icon) && exists(icon)) return icon;

    if (!QDir::isAbsolutePath(icon) && icon.contains('/')) {
        const QString candidate = QDir(desktopDir).filePath(icon);
        if (exists(candidate)) return candidate;
    }

    QStringList searchRoots = {
        desktopDir,
        "/usr/share/pixmaps",
        "/usr/share/icons/hicolor/64x64/apps",
        "/usr/share/icons/hicolor/48x48/apps",
        "/var/lib/snapd/desktop/icons"
    };
    QStringList extensions = {"", ".png", ".svg", ".xpm"};

    for (const QString &root : searchRoots) {
        for (const QString &ext : extensions) {
            const QString candidate = QDir(root).filePath(icon + ext);
            if (exists(candidate)) return candidate;
        }
    }

    return rawIcon;  // Fallback to theme name; handled by QIcon::fromTheme
}

WorkflowSetupPage::WorkflowSetupPage(QWidget *parent)
    : QWidget(parent), selectedEmoji("🚀")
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
    QLabel *headingLabel = new QLabel("New session");
    headingLabel->setProperty("role", "heading");
    QLabel *headingSub = new QLabel("Choose the apps to allow, then set how long you want to focus.");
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

    QPushButton *appSetupTab = new QPushButton("App Setup");
    appSetupTab->setProperty("segment", true);
    appSetupTab->setCheckable(true);
    appSetupTab->setChecked(true);
    appSetupTab->setCursor(Qt::PointingHandCursor);

    QPushButton *durationSetupTab = new QPushButton("Duration Setup");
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

    QPushButton *backButton = new QPushButton("Back");
    backButton->setMinimumSize(100, 38);
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QPushButton::clicked, this, &WorkflowSetupPage::onBackClicked);

    QPushButton *actionButton = new QPushButton("Next");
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
    auto setMode = [this, actionButton, appSetupTab](int mode) {
        stacked->setCurrentIndex(mode);
        appSetupTab->setChecked(mode == 0);
        if (mode == 0) {
            actionButton->setText("Next");
            actionButton->setIcon(IconProvider::tintedIcon("go-next-symbolic",
                                                           QColor("#ffffff"), 16));
        } else {
            actionButton->setText("Start Tracking");
            actionButton->setIcon(IconProvider::tintedIcon("media-playback-start-symbolic",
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

    // Load Linux apps.
    loadLinuxApps();
}

void WorkflowSetupPage::setupAppSetupPage()
{
    QWidget *appPage = new QWidget();
    QVBoxLayout *pageLayout = new QVBoxLayout(appPage);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    // Search input.
    appSearchInput = new QLineEdit();
    appSearchInput->setPlaceholderText("Search applications…");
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
    QLabel *suggestionsLabel = new QLabel("SUGGESTIONS");
    suggestionsLabel->setProperty("role", "caption");
    suggestionsContainer->addWidget(suggestionsLabel);

    suggestionsListWidget = new QListWidget();
    suggestionsListWidget->setMinimumHeight(250);
    suggestionsListWidget->setSpacing(2);
    suggestionsContainer->addWidget(suggestionsListWidget, 1);

    QVBoxLayout *selectedContainer = new QVBoxLayout();
    selectedContainer->setSpacing(8);
    QLabel *selectedLabel = new QLabel("ALLOWED APPS");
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
                                                   Theme::accent(), 16));

    QLabel *infoLabel = new QLabel("FocusPath monitors your active window. Time spent "
                                   "outside the allowed apps is recorded as distraction time.");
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
    QLabel *durationLabel = new QLabel("Session duration");
    durationLabel->setProperty("role", "section");
    timeLabel = new QLabel("45m");
    timeLabel->setStyleSheet(
        QString("font-size:22px; font-weight:800; color:%1;")
            .arg(Theme::hex(Theme::accent())));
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
    QLabel *minLabel = new QLabel("5 minutes");
    minLabel->setProperty("role", "dim");
    QLabel *maxLabel = new QLabel("3 hours");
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
    makePreset("Pomodoro · 25m", 25);
    makePreset("Deep Work · 45m", 45);
    makePreset("Long · 60m", 60);
    presetsLayout->addStretch();
    durationLayout->addLayout(presetsLayout);

    pageLayout->addWidget(durationCard);

    // ---- Details card --------------------------------------------------
    QFrame *detailsCard = new QFrame();
    detailsCard->setProperty("card", true);
    QVBoxLayout *detailsLayout = new QVBoxLayout(detailsCard);
    detailsLayout->setContentsMargins(20, 18, 20, 20);
    detailsLayout->setSpacing(12);

    QLabel *nameLabel = new QLabel("Session name");
    nameLabel->setProperty("role", "section");
    detailsLayout->addWidget(nameLabel);

    workflowNameInput = new QLineEdit();
    workflowNameInput->setPlaceholderText("e.g. Morning coding session");
    workflowNameInput->setFixedHeight(40);
    detailsLayout->addWidget(workflowNameInput);

    QLabel *emojiLabel = new QLabel("Session icon");
    emojiLabel->setProperty("role", "section");
    detailsLayout->addWidget(emojiLabel);

    QHBoxLayout *emojiLayout = new QHBoxLayout();
    emojiLayout->setSpacing(12);

    selectedEmojiLabel = new QLabel(selectedEmoji);
    selectedEmojiLabel->setFixedSize(44, 44);
    selectedEmojiLabel->setAlignment(Qt::AlignCenter);
    selectedEmojiLabel->setStyleSheet(
        QString("background:%1; border:1px solid %2; border-radius:10px;")
            .arg(Theme::hex(Theme::accentSoft()), Theme::hex(Theme::border())));

    QFont emojiFont;
    emojiFont.setFamilies({"Noto Color Emoji", "Apple Color Emoji",
                           "Segoe UI Emoji", "Sans Serif"});
    emojiFont.setPointSize(22);
    selectedEmojiLabel->setFont(emojiFont);
    emojiLayout->addWidget(selectedEmojiLabel);

    QPushButton *emojiButton = new QPushButton("Choose icon");
    emojiButton->setCursor(Qt::PointingHandCursor);
    emojiButton->setMinimumHeight(36);
    connect(emojiButton, &QPushButton::clicked, this, &WorkflowSetupPage::onEmojiButtonClicked);
    emojiLayout->addWidget(emojiButton);
    emojiLayout->addStretch();
    detailsLayout->addLayout(emojiLayout);

    templateCheckbox = new QCheckBox("Save as a template");
    templateCheckbox->setStyleSheet(
        QString("color:%1;").arg(Theme::hex(Theme::textSecondary())));
    detailsLayout->addWidget(templateCheckbox);

    pageLayout->addWidget(detailsCard);
    pageLayout->addStretch();

    stacked->addWidget(durationPage);
}

void WorkflowSetupPage::loadLinuxApps()
{
    qDebug() << "[WorkflowSetupPage] Loading Linux apps";
    appIconMap.clear();

    // Tüm olası uygulama dizinleri (standart + Snap + AppImage)
    QStringList dirs = {
        // Standart Linux dizinleri
        "/usr/share/applications",
        "/usr/local/share/applications",
        QDir::homePath() + "/.local/share/applications",
        
        // Snap uygulamaları için dizinler
        "/var/lib/snapd/desktop/applications",      // En önemli - Snap uygulamaları buraya kaydedilir
        "/usr/share/snap/applications",
        
        // Flatpak uygulamaları için dizin (eğer varsa)
        QDir::homePath() + "/.local/share/flatpak/export/share/applications",
        "/var/lib/flatpak/exports/share/applications"
    };

    QSet<QString> seenApps;  // Duplikat uygulamaları önlemek için

    for (const QString &dirPath : dirs) {
        QDir dir(dirPath);
        if (!dir.exists()) continue;

        qDebug() << "[WorkflowSetupPage] Scanning" << dirPath;

        for (const QString &file : dir.entryList(QStringList() << "*.desktop", QDir::Files)) {
            const QString desktopPath = dir.absoluteFilePath(file);
            QSettings settings(desktopPath, QSettings::IniFormat);
            settings.beginGroup("Desktop Entry");

            if (settings.value("Type") != "Application")
                continue;

            QString name = settings.value("Name").toString();
            const QString iconName = settings.value("Icon").toString();
            if (name.isEmpty())
                continue;

            // Aynı uygulamayı iki kez eklememeyi kontrol et
            if (seenApps.contains(name))
                continue;

            seenApps.insert(name);
            const QString resolvedIcon = resolveIconPath(iconName, dir.absolutePath());
            appIconMap[name] = resolvedIcon;
        }
    }

    // Uygulamaları alfabetik sıraya göre sırala
    QMap<QString, QString> sortedMap;
    for (auto it = appIconMap.begin(); it != appIconMap.end(); ++it) {
        sortedMap.insert(it.key(), it.value());
    }
    appIconMap = sortedMap;

    qDebug() << "[WorkflowSetupPage] Loaded" << appIconMap.size() << "apps";

    // Populate suggestions widget with all apps
    filterApps("");
}

void WorkflowSetupPage::filterApps(const QString &searchText)
{
    qDebug() << "[WorkflowSetupPage] Filtering apps for" << searchText;
    suggestionsListWidget->clear();

    int matchCount = 0;

    for (auto it = appIconMap.begin(); it != appIconMap.end(); ++it) {
        const QString &appName = it.key();
        const QString &iconName = it.value();

        if (!searchText.isEmpty() && !appName.toLower().contains(searchText.toLower())) {
            continue;
        }

        // Create item widget
        QWidget *itemWidget = new QWidget();
        QHBoxLayout *itemLayout = new QHBoxLayout(itemWidget);
        itemLayout->setContentsMargins(8, 4, 8, 4);
        itemLayout->setSpacing(12);

        // App icon
        QIcon appIcon = QFile::exists(iconName)
                            ? QIcon(iconName)
                            : QIcon::fromTheme(iconName);
        if (appIcon.isNull()) {
            appIcon = QIcon(":/pictures/icons8-play-48.png");
        }
        QLabel *iconLabel = new QLabel();
        QPixmap pix = appIcon.pixmap(64, 64).scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        iconLabel->setPixmap(pix);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setFixedSize(24, 24);
        itemLayout->addWidget(iconLabel);

        // App name
        QLabel *nameLabel = new QLabel(appName);
        nameLabel->setStyleSheet(
            QString("font-size:13px; font-weight:500; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        itemLayout->addWidget(nameLabel, 1);

        // Add button
        QPushButton *addButton = new QPushButton("Add");
        addButton->setProperty("variant", "flat");
        addButton->setCursor(Qt::PointingHandCursor);
        addButton->setIcon(IconProvider::tintedIcon("list-add-symbolic", Theme::accent(), 14));
        addButton->setIconSize(QSize(14, 14));
        connect(addButton, &QPushButton::clicked, this, [this, appName]() {
            onAppAddClicked(appName);
        });
        itemLayout->addWidget(addButton);

        QListWidgetItem *item = new QListWidgetItem();
        item->setSizeHint(QSize(0, 56));
        suggestionsListWidget->addItem(item);
        suggestionsListWidget->setItemWidget(item, itemWidget);

        ++matchCount;
    }

    qDebug() << "[WorkflowSetupPage] Filter matched" << matchCount << "apps";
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

void WorkflowSetupPage::updateSelectedAppsList()
{
    selectedAppsListWidget->clear();

    if (selectedApps.isEmpty()) {
        QLabel *emptyLabel = new QLabel("No apps selected yet");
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

        // App icon
        QIcon appIcon = QFile::exists(iconName)
                            ? QIcon(iconName)
                            : QIcon::fromTheme(iconName);
        if (appIcon.isNull()) {
            appIcon = QIcon(":/pictures/icons8-play-48.png");
        }
        QLabel *iconLabel = new QLabel();
        QPixmap pix = appIcon.pixmap(64, 64).scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        iconLabel->setPixmap(pix);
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
        QPushButton *removeButton = new QPushButton("Remove");
        removeButton->setProperty("variant", "flat");
        removeButton->setCursor(Qt::PointingHandCursor);
        removeButton->setIcon(IconProvider::tintedIcon("window-close-symbolic",
                                                       Theme::destructive(), 14));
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
        timeText = QString("%1h %2m").arg(hours).arg(minutes);
    } else if (hours > 0) {
        timeText = QString("%1h").arg(hours);
    } else {
        timeText = QString("%1m").arg(minutes);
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
            "Workflow Creation Failed",
            "You must add at least one application to your workflow."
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

    // The session record itself is written by MainWindow when tracking
    // starts. Here we only keep a reusable template when asked to.
    if (isFavorite) {
        const QString filePath = QString("%1/template_%2.json")
                                     .arg(AppPaths::workflowsDir(),
                                          QString::fromStdString(w.fileStamp()));
        Workflow::saveWorkflowToFile(w, filePath);
        templateCheckbox->setChecked(false);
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
    createWorkflow(durationSlider->value(), templateCheckbox->isChecked());
}

void WorkflowSetupPage::loadTemplateWorkflow(const Workflow &workflow)
{
    qDebug() << "[WorkflowSetupPage] Loading template" << QString::fromStdString(workflow.getName());
    workflowNameInput->setText(QString::fromStdString(workflow.getName()));
    durationSlider->setValue(static_cast<int>(workflow.getDuration()));
    updateDurationLabel(durationSlider->value());

    selectedApps.clear();
    for (const auto &app : workflow.getApps()) {
        selectedApps.append(QString::fromStdString(app));
    }

    selectedEmoji = QString::fromStdString(workflow.getIcon());
    updateEmojiDisplay();
}
