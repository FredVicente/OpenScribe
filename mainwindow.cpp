#include "mainwindow.h"
#include "docxconverter.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QImageReader>
#include <QBuffer>
#include <QPageLayout>
#include <QtMath>
#include <QUuid>
#include <QRegularExpression>
#include <QApplication>
#include <QElapsedTimer>
#include <QInputDialog>
#include <QVariant>
#include <QSplitter>
#include <QShortcut>
#include "editor.h"
#include "videoplayer.h"
#include "projectmanager.h"
#include <QTemporaryFile>
#include <QStandardPaths>
#include <QGuiApplication>
#include <QStyleHints>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    editor = new Editor(this);
    editor->setAcceptRichText(true);
    editor->setAutoFormatting(QTextEdit::AutoNone);

    timestampShortcut = new QShortcut(this);
    timestampShortcut->setContext(Qt::ApplicationShortcut);
    connect(timestampShortcut, &QShortcut::activated, this, &MainWindow::insertVideoTimestamp);
    loadShortcutsAndSnippets();

    spellHighlighter = new SpellHighlighter(editor->document());
    editor->setSpellHighlighter(spellHighlighter);

    player = new VideoPlayer(this); // Instancia o player de vídeo

    connect(editor, &Editor::timestampClicked, player, &VideoPlayer::seekTo);
    connect(editor, &Editor::playPauseRequested, player, &VideoPlayer::togglePlayPause);
    connect(editor->document(), &QTextDocument::modificationChanged, this, [this](bool /*changed*/) {
        updateWindowTitle();
    });

    connect(editor, &Editor::seekForwardRequested, player, [this]() {
        player->seekForward(5000); // 5000 ms = 5 segundos
    });
    connect(editor, &Editor::seekBackwardRequested, player, [this]() {
        player->seekBackward(5000); // 5000 ms = 5 segundos
    });

    // 2. Criar o QSplitter (painel com divisão ajustável)
    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(player); // Esquerda: Vídeo
    splitter->addWidget(editor); // Direita: Editor de Texto

    // Define a proporção inicial da divisão (ex: 50% para cada lado)
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    // 4. Layout Container
    QWidget *container = new QWidget(this);
    QVBoxLayout *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);
    containerLayout->addWidget(splitter, 1);

    setCentralWidget(container);

    // 5. Atalho global para Play/Pause com a tecla Tab
    QShortcut *playPauseShortcut = new QShortcut(QKeySequence(Qt::Key_Tab), this);
    playPauseShortcut->setContext(Qt::ApplicationShortcut);
    connect(playPauseShortcut, &QShortcut::activated, player, &VideoPlayer::togglePlayPause);

    // 6. Conectar o clique do timestamp do Editor com o Seek do Player
    //connect(editor, &Editor::timestampClicked, player, &VideoPlayer::seekTo);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &MainWindow::onColorSchemeChanged);

    // 7. Configuração da Janela Maximizada
    updateWindowTitle();
    applyPageSetup();
    applySystemTheme();

    // Substitui o resize(800, 600) para abrir preenchendo a tela inteira
    showMaximized();

    // File Menu
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));

    QAction *newProjAct = fileMenu->addAction(tr("&New Project"), this, &MainWindow::newProject);
    newProjAct->setShortcut(QKeySequence::New);
    QAction *openProjAct = fileMenu->addAction(tr("&Open Project..."), this, &MainWindow::openProject);
    openProjAct->setShortcut(QKeySequence::Open);
    QAction *saveProjAct = fileMenu->addAction(tr("&Save Project"), this, &MainWindow::saveProject);
    saveProjAct->setShortcut(QKeySequence::Save);
    QAction *saveProjAsAct = fileMenu->addAction(tr("Save Project &As..."), this, &MainWindow::saveProjectAs);
    saveProjAsAct->setShortcut(QKeySequence("Ctrl+Shift+S"));

    fileMenu->addSeparator();

    QAction *openMediaAct = fileMenu->addAction(tr("Open &Media..."), this, &MainWindow::openMediaFile);
    openMediaAct->setShortcut(QKeySequence("Ctrl+Shift+O"));

    fileMenu->addSeparator();

    // Submenu de Exportação
    QMenu *exportMenu = fileMenu->addMenu(tr("&Export Transcription"));
    QAction *exportDocxAct = exportMenu->addAction(tr("Microsoft Word (.docx)..."), this, &MainWindow::exportToDocx);
    QAction *exportPdfAct = exportMenu->addAction(tr("PDF Document (.pdf)..."), this, &MainWindow::exportToPdf);

    fileMenu->addSeparator();

    QAction *pageSetupAct = fileMenu->addAction(tr("Page &Setup..."), this, &MainWindow::pageSetup);
    QAction *printAct = fileMenu->addAction(tr("&Print..."), this, &MainWindow::print);
    printAct->setShortcut(QKeySequence::Print);

    fileMenu->addSeparator();

    QAction *exitAct = fileMenu->addAction(tr("E&xit"), this, &MainWindow::exitApp);
    exitAct->setShortcut(QKeySequence::Quit);

    // Edit Menu
    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));
    QAction *undoAct = editMenu->addAction(tr("&Undo"), this, &MainWindow::undo);
    undoAct->setShortcut(QKeySequence::Undo);
    QAction *redoAct = editMenu->addAction(tr("&Redo"), this, &MainWindow::redo);
    redoAct->setShortcut(QKeySequence::Redo);
    editMenu->addSeparator();
    QAction *cutAct = editMenu->addAction(tr("Cu&t"), this, &MainWindow::cut);
    cutAct->setShortcut(QKeySequence::Cut);
    QAction *copyAct = editMenu->addAction(tr("&Copy"), this, &MainWindow::copy);
    copyAct->setShortcut(QKeySequence::Copy);
    QAction *pasteAct = editMenu->addAction(tr("&Paste"), this, &MainWindow::paste);
    pasteAct->setShortcut(QKeySequence::Paste);
    editMenu->addSeparator();
    QAction *shortcutsAct = editMenu->addAction(tr("Atalhos e Snippets..."), this, [this]() {
        SettingsDialog dialog(this);
        connect(&dialog, &SettingsDialog::settingsSaved, this, &MainWindow::loadShortcutsAndSnippets);
        dialog.exec();
    });

    // Chame o método de carregamento inicial
    loadShortcutsAndSnippets();

    // Format Menu
    QMenu *formatMenu = menuBar()->addMenu(tr("F&ormat"));
    QAction *boldAct = formatMenu->addAction(tr("&Bold"), this, &MainWindow::bold);
    boldAct->setShortcut(QKeySequence::Bold);
    boldAct->setCheckable(true);
    QAction *italicAct = formatMenu->addAction(tr("&Italic"), this, &MainWindow::italic);
    italicAct->setShortcut(QKeySequence::Italic);
    italicAct->setCheckable(true);
    QAction *underlineAct = formatMenu->addAction(tr("&Underline"), this, &MainWindow::underline);
    underlineAct->setShortcut(QKeySequence::Underline);
    underlineAct->setCheckable(true);

    // Insert Menu
    // QMenu *insertMenu = menuBar()->addMenu(tr("&Insert"));
    // QAction *imageAct = insertMenu->addAction(tr("I&mage"), this, &MainWindow::insertImage);

    // View Menu for theme selection
    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    QMenu *themeMenu = viewMenu->addMenu(tr("&Theme"));
    QAction *lightThemeAct = themeMenu->addAction(tr("Light (Black on White)"), this, &MainWindow::setLightTheme);
    QAction *darkThemeAct = themeMenu->addAction(tr("Dark (White on Black)"), this, &MainWindow::setDarkTheme);

    // Connections
    connect(player, &VideoPlayer::openVideoRequested, this, &MainWindow::openMediaFile);

    // Toolbar
    // QToolBar *toolBar = addToolBar(tr("Tools"));
    // toolBar->addAction(newAct);
    // toolBar->addAction(openAct);
    // toolBar->addAction(saveAct);
    // toolBar->addSeparator();
    // toolBar->addAction(undoAct);
    // toolBar->addAction(redoAct);
    // toolBar->addSeparator();
    // toolBar->addAction(boldAct);
    // toolBar->addAction(italicAct);
    // toolBar->addAction(underlineAct);
    // toolBar->addSeparator();
    // toolBar->addAction(imageAct);
    // toolBar->addAction(drawingAct);

    updateWindowTitle();

    applyPageSetup();
    applySystemTheme();
}

