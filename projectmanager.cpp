#include "projectmanager.h"
#include "miniz.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

bool ProjectManager::saveProject(const QString &filePath,
                                 const QString &htmlContent,
                                 const QString &mediaSourcePath,
                                 qint64 videoPositionMs,
                                 QString *errorString) {
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));

    // Inicializa o arquivo zip para gravação direta no disco
    if (!mz_zip_writer_init_file(&zip, filePath.toUtf8().constData(), 0)) {
        if (errorString) *errorString = "Falha ao criar o arquivo .scribe.";
        return false;
    }

    // 1. Grava o transcript.html (comprimido)
    QByteArray htmlBytes = htmlContent.toUtf8();
    if (!mz_zip_writer_add_mem(&zip, "transcript.html",
                               htmlBytes.constData(), htmlBytes.size(),
                               MZ_DEFAULT_COMPRESSION)) {
        if (errorString) *errorString = "Falha ao adicionar transcript.html ao projeto.";
        mz_zip_writer_end(&zip);
        return false;
    }

    // 2. Prepara os metadados
    QJsonObject metaObj;
    metaObj["videoPositionMs"] = videoPositionMs;

    // 3. Adiciona o vídeo ao container se o caminho existir
    if (!mediaSourcePath.isEmpty() && QFile::exists(mediaSourcePath)) {
        QString mediaFileName = QFileInfo(mediaSourcePath).fileName();
        metaObj["mediaFileName"] = mediaFileName;

        QString archiveEntry = "media/" + mediaFileName;

        // Usa mz_zip_writer_add_file para ler direto do disco sem estourar memória RAM
        if (!mz_zip_writer_add_file(&zip,
                                    archiveEntry.toUtf8().constData(),
                                    mediaSourcePath.toUtf8().constData(),
                                    nullptr, 0,
                                    MZ_NO_COMPRESSION)) {
            qWarning() << "Falha ao empacotar a mídia:" << mediaSourcePath;
        }
    } else {
        qDebug() << "Nenhum arquivo de mídia encontrado no caminho:" << mediaSourcePath;
    }

    // 4. Grava o metadata.json
    QJsonDocument doc(metaObj);
    QByteArray metaBytes = doc.toJson(QJsonDocument::Compact);
    if (!mz_zip_writer_add_mem(&zip, "metadata.json",
                               metaBytes.constData(), metaBytes.size(),
                               MZ_DEFAULT_COMPRESSION)) {
        if (errorString) *errorString = "Falha ao adicionar metadata.json ao projeto.";
        mz_zip_writer_end(&zip);
        return false;
    }

    // 5. Finaliza e grava a tabela central do ZIP
    if (!mz_zip_writer_finalize_archive(&zip)) {
        if (errorString) *errorString = "Falha ao finalizar gravação do arquivo .scribe.";
        mz_zip_writer_end(&zip);
        return false;
    }

    mz_zip_writer_end(&zip);
    return true;
}

bool ProjectManager::loadProject(const QString &filePath,
                                 ProjectData &outData,
                                 QString *errorString) {
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));

    if (!mz_zip_reader_init_file(&zip, filePath.toUtf8().constData(), 0)) {
        if (errorString) *errorString = "Falha ao ler o arquivo .scribe ou formato inválido.";
        return false;
    }

    // 1. Lê o transcript.html
    size_t htmlSize = 0;
    void *htmlBuffer = mz_zip_reader_extract_file_to_heap(&zip, "transcript.html", &htmlSize, 0);
    if (!htmlBuffer) {
        if (errorString) *errorString = "O arquivo transcript.html não foi encontrado no projeto.";
        mz_zip_reader_end(&zip);
        return false;
    }
    outData.htmlContent = QString::fromUtf8(reinterpret_cast<char*>(htmlBuffer), static_cast<int>(htmlSize));
    mz_free(htmlBuffer);

    // 2. Lê o metadata.json
    size_t metaSize = 0;
    void *metaBuffer = mz_zip_reader_extract_file_to_heap(&zip, "metadata.json", &metaSize, 0);
    if (metaBuffer) {
        QByteArray metaBytes(reinterpret_cast<char*>(metaBuffer), static_cast<int>(metaSize));
        QJsonDocument doc = QJsonDocument::fromJson(metaBytes);
        if (doc.isObject()) {
            QJsonObject obj = doc.object();
            outData.videoPositionMs = obj["videoPositionMs"].toInteger();
            outData.mediaFileName = obj["mediaFileName"].toString();
        }
        mz_free(metaBuffer);
    }

    // 3. Lê o arquivo de mídia da pasta media/ (se existir)
    if (!outData.mediaFileName.isEmpty()) {
        QString mediaEntry = "media/" + outData.mediaFileName;
        size_t mediaSize = 0;
        void *mediaBuffer = mz_zip_reader_extract_file_to_heap(&zip, mediaEntry.toUtf8().constData(), &mediaSize, 0);
        if (mediaBuffer) {
            outData.mediaBytes = QByteArray(reinterpret_cast<char*>(mediaBuffer), static_cast<int>(mediaSize));
            mz_free(mediaBuffer);
        }
    }

    mz_zip_reader_end(&zip);
    return true;
}
