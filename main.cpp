// main.cpp
#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    // qputenv("QT_FFMPEG_DECODE_FORMAT", "software");
    QApplication app(argc, argv);

    // Identify the app so QSettings (used to persist the custom spell-check
    // dictionary) writes to a stable, app-specific location.
    QCoreApplication::setOrganizationName("OpenScribe");
    QCoreApplication::setApplicationName("OpenScribe");

    MainWindow window;
    window.show();
    return app.exec();
}