void MainWindow::loadShortcutsAndSnippets() {
    QMap<QString, QString> shortcuts;
    ShortcutManager::loadShortcuts(shortcuts);

    // Atualiza a combinação de teclas do atalho do Timestamp na MainWindow
    if (shortcuts.contains(ShortcutManager::ACTION_INSERT_TIMESTAMP)) {
        QString keySeqStr = shortcuts.value(ShortcutManager::ACTION_INSERT_TIMESTAMP);
        timestampShortcut->setKey(QKeySequence(keySeqStr));
    } else {
        // Padrão caso não exista no arquivo
        timestampShortcut->setKey(QKeySequence("Ctrl+;"));
    }

    // Passa a ordem de recarga ao Editor
    if (editor) {
        editor->reloadSettings();
    }
}

void MainWindow::insertVideoTimestamp() {
    if (player && editor) {
        // Pega a posição atual em milissegundos do player e insere no cursor do editor
        qint64 currentMs = player->position();
        editor->insertTimestamp(currentMs);
    }
}

MainWindow::~MainWindow() {}

void MainWindow::openMediaFile() {
    QString filePath = QFileDialog::getOpenFileName(
        this, tr("Selecionar Vídeo"), "",
        tr("Arquivos de Vídeo (*.mp4 *.mkv *.avi *.mov *.webm);;Todos os Arquivos (*)"));

    if (!filePath.isEmpty()) {
        player->loadVideo(QUrl::fromLocalFile(filePath));

        editor->document()->setModified(true);
        updateWindowTitle();
    }
}

