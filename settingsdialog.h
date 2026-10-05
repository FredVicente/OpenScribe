#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QTabWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QKeySequenceEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include "shortcutmanager.h"

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    void settingsSaved();

private slots:
    void addShortcut();
    void removeShortcut();
    void addSnippet();
    void removeSnippet();
    void onSaveClicked();

private:
    void setupUI();
    void loadData();
    void refreshActionComboBox();

    QTabWidget *tabWidget;

    // Aba Shortcuts
    QTableWidget *shortcutsTable;
    QComboBox *actionCombo;
    QKeySequenceEdit *shortcutKeyEdit;
    QPushButton *addShortcutBtn;
    QPushButton *removeShortcutBtn;

    // Aba Snippets
    QTableWidget *snippetsTable;
    QLineEdit *snippetTextEdit;
    QKeySequenceEdit *snippetKeyEdit;
    QPushButton *addSnippetBtn;
    QPushButton *removeSnippetBtn;

    QMap<QString, QString> currentShortcuts;
    QList<Snippet> currentSnippets;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // SETTINGSDIALOG_H
