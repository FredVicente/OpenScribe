#include "videoplayer.h"
#include <QAudioOutput>
#include <QStyle>

VideoPlayer::VideoPlayer(QWidget *parent) : QWidget(parent) {
    mediaPlayer = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    mediaPlayer->setAudioOutput(audioOutput);

    videoWidget = new QVideoWidget(this);
    mediaPlayer->setVideoOutput(videoWidget);

    // Layout de alternância (Tela inicial vs Player ativo)
    stackedLayout = new QStackedLayout();

    // 1. Tela Inicial
    QWidget *initialWidget = new QWidget(this);
    QVBoxLayout *initLayout = new QVBoxLayout(initialWidget);
    selectVideoBtn = new QPushButton(tr("Selecionar Vídeo"), this);
    selectVideoBtn->setFocusPolicy(Qt::NoFocus);
    initLayout->addStretch();
    initLayout->addWidget(selectVideoBtn, 0, Qt::AlignCenter);
    initLayout->addStretch();
    stackedLayout->addWidget(initialWidget);

    // 2. Tela com Vídeo e Controles
    QWidget *playerWidget = new QWidget(this);
    QVBoxLayout *playerLayout = new QVBoxLayout(playerWidget);
    playerLayout->setContentsMargins(0, 0, 0, 0);
    playerLayout->setSpacing(4);

    playerLayout->addWidget(videoWidget, 1);

    // Controles inferiores
    QWidget *controlBar = new QWidget(this);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlBar);
    controlLayout->setContentsMargins(8, 4, 8, 8);
    controlLayout->setSpacing(4);

    // Adiciona a barra de tempo
    timeBar = new TimeBarWidget(this);
    controlLayout->addWidget(timeBar);

    // Linha de botões e contador
    QHBoxLayout *btnLayout = new QHBoxLayout();
    playPauseButton = new QPushButton(this);
    playPauseButton->setFocusPolicy(Qt::NoFocus);
    playPauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    playPauseButton->setToolTip(tr("Play/Pause (Tab)"));

    timeLabel = new QLabel("00:00:00.000 / 00:00:00.000", this);
    timeLabel->setStyleSheet("QLabel { font-family: monospace; font-size: 11px; }");

    btnLayout->addWidget(playPauseButton);
    btnLayout->addStretch();
    btnLayout->addWidget(timeLabel);

    controlLayout->addLayout(btnLayout);
    playerLayout->addWidget(controlBar, 0);

    stackedLayout->addWidget(playerWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addLayout(stackedLayout);

    // Conexões de eventos
    connect(selectVideoBtn, &QPushButton::clicked, this, &VideoPlayer::openVideoRequested);
    connect(playPauseButton, &QPushButton::clicked, this, &VideoPlayer::togglePlayPause);
    connect(mediaPlayer, &QMediaPlayer::positionChanged, this, &VideoPlayer::onPositionChanged);
    connect(mediaPlayer, &QMediaPlayer::durationChanged, this, &VideoPlayer::onDurationChanged);
    connect(timeBar, &TimeBarWidget::seekRequested, this, &VideoPlayer::seekTo);
}

void VideoPlayer::loadVideo(const QUrl &url) {
    currentMediaUrl = url;
    mediaPlayer->setSource(url);
    stackedLayout->setCurrentIndex(1);
    play();
}

void VideoPlayer::resetPlayer() {
    mediaPlayer->stop();
    mediaPlayer->setSource(QUrl());
    currentMediaUrl = QUrl();
    timeBar->setDuration(0);
    timeBar->setPosition(0);
    stackedLayout->setCurrentIndex(0);
    timeLabel->setText("00:00:00.000 / 00:00:00.000");
    playPauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
}

void VideoPlayer::togglePlayPause() {
    if (mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        pause();
    } else {
        // Se estava pausado e vai dar play, recua ~300ms para compensar
        qint64 currentPos = mediaPlayer->position();
        qint64 rewindAmount = 200;

        if (currentPos > rewindAmount) {
            mediaPlayer->setPosition(currentPos - rewindAmount);
        }

        play();
    }
}
void VideoPlayer::play() {
    mediaPlayer->play();
    playPauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
}

void VideoPlayer::pause() {
    mediaPlayer->pause();
    playPauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
}

void VideoPlayer::seekTo(qint64 positionMs) {
    mediaPlayer->setPosition(positionMs);
}

void VideoPlayer::seekForward(qint64 milliseconds) {
    qint64 currentPos = mediaPlayer->position();
    qint64 duration = mediaPlayer->duration();
    qint64 newPos = qMin(currentPos + milliseconds, duration);

    mediaPlayer->setPosition(newPos);
}

void VideoPlayer::seekBackward(qint64 milliseconds) {
    qint64 currentPos = mediaPlayer->position();
    qint64 newPos = qMax(qint64(0), currentPos - milliseconds);

    mediaPlayer->setPosition(newPos);
}

void VideoPlayer::onPositionChanged(qint64 pos) {
    timeBar->setPosition(pos);
    updateTimeLabel();
}

void VideoPlayer::onDurationChanged(qint64 dur) {
    timeBar->setDuration(dur);
    updateTimeLabel();
}

void VideoPlayer::updateTimeLabel() {
    QString current = TimeBarWidget::formatTime(mediaPlayer->position());
    QString total = TimeBarWidget::formatTime(mediaPlayer->duration());
    timeLabel->setText(QString("%1 / %2").arg(current, total));
}