void MainWindow::newProject() {
    if (!maybeSave()) return;

    editor->clear();
    editor->document()->setModified(false);
    currentProjectPath.clear();
    currentMediaFilePath.clear();

    if(player) {
        player->resetPlayer();
    }

    updateWindowTitle();
}

void MainWindow::openProject() {
    if (!maybeSave()) return;

    QString filePath = QFileDialog::getOpenFileName(
        this, tr("Open Project"), "",
        tr("OpenScribe Projects (*.scribe);;All Files (*)"));

    if (filePath.isEmpty()) return;

    QString error;
    ProjectManager::ProjectData data;
    if (!ProjectManager::loadProject(filePath, data, &error)) {
        QMessageBox::warning(this, tr("Erro ao Abrir"), error);
        return;
    }

    // 1. Carrega o texto
    spellHighlighter->disableSpellChecking();
    editor->setHtml(data.htmlContent);
    spellHighlighter->enableSpellChecking();

    // 2. Extrai e carrega a mídia se houver
    if (!data.mediaBytes.isEmpty()) {
        // Cria um arquivo temporário no sistema para o QMediaPlayer reproduzir
        QString tempPath = QDir::temp().filePath("openscribe_" + data.mediaFileName);
        QFile tempFile(tempPath);
        if (tempFile.open(QIODevice::WriteOnly)) {
            tempFile.write(data.mediaBytes);
            tempFile.close();
            currentMediaFilePath = tempPath;
            player->loadVideo(QUrl::fromLocalFile(tempPath));
            if (data.videoPositionMs > 0) {
                player->seekTo(data.videoPositionMs);
            }
        }
    }

    currentProjectPath = filePath;
    editor->document()->setModified(false);
    updateWindowTitle();
}

void MainWindow::saveProject() {
    if (currentProjectPath.isEmpty()) {
        saveProjectAs();
        return;
    }

    // Garante que o caminho da mídia não seja perdido
    QString mediaPath = currentMediaFilePath;
    if (mediaPath.isEmpty() && player) {
        mediaPath = player->currentSourcePath();
    }

    QString error;
    qint64 currentPos = player ? player->position() : 0;

    if (!ProjectManager::saveProject(currentProjectPath,
                                     editor->toHtml(),
                                     mediaPath,
                                     currentPos,
                                     &error)) {
        QMessageBox::warning(this, tr("Erro ao Salvar"), error);
        return;
    }

    editor->document()->setModified(false);
    updateWindowTitle();
}

