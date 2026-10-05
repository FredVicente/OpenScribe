#include "settingsdialog.h"
#include <QEvent>
#include <QKeyEvent>

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Configurações de Atalhos e Snippets"));
    resize(550, 420);

    setupUI();
    loadData();
}

void SettingsDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    tabWidget = new QTabWidget(this);

    // ------------------- ABA 1: SHORTCUTS -------------------
    QWidget *shortcutsTab = new QWidget(this);
    QVBoxLayout *shortcutsLayout = new QVBoxLayout(shortcutsTab);

    shortcutsTable = new QTableWidget(0, 2, this);
    shortcutsTable->setHorizontalHeaderLabels({ tr("Ação"), tr("Atalho") });
    shortcutsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    shortcutsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    shortcutsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *shortcutInputLayout = new QHBoxLayout();
    actionCombo = new QComboBox(this);
    shortcutKeyEdit = new QKeySequenceEdit(this);
    addShortcutBtn = new QPushButton(tr("Adicionar"), this);
    removeShortcutBtn = new QPushButton(tr("Remover"), this);

    shortcutInputLayout->addWidget(actionCombo, 2);
    shortcutInputLayout->addWidget(shortcutKeyEdit, 1);
    shortcutInputLayout->addWidget(addShortcutBtn);
    shortcutInputLayout->addWidget(removeShortcutBtn);

    shortcutsLayout->addWidget(shortcutsTable);
    shortcutsLayout->addLayout(shortcutInputLayout);
    tabWidget->addTab(shortcutsTab, tr("Shortcuts"));

    // ------------------- ABA 2: SNIPPETS -------------------
    QWidget *snippetsTab = new QWidget(this);
    QVBoxLayout *snippetsLayout = new QVBoxLayout(snippetsTab);

    snippetsTable = new QTableWidget(0, 2, this);
    snippetsTable->setHorizontalHeaderLabels({ tr("Texto"), tr("Atalho") });
    snippetsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    snippetsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    snippetsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *snippetInputLayout = new QHBoxLayout();
    snippetTextEdit = new QLineEdit(this);
    snippetTextEdit->setPlaceholderText(tr("Ex: Depoente: "));
    snippetKeyEdit = new QKeySequenceEdit(this);
    addSnippetBtn = new QPushButton(tr("Adicionar"), this);
    removeSnippetBtn = new QPushButton(tr("Remover"), this);

    snippetInputLayout->addWidget(snippetTextEdit, 2);
    snippetInputLayout->addWidget(snippetKeyEdit, 1);
    snippetInputLayout->addWidget(addSnippetBtn);
    snippetInputLayout->addWidget(removeSnippetBtn);

    snippetsLayout->addWidget(snippetsTable);
    snippetsLayout->addLayout(snippetInputLayout);
    tabWidget->addTab(snippetsTab, tr("Snippets"));

    mainLayout->addWidget(tabWidget);

    // Filtros para "Tab"
    shortcutKeyEdit->installEventFilter(this);
    snippetKeyEdit->installEventFilter(this);

    // Botões Inferiores (OK / Cancelar)
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *saveBtn = new QPushButton(tr("Salvar"), this);
    QPushButton *cancelBtn = new QPushButton(tr("Cancelar"), this);
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    btnLayout->addWidget(cancelBtn);
    mainLayout->addLayout(btnLayout);

    // Conexões
    connect(addShortcutBtn, &QPushButton::clicked, this, &SettingsDialog::addShortcut);
    connect(removeShortcutBtn, &QPushButton::clicked, this, &SettingsDialog::removeShortcut);
    connect(addSnippetBtn, &QPushButton::clicked, this, &SettingsDialog::addSnippet);
    connect(removeSnippetBtn, &QPushButton::clicked, this, &SettingsDialog::removeSnippet);
    connect(saveBtn, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void SettingsDialog::loadData() {
    ShortcutManager::loadShortcuts(currentShortcuts);
    ShortcutManager::loadSnippets(currentSnippets);

    // Preenche Tabela de Shortcuts
    shortcutsTable->setRowCount(0);
    for (auto it = currentShortcuts.begin(); it != currentShortcuts.end(); ++it) {
        int row = shortcutsTable->rowCount();
        shortcutsTable->insertRow(row);
        shortcutsTable->setItem(row, 0, new QTableWidgetItem(ShortcutManager::getActionLabel(it.key())));
        shortcutsTable->setItem(row, 1, new QTableWidgetItem(it.value()));
        shortcutsTable->item(row, 0)->setData(Qt::UserRole, it.key()); // Guarda a chave da ação
    }

    // Preenche Tabela de Snippets
    snippetsTable->setRowCount(0);
    for (const Snippet &snip : currentSnippets) {
        int row = snippetsTable->rowCount();
        snippetsTable->insertRow(row);
        snippetsTable->setItem(row, 0, new QTableWidgetItem(snip.text));
        snippetsTable->setItem(row, 1, new QTableWidgetItem(snip.shortcut));
    }

    refreshActionComboBox();
}

void SettingsDialog::refreshActionComboBox() {
    actionCombo->clear();
    QStringList allActions = ShortcutManager::getAllActionKeys();

    for (const QString &actionKey : allActions) {
        if (!currentShortcuts.contains(actionKey)) {
            actionCombo->addItem(ShortcutManager::getActionLabel(actionKey), actionKey);
        }
    }

    bool hasAvailableActions = actionCombo->count() > 0;
    actionCombo->setEnabled(hasAvailableActions);
    shortcutKeyEdit->setEnabled(hasAvailableActions);
    addShortcutBtn->setEnabled(hasAvailableActions);
}

void SettingsDialog::addShortcut() {
    if (actionCombo->count() == 0) return;

    QString actionKey = actionCombo->currentData().toString();
    QString keySeq = shortcutKeyEdit->keySequence().toString();

    if (keySeq.isEmpty()) {
        QMessageBox::warning(this, tr("Aviso"), tr("Por favor, digite um atalho válido."));
        return;
    }

    currentShortcuts[actionKey] = keySeq;

    int row = shortcutsTable->rowCount();
    shortcutsTable->insertRow(row);
    shortcutsTable->setItem(row, 0, new QTableWidgetItem(ShortcutManager::getActionLabel(actionKey)));
    shortcutsTable->setItem(row, 1, new QTableWidgetItem(keySeq));
    shortcutsTable->item(row, 0)->setData(Qt::UserRole, actionKey);

    shortcutKeyEdit->clear();
    refreshActionComboBox();
}

void SettingsDialog::removeShortcut() {
    int currentRow = shortcutsTable->currentRow();
    if (currentRow < 0) return;

    QString actionKey = shortcutsTable->item(currentRow, 0)->data(Qt::UserRole).toString();
    currentShortcuts.remove(actionKey);
    shortcutsTable->removeRow(currentRow);

    refreshActionComboBox();
}

void SettingsDialog::addSnippet() {
    QString text = snippetTextEdit->text();
    QString keySeq = snippetKeyEdit->keySequence().toString();

    if (text.isEmpty() || keySeq.isEmpty()) {
        QMessageBox::warning(this, tr("Aviso"), tr("Informe o texto e a combinação de teclas do snippet."));
        return;
    }

    Snippet snip{ keySeq, text };
    currentSnippets.append(snip);

    int row = snippetsTable->rowCount();
    snippetsTable->insertRow(row);
    snippetsTable->setItem(row, 0, new QTableWidgetItem(text));
    snippetsTable->setItem(row, 1, new QTableWidgetItem(keySeq));

    snippetTextEdit->clear();
    snippetKeyEdit->clear();
}

void SettingsDialog::removeSnippet() {
    int currentRow = snippetsTable->currentRow();
    if (currentRow < 0) return;

    currentSnippets.removeAt(currentRow);
    snippetsTable->removeRow(currentRow);
}

void SettingsDialog::onSaveClicked() {
    ShortcutManager::saveShortcuts(currentShortcuts);
    ShortcutManager::saveSnippets(currentSnippets);
    emit settingsSaved();
    accept();
}

bool SettingsDialog::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

        // Se a tecla pressionada for Tab ou Backtab (Shift+Tab)
        if (keyEvent->key() == Qt::Key_Tab || keyEvent->key() == Qt::Key_Backtab) {
            QKeySequenceEdit *keyEdit = qobject_cast<QKeySequenceEdit*>(watched);
            if (keyEdit) {
                // Registra a combinação de teclas manualmente
                QKeySequence seq(keyEvent->modifiers() | keyEvent->key());
                keyEdit->setKeySequence(seq);
                return true; // Impede que o Qt mude o foco para o próximo widget
            }
        }
    }
    return QDialog::eventFilter(watched, event);
}
