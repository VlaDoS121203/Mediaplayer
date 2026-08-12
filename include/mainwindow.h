#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QFileDialog>
#include <QStackedWidget>
#include <QMovie>
#include <QKeyEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QTimer>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void playPause();
    void skipBackward();
    void skipForward();
    void openFile();
    void toggleFullscreen();
    void onHideUiTimeout();
    void updatePosition(qint64 pos);
    void updateDuration(qint64 dur);
    void onSliderMoved(int pos);
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onErrorOccurred(QMediaPlayer::Error error, const QString &errorString);
    void onMediaLoaded();

private:
    void showInterface();
    void hideInterface();
    void updateFullscreenButton();

private:
    void setupUI();
    void setupMedia();
    QWidget* createDropArea();
    void loadMedia(const QString &filePath);

    QMediaPlayer *player;
    QAudioOutput *audioOutput;

    QStackedWidget *displayStack;
    QVideoWidget *videoWidget;
    QLabel *imageLabel;
    QWidget *dropAreaWidget;
    QMovie *currentMovie;

    QPushButton *playPauseBtn;
    QPushButton *skipBackBtn;
    QPushButton *skipForwardBtn;
    QPushButton *openFileBtn;
    QPushButton *fullscreenBtn;

    QSlider *progressSlider;
    QLabel *timeLabel;
    QLabel *titleLabel;

    QWidget *headerWidget;
    QWidget *progressWidget;
    QWidget *controlsWidget;

    QTimer *hideUiTimer;

    bool isDraggingSlider;
    bool isFullscreen;
    qint64 lastPosition;
    QString durationStr;
    QString currentFilePath;
};

#endif // MAINWINDOW_H