void MainWindow::saveProjectAs() {
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Save Project As"), "",
        tr("OpenScribe Projects (*.scribe)"));

    if (filePath.isEmpty()) return;

    if (!filePath.endsWith(".scribe", Qt::CaseInsensitive)) {
        filePath += ".scribe";
    }

    currentProjectPath = filePath;
    saveProject();
    updateWindowTitle();
}

bool MainWindow::maybeSave() {
    // Se não houver modificações pendentes, pode prosseguir normalmente
    if (!editor || !editor->document()->isModified()) {
        return true;
    }

    const QMessageBox::StandardButton ret = QMessageBox::warning(
        this,
        tr("OpenScribe"),
        tr("O projeto foi modificado.\nDeseja salvar as alterações?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );

    switch (ret) {
    case QMessageBox::Save:
        saveProject();
        // Se ainda estiver modificado (ex: usuário cancelou o diálogo de Save As), aborta
        return !editor->document()->isModified();

    case QMessageBox::Discard:
        return true; // Prossegue descartando as alterações

    case QMessageBox::Cancel:
    default:
        return false; // Cancela a ação atual
    }
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (maybeSave()) {
        event->accept(); // Permite fechar o aplicativo
    } else {
        event->ignore(); // Bloqueia o fechamento da janela
    }
}

void MainWindow::exportToDocx() {
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Export to Word"), "",
        tr("Word Document (*.docx)"));
    if (filePath.isEmpty()) return;

    if (!filePath.endsWith(".docx", Qt::CaseInsensitive)) {
        filePath += ".docx";
    }

    QString error;
    if (!DocxConverter::exportDocx(editor->document(), filePath, &error)) {
        QMessageBox::warning(this, tr("Export Failed"), error);
    }
}

void MainWindow::exportToPdf() {
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Export to PDF"), "",
        tr("PDF Document (*.pdf)"));
    if (filePath.isEmpty()) return;

    if (!filePath.endsWith(".pdf", Qt::CaseInsensitive)) {
        filePath += ".pdf";
    }

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    printer.setPageSize(QPageSize(pageSizeId));
    printer.setPageMargins(
        QMarginsF(leftMargin / 72.0, topMargin / 72.0,
                  rightMargin / 72.0, bottomMargin / 72.0),
        QPageLayout::Inch);

    spellHighlighter->disableSpellChecking();
    editor->print(&printer);
    spellHighlighter->enableSpellChecking();
}

void MainWindow::undo()  { editor->undo(); }
void MainWindow::redo()  { editor->redo(); }
void MainWindow::cut()   { editor->cut(); }
void MainWindow::copy()  { editor->copy(); }
void MainWindow::paste() { editor->paste(); }

