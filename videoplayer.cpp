#include "videoplayer.h"
#include <QAudioOutput>

VideoPlayer::VideoPlayer(QWidget *parent) : QWidget(parent) {
    mediaPlayer = new QMediaPlayer(this);
    QAudioOutput *audioOutput = new QAudioOutput(this);
    mediaPlayer->setAudioOutput(audioOutput);

    videoWidget = new QVideoWidget(this);
    mediaPlayer->setVideoOutput(videoWidget);

    // --- Criar a Tela de Boas-Vindas (Overlay) ---
    overlayWidget = new QWidget(this);
    overlayWidget->setStyleSheet("background-color: #1e1e1e;"); // Fundo escuro

    selectVideoBtn = new QPushButton(tr("Selecionar Vídeo"), overlayWidget);
    selectVideoBtn->setStyleSheet(
        "QPushButton { padding: 12px 24px; font-size: 14px; font-weight: bold; "
        "background-color: #0066cc; color: white; border: none; border-radius: 6px; }"
        "QPushButton:hover { background-color: #0052a3; }"
        );

    QVBoxLayout *overlayLayout = new QVBoxLayout(overlayWidget);
    overlayLayout->addWidget(selectVideoBtn, 0, Qt::AlignCenter);

    // --- Empilhar o Overlay e o QVideoWidget ---
    stackedLayout = new QStackedLayout();
    stackedLayout->addWidget(overlayWidget); // Índice 0
    stackedLayout->addWidget(videoWidget);   // Índice 1
    stackedLayout->setCurrentIndex(0);        // Começa mostrando o botão

    // 2. Criar os controles de interface
    playPauseButton = new QPushButton(tr("Play"), this);
    timeSlider = new QSlider(Qt::Horizontal, this);
    timeSlider->setRange(0, 0);

    timeLabel = new QLabel("00:00:00 / 00:00:00", this);

    // Layout dos controles (Horizontal)
    QHBoxLayout *controlsLayout = new QHBoxLayout();
    controlsLayout->addWidget(playPauseButton);
    controlsLayout->addWidget(timeSlider);
    controlsLayout->addWidget(timeLabel);

    // Layout principal do componente (Vertical: Vídeo em cima, controles embaixo)
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(videoWidget, 1); // 1 = expande para ocupar o espaço
    mainLayout->addLayout(controlsLayout);

    // 3. Conectar Sinais e Slots internos
    connect(playPauseButton, &QPushButton::clicked, this, &VideoPlayer::togglePlayPause);
    connect(selectVideoBtn, &QPushButton::clicked, this, &VideoPlayer::openVideoRequested);

    // Atualiza a barra de tempo conforme o vídeo avança
    connect(mediaPlayer, &QMediaPlayer::positionChanged, this, &VideoPlayer::onPositionChanged);
    connect(mediaPlayer, &QMediaPlayer::durationChanged, this, &VideoPlayer::onDurationChanged);

    // Trata o arraste da barra de tempo pelo usuário
    connect(timeSlider, &QSlider::sliderMoved, this, &VideoPlayer::onSliderMoved);
    connect(timeSlider, &QSlider::sliderPressed, this, [this]() { isSeeking = true; });
    connect(timeSlider, &QSlider::sliderReleased, this, [this]() {
        isSeeking = false;
        mediaPlayer->setPosition(timeSlider->value());
    });

    // Desativa o foco por Tab
    playPauseButton->setFocusPolicy(Qt::NoFocus);
    timeSlider->setFocusPolicy(Qt::NoFocus);
    selectVideoBtn->setFocusPolicy(Qt::NoFocus);
}

void VideoPlayer::loadVideo(const QUrl &url) {
    currentMediaUrl = url;
    mediaPlayer->setSource(url);
    stackedLayout->setCurrentIndex(1);
    play();
}

void VideoPlayer::play() {
    mediaPlayer->play();
    playPauseButton->setText(tr("Pause"));
}

void VideoPlayer::pause() {
    mediaPlayer->pause();
    playPauseButton->setText(tr("Play"));
}

void VideoPlayer::togglePlayPause() {
    if (mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        pause();
    } else {
        play();
    }
}

void VideoPlayer::seekTo(qint64 positionMs) {
    mediaPlayer->setPosition(positionMs);
}

qint64 VideoPlayer::position() const {
    return mediaPlayer->position();
}

void VideoPlayer::resetPlayer() {
    mediaPlayer->stop();
    mediaPlayer->setSource(QUrl()); // Limpa a fonte do player de mídia
    currentMediaUrl = QUrl();       // Reseta a URL armazenada
    stackedLayout->setCurrentIndex(0); // Volta a exibir a tela com o botão "Selecionar Vídeo"
    timeLabel->setText("00:00:00 / 00:00:00");
    timeSlider->setValue(0);
}

void VideoPlayer::onPositionChanged(qint64 positionMs) {
    // Atualiza a barra apenas se o usuário não estiver arrastando a bolinha manualmente
    if (!isSeeking) {
        timeSlider->setValue(positionMs);
    }
    timeLabel->setText(QString("%1 / %2")
                           .arg(formatTime(positionMs))
                           .arg(formatTime(mediaPlayer->duration())));

    emit positionChanged(positionMs);
}

void VideoPlayer::onDurationChanged(qint64 durationMs) {
    timeSlider->setRange(0, durationMs);
}

void VideoPlayer::onSliderMoved(int position) {
    timeLabel->setText(QString("%1 / %2")
                           .arg(formatTime(position))
                           .arg(formatTime(mediaPlayer->duration())));
}

QString VideoPlayer::formatTime(qint64 ms) const {
    int totalSeconds = ms / 1000;
    int seconds = totalSeconds % 60;
    int minutes = (totalSeconds / 60) % 60;
    int hours = totalSeconds / 3600;

    return QString("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}
