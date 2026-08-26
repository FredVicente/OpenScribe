#ifndef PROJECTMANAGER_H
#define PROJECTMANAGER_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QByteArray>

class ProjectManager {
public:
    struct ProjectData {
        QString htmlContent;
        qint64 videoPositionMs = 0;
        QString mediaFileName;
        QByteArray mediaBytes; // Utilizado para transferir a mídia
    };

    // Salva os dados no arquivo .scribe
    static bool saveProject(const QString &filePath,
                            const QString &htmlContent,
                            const QString &mediaSourcePath,
                            qint64 videoPositionMs,
                            QString *errorString = nullptr);

    // Carrega os dados do arquivo .scribe
    static bool loadProject(const QString &filePath,
                            ProjectData &outData,
                            QString *errorString = nullptr);
};

#endif // PROJECTMANAGER_H