void MainWindow::bold() {
    QTextCharFormat fmt;
    fmt.setFontWeight(editor->fontWeight() == QFont::Bold ? QFont::Normal : QFont::Bold);
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::italic() {
    QTextCharFormat fmt;
    fmt.setFontItalic(!editor->fontItalic());
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::underline() {
    QTextCharFormat fmt;
    fmt.setFontUnderline(!editor->fontUnderline());
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::insertImage() {
    QElapsedTimer timer;
    timer.start();

    QString imagePath = QFileDialog::getOpenFileName(
        this, tr("Insert Image"), "", tr("Image Files (*.png *.jpg *.bmp)"));
    if (imagePath.isEmpty()) return;

    QImage image(imagePath);
    if (image.isNull()) {
        QMessageBox::warning(this, tr("Image Load Error"), tr("Failed to load image."));
        return;
    }

    QStringList options;
    options << "200" << "300" << "400";
    bool ok;
    QString widthStr = QInputDialog::getItem(
        this, tr("Select Image Width"), tr("Width (px):"), options, 0, false, &ok);
    if (!ok || widthStr.isEmpty()) return;
    int selectedWidth = widthStr.toInt();

    if (image.width() > selectedWidth)
        image = image.scaledToWidth(selectedWidth, Qt::FastTransformation);

    editor->setUpdatesEnabled(false);
    editor->document()->blockSignals(true);
    spellHighlighter->disableSpellChecking();

    QByteArray ba;
    QBuffer buffer(&ba);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    buffer.close();

    QString resourceName = "myimage/" + QFileInfo(imagePath).fileName();
    editor->document()->addResource(QTextDocument::ImageResource, QUrl(resourceName), ba);

    QTextImageFormat imageFormat;
    imageFormat.setName(resourceName);
    imageFormat.setWidth(selectedWidth);
    editor->textCursor().insertImage(imageFormat);

    editor->document()->blockSignals(false);
    editor->setUpdatesEnabled(true);
    editor->document()->markContentsDirty(0, editor->document()->characterCount());
    spellHighlighter->enableSpellChecking();
}

void MainWindow::print() {
    QPrinter printer;
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() != QDialog::Accepted) return;
    printer.setPageSize(QPageSize(pageSizeId));
    printer.setPageMargins(
        QMarginsF(leftMargin / 72.0, topMargin / 72.0,
                  rightMargin / 72.0, bottomMargin / 72.0),
        QPageLayout::Inch);

    spellHighlighter->disableSpellChecking();
    editor->print(&printer);
    spellHighlighter->enableSpellChecking();
}

void MainWindow::pageSetup() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Page Setup"));
    QFormLayout *layout = new QFormLayout(&dialog);

    QComboBox *pageSizeCombo = new QComboBox(&dialog);
    pageSizeCombo->addItem(tr("Letter (8.5 x 11 in)"), QPageSize::Letter);
    pageSizeCombo->addItem(tr("A4 (210 x 297 mm)"), QPageSize::A4);
    pageSizeCombo->setCurrentIndex(pageSizeCombo->findData(pageSizeId));
    pageSizeCombo->setToolTip(tr("Select the page size for printing"));
    layout->addRow(tr("Page Size:"), pageSizeCombo);

    auto makeSpin = [&](double val, const QString &tip) {
        QDoubleSpinBox *s = new QDoubleSpinBox(&dialog);
        s->setRange(0.0, 10.0);
        s->setSingleStep(0.1);
        s->setSuffix(" in");
        s->setToolTip(tip);
        s->setValue(val);
        return s;
    };

    QDoubleSpinBox *leftSpin   = makeSpin(leftMargin   / 72.0, tr("Left margin in inches"));
    QDoubleSpinBox *topSpin    = makeSpin(topMargin    / 72.0, tr("Top margin in inches"));
    QDoubleSpinBox *rightSpin  = makeSpin(rightMargin  / 72.0, tr("Right margin in inches"));
    QDoubleSpinBox *bottomSpin = makeSpin(bottomMargin / 72.0, tr("Bottom margin in inches"));
    layout->addRow(tr("Left Margin:"),   leftSpin);
    layout->addRow(tr("Top Margin:"),    topSpin);
    layout->addRow(tr("Right Margin:"),  rightSpin);
    layout->addRow(tr("Bottom Margin:"), bottomSpin);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);

    if (dialog.exec() == QDialog::Accepted) {
        pageSizeId   = static_cast<QPageSize::PageSizeId>(pageSizeCombo->currentData().toInt());
        leftMargin   = leftSpin->value()   * 72.0;
        topMargin    = topSpin->value()    * 72.0;
        rightMargin  = rightSpin->value()  * 72.0;
        bottomMargin = bottomSpin->value() * 72.0;
        applyPageSetup();
    }
}

void MainWindow::applyPageSetup() {
    editor->setMyViewportMargins(
        qRound(leftMargin), qRound(topMargin),
        qRound(rightMargin), qRound(bottomMargin));
}

