#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileInfo>
#include <QDir>
#include <QMenuBar>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent),
    currentMovie(nullptr),
    isDraggingSlider(false),
    isFullscreen(false),
    lastPosition(-1)
{
    setAcceptDrops(true);
    setupMedia();
    setupUI();

    setWindowTitle("BomberPlayer — Медиаплеер");
    resize(1000, 620);
    setMinimumSize(720, 420);
    setStyleSheet("background: #0f111a; font-family: 'Segoe UI', system-ui, sans-serif;");
}

MainWindow::~MainWindow()
{
    delete currentMovie;
}

void MainWindow::setupMedia()
{
    player = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    player->setAudioOutput(audioOutput);
    audioOutput->setVolume(0.8f);

    connect(player, &QMediaPlayer::positionChanged, this, &MainWindow::updatePosition);
    connect(player, &QMediaPlayer::durationChanged, this, &MainWindow::updateDuration);
    connect(player, &QMediaPlayer::playbackStateChanged, this, &MainWindow::onPlaybackStateChanged);
    connect(player, &QMediaPlayer::errorOccurred, this, &MainWindow::onErrorOccurred);
    connect(player, &QMediaPlayer::mediaStatusChanged, this, &MainWindow::onMediaLoaded);

    // Таймер авто-скрытия UI в иммерсивном полноэкранном режиме
    hideUiTimer = new QTimer(this);
    hideUiTimer->setSingleShot(true);
    hideUiTimer->setInterval(2500);
    connect(hideUiTimer, &QTimer::timeout, this, &MainWindow::onHideUiTimeout);
}

QWidget* MainWindow::createDropArea()
{
    dropAreaWidget = new QWidget(this);
    dropAreaWidget->setStyleSheet(
        "QWidget { "
        "  background: qradialgradient(cx:0.5, cy:0.5, radius: 0.8, fx:0.5, fy:0.5, "
        "    stop:0 #1a1d2e, stop:1 #0d0e17); "
        "  border: 2px dashed rgba(99, 102, 241, 0.3); "
        "  border-radius: 16px; "
        "  margin: 30px; "
        "}"
    );

    auto *layout = new QVBoxLayout(dropAreaWidget);
    layout->setContentsMargins(40, 40, 40, 40);
    layout->setSpacing(16);
    layout->setAlignment(Qt::AlignCenter);

    auto *iconLabel = new QLabel("⚡", dropAreaWidget);
    iconLabel->setStyleSheet("font-size: 56px; color: #818cf8; background: transparent; border: none;");
    iconLabel->setAlignment(Qt::AlignCenter);

    auto *mainText = new QLabel("Перетащите видео сюда", dropAreaWidget);
    mainText->setStyleSheet("color: #f1f5f9; font-size: 18px; font-weight: 600; background: transparent; border: none;");
    mainText->setAlignment(Qt::AlignCenter);

    auto *subText = new QLabel("Или нажмите кнопку выбора файла ниже", dropAreaWidget);
    subText->setStyleSheet("color: #94a3b8; font-size: 13px; background: transparent; border: none;");
    subText->setAlignment(Qt::AlignCenter);

    layout->addWidget(iconLabel);
    layout->addWidget(mainText);
    layout->addWidget(subText);

    return dropAreaWidget;
}

