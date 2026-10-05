#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QMenuBar>
#include <QMenu>
#include <QContextMenuEvent>
#include <QMimeData>
#include <QToolBar>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextCursor>
#include <QTextImageFormat>
#include <QTextDocument>
#include <QUrl>
#include <QDebug>
#include <QInputDialog>
#include <QPrinter>
#include <QPrintDialog>
#include <QDialog>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QTextFrame>
#include <QPageSize>
#include <QComboBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QRegularExpression>
#include <QUuid>
#include "spellchecker.h"
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QSplitter>
#include <QShortcut>
#include <QStyleHints>
#include "editor.h"
#include "videoplayer.h"
#include "settingsdialog.h"
#include "shortcutmanager.h"

// Subclass QTextEdit to expose viewport margins, log paint/update events, and handle key presses

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void loadShortcutsAndSnippets();
    // File menu
    void newProject();
    void openProject();
    void saveProject();
    void saveProjectAs();
    void openMediaFile();
    void exitApp();

    void exportToDocx();
    void exportToPdf();

    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void bold();
    void italic();
    void underline();

    void insertImage();
    void print();
    void pageSetup();

    void setLightTheme();
    void setDarkTheme();

    void onDocumentLayoutChanged();
    void insertVideoTimestamp();

    void applySystemTheme();
    void onColorSchemeChanged(Qt::ColorScheme scheme);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    Editor *editor;
    VideoPlayer *player = nullptr;
    SpellHighlighter *spellHighlighter;

    QString currentProjectPath;
    QString currentMediaFilePath;

    // Page and margin settings (in points; 1 inch = 72 points)
    QPageSize::PageSizeId pageSizeId = QPageSize::Letter;
    double leftMargin = 72.0;
    double topMargin = 72.0;
    double rightMargin = 72.0;
    double bottomMargin = 72.0;

    void saveToFile(const QString &filePath);
    void applyPageSetup();
    bool maybeSave();
    void updateWindowTitle();

    QShortcut *timestampShortcut = nullptr;
};

#endif // MAINWINDOW_H