void MainWindow::setLightTheme() {
    qApp->setStyleSheet(
        "QMainWindow, QDialog, QMessageBox { background-color: #f5f5f7; color: #1f1f1f; }"
        "QMenuBar { background-color: #f5f5f7; color: #1f1f1f; border-bottom: 1px solid #dcdcdc; }"
        "QMenuBar::item:selected { background-color: #e4e4e7; border-radius: 4px; }"
        "QMenu { background-color: #ffffff; color: #1f1f1f; border: 1px solid #dcdcdc; padding: 4px; }"
        "QMenu::item:selected { background-color: #007acc; color: #ffffff; border-radius: 3px; }"
        "QSplitter::handle { background-color: #e0e0e0; width: 2px; }"

        // Editor
        "QTextEdit {"
        "   background-color: #ffffff;"
        "   color: #1f1f1f;"
        "   border: none;"
        "   selection-background-color: #add6ff;"
        "   selection-color: #000000;"
        "   padding: 12px;"
        "}"

        // Labels e Textos dos Diálogos
        "QLabel { color: #1f1f1f; font-size: 12px; }"
        "TimeBarWidget + QHBoxLayout QLabel { font-family: monospace; font-size: 11px; }"

        // Botões (MainWindow e Caixas de Diálogo)
        "QPushButton {"
        "   background-color: #ffffff;"
        "   color: #1f1f1f;"
        "   border: 1px solid #cccccc;"
        "   border-radius: 4px;"
        "   padding: 5px 14px;"
        "}"
        "QPushButton:hover { background-color: #f0f0f0; border-color: #b0b0b0; }"
        "QPushButton:pressed { background-color: #e5e5e5; }"
        );

    // Atualiza a barra de tempo para cores claras
    if (player) {
        player->setThemeColors(false);
    }
}

void MainWindow::setDarkTheme() {
    qApp->setStyleSheet(
        "QMainWindow, QDialog, QMessageBox { background-color: #1e1e1e; color: #d4d4d4; }"
        "QMenuBar { background-color: #1e1e1e; color: #cccccc; border-bottom: 1px solid #2d2d2d; }"
        "QMenuBar::item:selected { background-color: #333333; border-radius: 4px; }"
        "QMenu { background-color: #252526; color: #cccccc; border: 1px solid #3c3c3c; padding: 4px; }"
        "QMenu::item:selected { background-color: #094771; color: #ffffff; border-radius: 3px; }"
        "QSplitter::handle { background-color: #2d2d2d; width: 2px; }"

        // Editor
        "QTextEdit {"
        "   background-color: #1e1e1e;"
        "   color: #d4d4d4;"
        "   border: none;"
        "   selection-background-color: #264f78;"
        "   selection-color: #ffffff;"
        "   padding: 12px;"
        "}"

        // Labels e Textos dos Diálogos
        "QLabel { color: #d4d4d4; font-size: 12px; }"
        "TimeBarWidget + QHBoxLayout QLabel { font-family: monospace; font-size: 11px; }"

        // Botões (MainWindow e Caixas de Diálogo)
        "QPushButton {"
        "   background-color: #2d2d2d;"
        "   color: #cccccc;"
        "   border: 1px solid #3e3e42;"
        "   border-radius: 4px;"
        "   padding: 5px 14px;"
        "}"
        "QPushButton:hover { background-color: #3e3e42; border-color: #555555; }"
        "QPushButton:pressed { background-color: #1e1e1e; }"
        );

    // Atualiza a barra de tempo para cores escuras
    if (player) {
        player->setThemeColors(true);
    }
}

void MainWindow::applySystemTheme() {
    Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme == Qt::ColorScheme::Dark) {
        setDarkTheme();
    } else {
        setLightTheme();
    }
}

void MainWindow::onColorSchemeChanged(Qt::ColorScheme scheme) {
    if (scheme == Qt::ColorScheme::Dark) {
        setDarkTheme();
    } else {
        setLightTheme();
    }
}

void MainWindow::exitApp() {
    qApp->quit();
}

void MainWindow::updateWindowTitle() {
    QString name = currentProjectPath.isEmpty()
    ? tr("Untitled Project")
    : QFileInfo(currentProjectPath).fileName();

    // Verifica se há alterações pendentes no documento
    bool isDirty = editor && editor->document()->isModified();

    // Se houver modificação, adiciona o asterisco antes do nome
    QString title = QString("%1%2 — OpenScribe")
                        .arg(isDirty ? "*" : "")
                        .arg(name);

    setWindowTitle(title);
    setWindowModified(isDirty); // Sinaliza ao gerenciador de janelas do SO
}

void MainWindow::onDocumentLayoutChanged() {
    // qDebug() << "Document layout changed";
}
