#include "shortcutmanager.h"

const QString ShortcutManager::ACTION_PLAY_PAUSE = "PlayPause";
const QString ShortcutManager::ACTION_INSERT_TIMESTAMP = "InsertTimestamp";
const QString ShortcutManager::ACTION_SEEK_FORWARD = "SeekForward";
const QString ShortcutManager::ACTION_SEEK_BACKWARD = "SeekBackward";

QStringList ShortcutManager::getAllActionKeys() {
    return { ACTION_PLAY_PAUSE, ACTION_INSERT_TIMESTAMP, ACTION_SEEK_FORWARD, ACTION_SEEK_BACKWARD };
}

QString ShortcutManager::getActionLabel(const QString &actionKey) {
    if (actionKey == ACTION_PLAY_PAUSE) return "Play / Pause";
    if (actionKey == ACTION_INSERT_TIMESTAMP) return "Inserir Marca de Tempo";
    if (actionKey == ACTION_SEEK_FORWARD) return "Avançar 5 Segundos";
    if (actionKey == ACTION_SEEK_BACKWARD) return "Voltar 5 Segundos";
    return actionKey;
}

void ShortcutManager::loadShortcuts(QMap<QString, QString> &shortcuts) {
    QSettings settings;
    settings.beginGroup("Shortcuts");
    shortcuts[ACTION_PLAY_PAUSE] = settings.value(ACTION_PLAY_PAUSE, "Tab").toString();
    shortcuts[ACTION_INSERT_TIMESTAMP] = settings.value(ACTION_INSERT_TIMESTAMP, "Ctrl+;").toString();
    shortcuts[ACTION_SEEK_FORWARD] = settings.value(ACTION_SEEK_FORWARD, "Ctrl+Right").toString();
    shortcuts[ACTION_SEEK_BACKWARD] = settings.value(ACTION_SEEK_BACKWARD, "Ctrl+Left").toString();
    settings.endGroup();
}

void ShortcutManager::saveShortcuts(const QMap<QString, QString> &shortcuts) {
    QSettings settings;
    settings.beginGroup("Shortcuts");
    for (auto it = shortcuts.begin(); it != shortcuts.end(); ++it) {
        settings.setValue(it.key(), it.value());
    }
    settings.endGroup();
}

void ShortcutManager::loadSnippets(QList<Snippet> &snippets) {
    snippets.clear();
    QSettings settings;
    settings.beginGroup("Snippets");
    int count = settings.value("Count", 0).toInt();
    for (int i = 0; i < count; ++i) {
        Snippet snip;
        snip.shortcut = settings.value(QString("Snippet_%1_Key").arg(i)).toString();
        snip.text = settings.value(QString("Snippet_%1_Text").arg(i)).toString();
        if (!snip.shortcut.isEmpty()) {
            snippets.append(snip);
        }
    }
    settings.endGroup();
}

void ShortcutManager::saveSnippets(const QList<Snippet> &snippets) {
    QSettings settings;
    settings.remove("Snippets"); // Limpa o grupo antigo antes de reescrever
    settings.beginGroup("Snippets");
    settings.setValue("Count", snippets.size());
    for (int i = 0; i < snippets.size(); ++i) {
        settings.setValue(QString("Snippet_%1_Key").arg(i), snippets[i].shortcut);
        settings.setValue(QString("Snippet_%1_Text").arg(i), snippets[i].text);
    }
    settings.endGroup();
}
