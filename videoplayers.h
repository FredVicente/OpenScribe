#ifndef VIDEOPLAYERS_H
#define VIDEOPLAYERS_H

#include <QWidget>

class VideoPlayer : public QWidget
{
    Q_OBJECT
public:
    explicit VideoPlayer(QWidget *parent = nullptr);

signals:
};

#endif // VIDEOPLAYERS_H
