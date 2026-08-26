#ifndef VIDEOPLAYER_H
#define VIDEOPLAYER_H

#include <QWidget>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QUrl>
#include <QStackedLayout>

class VideoPlayer : public QWidget {
    Q_OBJECT

public:
    explicit VideoPlayer(QWidget *parent = nullptr);

    // Métodos utilitários que a MainWindow chamará
    void loadVideo(const QUrl &url);
    void seekTo(qint64 positionMs);
    qint64 position() const;
    QString currentSourcePath() const { return currentMediaUrl.toLocalFile(); }
    void resetPlayer();

public slots:
    void play();
    void pause();
    void togglePlayPause();

signals:
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void openVideoRequested();

private slots:
    void onPositionChanged(qint64 positionMs);
    void onDurationChanged(qint64 durationMs);
    void onSliderMoved(int position);

private:
    QMediaPlayer *mediaPlayer = nullptr;
    QVideoWidget *videoWidget = nullptr;

    QStackedLayout *stackedLayout = nullptr;
    QWidget *overlayWidget = nullptr;
    QPushButton *selectVideoBtn = nullptr;

    QPushButton *playPauseButton = nullptr;
    QSlider *timeSlider = nullptr;
    QLabel *timeLabel = nullptr;

    bool isSeeking = false;
    QString formatTime(qint64 ms) const;

    QUrl currentMediaUrl;
};

#endif // VIDEOPLAYER_H