void MainWindow::setupUI()
{
    // 1. Header Bar
    headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(54);
    headerWidget->setStyleSheet(
        "QWidget { "
        "  background: #131520; "
        "  border-bottom: 1px solid rgba(255, 255, 255, 0.08); "
        "}"
    );

    auto *brandLabel = new QLabel("⚡ BomberPlayer", headerWidget);
    brandLabel->setStyleSheet("color: #818cf8; font-size: 16px; font-weight: 800; padding-left: 8px;");

    titleLabel = new QLabel("Файл не выбран", headerWidget);
    titleLabel->setStyleSheet("color: #e2e8f0; font-size: 14px; font-weight: 600;");

    auto *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(16, 0, 16, 0);
    headerLayout->setSpacing(12);
    headerLayout->addWidget(brandLabel);
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    // 2. Central Display Stack
    videoWidget = new QVideoWidget(this);
    player->setVideoOutput(videoWidget);
    videoWidget->setStyleSheet("background: #000;");
    videoWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Клик по проекции → плей/пауза
    videoWidget->installEventFilter(this);
    videoWidget->setCursor(Qt::PointingHandCursor);

    imageLabel = new QLabel(this);
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setStyleSheet("QLabel { background: #080910; }");

    displayStack = new QStackedWidget(this);
    displayStack->addWidget(createDropArea());  // Index 0: Welcome Drop Area
    displayStack->addWidget(videoWidget);      // Index 1: Video Widget
    displayStack->addWidget(imageLabel);       // Index 2: Image / GIF
    displayStack->setCurrentIndex(0);

    // 3. Progress Slider Bar
    progressSlider = new QSlider(Qt::Horizontal, this);
    progressSlider->setRange(0, 0);
    progressSlider->setFocusPolicy(Qt::NoFocus);
    progressSlider->setCursor(Qt::PointingHandCursor);
    progressSlider->setStyleSheet(
        "QSlider::groove:horizontal { "
        "  border: none; "
        "  height: 6px; "
        "  background: rgba(255, 255, 255, 0.12); "
        "  border-radius: 3px; "
        "} "
        "QSlider::sub-page:horizontal { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6366f1, stop:1 #a855f7); "
        "  border-radius: 3px; "
        "} "
        "QSlider::handle:horizontal { "
        "  background: #ffffff; "
        "  border: 2px solid #6366f1; "
        "  width: 14px; "
        "  height: 14px; "
        "  margin: -4px 0; "
        "  border-radius: 8px; "
        "} "
        "QSlider::handle:horizontal:hover { "
        "  background: #a855f7; "
        "}"
    );

    timeLabel = new QLabel("00:00 / 00:00", this);
    timeLabel->setFixedWidth(130);
    timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    timeLabel->setStyleSheet("color: #94a3b8; font-size: 13px; font-weight: 600;");

    auto *progressLayout = new QHBoxLayout();
    progressLayout->setContentsMargins(20, 8, 20, 4);
    progressLayout->setSpacing(16);
    progressLayout->addWidget(progressSlider, 1);
    progressLayout->addWidget(timeLabel);

    progressWidget = new QWidget(this);
    progressWidget->setLayout(progressLayout);

    // 4. Controls Panel
    controlsWidget = new QWidget(this);
    controlsWidget->setFixedHeight(68);
    controlsWidget->setStyleSheet(
        "QWidget { "
        "  background: #131520; "
        "  border-top: 1px solid rgba(255, 255, 255, 0.08); "
        "}"
    );

    playPauseBtn = new QPushButton("▶", controlsWidget);
    playPauseBtn->setFixedSize(48, 48);
    playPauseBtn->setCursor(Qt::PointingHandCursor);
    playPauseBtn->setFocusPolicy(Qt::NoFocus);
    playPauseBtn->setToolTip("Воспроизведение / Пауза (Пробел)");
    playPauseBtn->setStyleSheet(
        "QPushButton { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #6366f1, stop:1 #4f46e5); "
        "  border: none; "
        "  border-radius: 24px; "
        "  color: #ffffff; "
        "  font-size: 20px; "
        "  font-weight: bold; "
        "} "
        "QPushButton:hover { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #818cf8, stop:1 #6366f1); "
        "}"
    );

    skipBackBtn = new QPushButton("⏪", controlsWidget);
    skipBackBtn->setFixedSize(38, 38);
    skipBackBtn->setCursor(Qt::PointingHandCursor);
    skipBackBtn->setFocusPolicy(Qt::NoFocus);
    skipBackBtn->setToolTip("Назад на 5 сек (Стрелка влево)");

    skipForwardBtn = new QPushButton("⏩", controlsWidget);
    skipForwardBtn->setFixedSize(38, 38);
    skipForwardBtn->setCursor(Qt::PointingHandCursor);
    skipForwardBtn->setFocusPolicy(Qt::NoFocus);
    skipForwardBtn->setToolTip("Вперед на 5 сек (Стрелка вправо)");

    openFileBtn = new QPushButton("📁", controlsWidget);
    openFileBtn->setFixedSize(38, 38);
    openFileBtn->setCursor(Qt::PointingHandCursor);
    openFileBtn->setFocusPolicy(Qt::NoFocus);
    openFileBtn->setToolTip("Открыть файл (O)");

    fullscreenBtn = new QPushButton("⛶", controlsWidget);
    fullscreenBtn->setFixedSize(38, 38);
    fullscreenBtn->setCursor(Qt::PointingHandCursor);
    fullscreenBtn->setFocusPolicy(Qt::NoFocus);
    fullscreenBtn->setToolTip("Иммерсивный полный экран (F) — UI скрывается и появляется по движению мыши");

    auto secondaryBtnStyle =
        "QPushButton { "
        "  background: rgba(255, 255, 255, 0.06); "
        "  border: 1px solid rgba(255, 255, 255, 0.12); "
        "  border-radius: 19px; "
        "  color: #f1f5f9; "
        "  font-size: 15px; "
        "} "
        "QPushButton:hover { "
        "  background: rgba(99, 102, 241, 0.25); "
        "  border-color: #6366f1; "
        "  color: #ffffff; "
        "}";

    for (auto *btn : {skipBackBtn, skipForwardBtn, openFileBtn, fullscreenBtn}) {
        btn->setStyleSheet(secondaryBtnStyle);
    }

    auto *controlsLayout = new QHBoxLayout(controlsWidget);
    controlsLayout->setContentsMargins(20, 0, 20, 0);
    controlsLayout->setSpacing(12);

    controlsLayout->addStretch();
    controlsLayout->addWidget(skipBackBtn);
    controlsLayout->addWidget(playPauseBtn);
    controlsLayout->addWidget(skipForwardBtn);
    controlsLayout->addStretch();
    controlsLayout->addWidget(openFileBtn);
    controlsLayout->addWidget(fullscreenBtn);

    // Main Layout Assembly
    auto *mainLayout = new QVBoxLayout();
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    mainLayout->addWidget(headerWidget);
    mainLayout->addWidget(displayStack, 1);
    mainLayout->addWidget(progressWidget);
    mainLayout->addWidget(controlsWidget);

    auto *centralWidget = new QWidget(this);
    centralWidget->setLayout(mainLayout);
    centralWidget->setStyleSheet("background: #0f111a;");
    setCentralWidget(centralWidget);

    // Чтобы mouseMoveEvent приходил без зажатых кнопок
    setMouseTracking(true);
    centralWidget->setMouseTracking(true);

    // Connections
    connect(playPauseBtn, &QPushButton::clicked, this, &MainWindow::playPause);
    connect(skipBackBtn, &QPushButton::clicked, this, &MainWindow::skipBackward);
    connect(skipForwardBtn, &QPushButton::clicked, this, &MainWindow::skipForward);
    connect(openFileBtn, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(fullscreenBtn, &QPushButton::clicked, this, &MainWindow::toggleFullscreen);
    connect(progressSlider, &QSlider::sliderMoved, this, &MainWindow::onSliderMoved);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj != videoWidget) {
        return QMainWindow::eventFilter(obj, event);
    }

    if (event->type() == QEvent::MouseButtonPress) {
        if (displayStack->currentIndex() == 1) {
            playPause();
            return true;
        }
    } else if (event->type() == QEvent::MouseButtonDblClick) {
        if (displayStack->currentIndex() == 1) {
            toggleFullscreen();
            return true;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onMediaLoaded()
{
    if (player->mediaStatus() == QMediaPlayer::LoadedMedia ||
        player->mediaStatus() == QMediaPlayer::BufferedMedia) {
        // Подгонка размера окна под видео
        QSize videoSize = videoWidget->sizeHint();
        if (!videoSize.isEmpty() && videoSize.width() > 100 && videoSize.height() > 100) {
            QScreen *screen = QGuiApplication::primaryScreen();
            if (screen) {
                QRect screenGeometry = screen->availableGeometry();
                QSize maxSize(screenGeometry.width() * 0.85, screenGeometry.height() * 0.85);
                if (videoSize.width() > maxSize.width() || videoSize.height() > maxSize.height()) {
                    videoSize.scale(maxSize, Qt::KeepAspectRatio);
                }
                resize(qMax(720, videoSize.width()), qMax(420, videoSize.height()));
            }
        }
    }
}

void MainWindow::loadMedia(const QString &filePath)
{
    if (filePath.isEmpty()) return;

    currentFilePath = filePath;
    QFileInfo fi(filePath);
    QString ext = fi.suffix().toLower();

    titleLabel->setText(fi.fileName());

    player->stop();
    if (currentMovie) {
        delete currentMovie;
        currentMovie = nullptr;
    }
    imageLabel->clear();
    lastPosition = -1;

    if (ext == "gif") {
        currentMovie = new QMovie(filePath);
        if (currentMovie->isValid()) {
            imageLabel->setMovie(currentMovie);
            currentMovie->start();
            displayStack->setCurrentIndex(2);
        }
    }
    else if (ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "bmp" || ext == "webp") {
        QPixmap pixmap(filePath);
        if (!pixmap.isNull()) {
            imageLabel->setPixmap(pixmap.scaled(
                displayStack->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            ));
            displayStack->setCurrentIndex(2);
        }
    }
    else {
        // Видео
        displayStack->setCurrentIndex(1);
        player->setSource(QUrl::fromLocalFile(filePath));
        player->play();
    }
}

void MainWindow::openFile()
{
    QString file = QFileDialog::getOpenFileName(
        this,
        "Открыть медиафайл",
        QDir::homePath(),
        "Все поддерживаемые (*.mp4 *.mkv *.avi *.mov *.webm *.wmv *.jpg *.jpeg *.png *.gif *.webp)"
    );
    if (!file.isEmpty()) {
        loadMedia(file);
    }
}

void MainWindow::playPause()
{
    if (displayStack->currentIndex() != 1) {
        return;
    }

    if (player->playbackState() == QMediaPlayer::PlayingState) {
        player->pause();
    } else {
        player->play();
    }
}

void MainWindow::skipBackward()
{
    if (displayStack->currentIndex() != 1) return;
    qint64 newPos = qMax(qint64(0), player->position() - 5000);
    player->setPosition(newPos);
}

void MainWindow::skipForward()
{
    if (displayStack->currentIndex() != 1) return;
    qint64 newPos = qMin(player->duration(), player->position() + 5000);
    player->setPosition(newPos);
}

void MainWindow::updatePosition(qint64 pos)
{
    if (pos == lastPosition) return;
    lastPosition = pos;

    if (!isDraggingSlider) {
        progressSlider->setValue(pos);
    }

    int currentSec = pos / 1000;
    timeLabel->setText(QString("%1:%2 / %3")
                           .arg(currentSec / 60, 2, 10, QChar('0'))
                           .arg(currentSec % 60, 2, 10, QChar('0'))
                           .arg(durationStr.isEmpty() ? "00:00" : durationStr));
}

void MainWindow::updateDuration(qint64 dur)
{
    progressSlider->setRange(0, dur);

    int totalSec = dur / 1000;
    durationStr = QString("%1:%2")
                      .arg(totalSec / 60, 2, 10, QChar('0'))
                      .arg(totalSec % 60, 2, 10, QChar('0'));

    updatePosition(player->position());
}

void MainWindow::onSliderMoved(int pos)
{
    isDraggingSlider = true;
    player->setPosition(pos);
    isDraggingSlider = false;
}

void MainWindow::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    playPauseBtn->setText(state == QMediaPlayer::PlayingState ? "⏸" : "▶");
}

void MainWindow::onErrorOccurred(QMediaPlayer::Error error, const QString &errorString)
{
    Q_UNUSED(error);
    if (!errorString.isEmpty()) {
        QMessageBox::warning(this, "Ошибка воспроизведения", errorString);
    }
}

void MainWindow::toggleFullscreen()
{
    isFullscreen = !isFullscreen;
    if (isFullscreen) {
        showFullScreen();
        // Сразу прячем UI, чтобы по движению мыши он появлялся
        hideInterface();
        hideUiTimer->start();
    } else {
        hideUiTimer->stop();
        showNormal();
        showInterface();
    }
    updateFullscreenButton();
}

void MainWindow::showInterface()
{
    menuBar()->setVisible(true);
    statusBar()->setVisible(true);
    headerWidget->show();
    progressWidget->show();
    controlsWidget->show();
}

void MainWindow::hideInterface()
{
    menuBar()->setVisible(false);
    statusBar()->setVisible(false);
    headerWidget->hide();
    progressWidget->hide();
    controlsWidget->hide();
}

void MainWindow::updateFullscreenButton()
{
    fullscreenBtn->setText(isFullscreen ? "❐" : "⛶");
}

void MainWindow::onHideUiTimeout()
{
    if (isFullscreen) {
        hideInterface();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (isFullscreen) {
        // Показать UI и перезапустить таймер авто-скрытия
        if (!headerWidget->isVisible()) {
            showInterface();
        }
        hideUiTimer->start();
    }
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::enterEvent(QEnterEvent *event)
{
    if (isFullscreen) {
        showInterface();
        hideUiTimer->start();
    }
    QMainWindow::enterEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Space:
        playPause();
        break;
    case Qt::Key_Left:
        skipBackward();
        break;
    case Qt::Key_Right:
        skipForward();
        break;
    case Qt::Key_F:
        toggleFullscreen();
        break;
    case Qt::Key_Escape:
        if (isFullscreen) {
            toggleFullscreen();
        }
        break;
    case Qt::Key_O:
        openFile();
        break;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty()) {
        QString localPath = urls.first().toLocalFile();
        if (!localPath.isEmpty()) {
            loadMedia(localPath);
        }
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (displayStack->currentIndex() == 2 && !currentFilePath.isEmpty()) {
        QFileInfo fi(currentFilePath);
        QString ext = fi.suffix().toLower();
        if (ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "bmp" || ext == "webp") {
            QPixmap pixmap(currentFilePath);
            if (!pixmap.isNull()) {
                imageLabel->setPixmap(pixmap.scaled(
                    displayStack->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                ));
            }
        }
    }
}
