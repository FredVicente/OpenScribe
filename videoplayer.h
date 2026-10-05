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
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>
#include <QAudioOutput>

class TimeBarWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimeBarWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(24);
        setFixedHeight(24);
        setMouseTracking(true); // Permite capturar movimento sem precisar clicar
        setFocusPolicy(Qt::NoFocus);
        setDarkThemeColors(true);
    }

    void setDarkThemeColors(bool isDark) {
        if (isDark) {
            m_bgColor = QColor("#222222");
            m_borderColor = QColor("#3a3a3a");
            m_progressColor = QColor("#1e3d59");
            m_hoverLineColor = QColor(255, 255, 255, 140);
            m_playheadColor = QColor("#00bcd4");
        } else {
            m_bgColor = QColor("#e5e5ea");
            m_borderColor = QColor("#d1d1d6");
            m_progressColor = QColor("#c7e0f4");
            m_hoverLineColor = QColor(0, 0, 0, 100);
            m_playheadColor = QColor("#007acc");
        }
        update();
    }

    void setDuration(qint64 duration) {
        m_duration = duration;
        update();
    }

    void setPosition(qint64 position) {
        m_position = position;
        update();
    }

    static QString formatTime(qint64 ms) {
        if (ms < 0) ms = 0;
        int hours = ms / 3600000;
        int minutes = (ms % 3600000) / 60000;
        int seconds = (ms % 60000) / 1000;
        int millis = ms % 1000;
        return QString("%1:%2:%3.%4")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'))
            .arg(millis, 3, 10, QChar('0'));
    }

signals:
    void seekRequested(qint64 positionMs);

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        int w = width();
        int h = height();

        // 1. Fundo da barra
        p.fillRect(rect(), m_bgColor);
        p.setPen(m_borderColor);
        p.drawRect(0, 0, w - 1, h - 1);

        if (m_duration <= 0) return;

        // 2. Progresso percorrido
        double progressRatio = static_cast<double>(m_position) / m_duration;
        int progressWidth = static_cast<int>(progressRatio * w);
        p.fillRect(0, 0, progressWidth, h, m_progressColor);

        // 3. Hover Guide
        if (m_hoverX >= 0 && m_hoverX < w) {
            p.setPen(QPen(m_hoverLineColor, 1, Qt::DashLine));
            p.drawLine(m_hoverX, 0, m_hoverX, h);
        }

        // 4. Playhead
        int playheadX = progressWidth;
        if (playheadX >= w) playheadX = w - 1;

        p.setPen(QPen(m_playheadColor, 2));
        p.drawLine(playheadX, 0, playheadX, h);

        p.setBrush(m_playheadColor);
        p.setPen(Qt::NoPen);
        QPolygon marker;
        marker << QPoint(playheadX - 5, 0)
               << QPoint(playheadX + 5, 0)
               << QPoint(playheadX, 6);
        p.drawPolygon(marker);
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && m_duration > 0) {
            seekToMousePos(event->pos().x());
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_duration > 0) {
            m_hoverX = event->pos().x();
            update(); // Redesenha para atualizar a linha do mouse

            if (event->buttons() & Qt::LeftButton) {
                seekToMousePos(event->pos().x());
            }

            qint64 hoverMs = posToMs(event->pos().x());
            QPoint globalPos = mapToGlobal(QPoint(event->pos().x(), -10));
            QToolTip::showText(globalPos, formatTime(hoverMs), this);
        }
    }

    void leaveEvent(QEvent *) override {
        m_hoverX = -1; // Remove a linha quando o mouse sai da barra
        update();
    }

private:
    qint64 m_duration = 0;
    qint64 m_position = 0;
    int m_hoverX = -1; // Posição atual do mouse na barra (-1 quando fora)

    QColor m_bgColor;
    QColor m_borderColor;
    QColor m_progressColor;
    QColor m_hoverLineColor;
    QColor m_playheadColor;

    qint64 posToMs(int x) const {
        if (width() <= 0) return 0;
        double ratio = static_cast<double>(x) / width();
        ratio = qBound(0.0, ratio, 1.0);
        return static_cast<qint64>(ratio * m_duration);
    }

    void seekToMousePos(int x) {
        qint64 targetMs = posToMs(x);
        emit seekRequested(targetMs);
    }
};

class VideoPlayer : public QWidget {
    Q_OBJECT

public:
    explicit VideoPlayer(QWidget *parent = nullptr);

    // Métodos utilitários que a MainWindow chamará
    void loadVideo(const QUrl &url);
    void seekTo(qint64 positionMs);
    qint64 position() const { return mediaPlayer ? mediaPlayer->position() : 0; }
    QString currentSourcePath() const { return currentMediaUrl.toLocalFile(); }
    void resetPlayer();
    void setThemeColors(bool isDark) {
        if (timeBar) {
            timeBar->setDarkThemeColors(isDark);
        }
    }

public slots:
    void play();
    void pause();
    void togglePlayPause();
    void seekForward(qint64 milliseconds = 5000);  // Avança (padrão 5000ms / 5s)
    void seekBackward(qint64 milliseconds = 5000); // Volta (padrão 5000ms / 5s)

signals:
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void openVideoRequested();

private slots:
    void onPositionChanged(qint64 positionMs);
    void onDurationChanged(qint64 durationMs);

private:
    void updateTimeLabel(); // <-- Declarado aqui

    QMediaPlayer *mediaPlayer = nullptr;
    QAudioOutput *audioOutput = nullptr; // <-- Declarado aqui
    QVideoWidget *videoWidget = nullptr;

    QStackedLayout *stackedLayout = nullptr;
    QPushButton *selectVideoBtn = nullptr;

    QPushButton *playPauseButton = nullptr;
    TimeBarWidget *timeBar = nullptr;    // <-- Renomeado de timeSlider para timeBar
    QLabel *timeLabel = nullptr;

    QUrl currentMediaUrl;
};

#endif // VIDEOPLAYER_H
