#ifndef SHORTCUTMANAGER_H
#define SHORTCUTMANAGER_H

#include <QString>
#include <QList>
#include <QSettings>

struct Snippet {
    QString shortcut; // Ex: "Ctrl+Ç"
    QString text;     // Ex: "Depoente: "
};

class ShortcutManager {
public:
    // Identificadores das ações estáticas
    static const QString ACTION_PLAY_PAUSE;
    static const QString ACTION_INSERT_TIMESTAMP;
    static const QString ACTION_SEEK_FORWARD;
    static const QString ACTION_SEEK_BACKWARD;

    static QStringList getAllActionKeys();
    static QString getActionLabel(const QString &actionKey);

    static void loadShortcuts(QMap<QString, QString> &shortcuts);
    static void saveShortcuts(const QMap<QString, QString> &shortcuts);

    static void loadSnippets(QList<Snippet> &snippets);
    static void saveSnippets(const QList<Snippet> &snippets);
};

#endif // SHORTCUTMANAGER_H
