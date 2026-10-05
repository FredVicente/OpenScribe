#ifndef EDITOR_H
#define EDITOR_H

#include <QTextEdit>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMimeData>
#include <QRegularExpression>
#include <QUrl>
#include <QSyntaxHighlighter>
#include "spellchecker.h"
#include "shortcutmanager.h"

// Realçador de sintaxe para pintar os timestamps [HH:MM:SS.sss]
class TimestampHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit TimestampHighlighter(QTextDocument *parent = nullptr)
        : QSyntaxHighlighter(parent) {
        // Formato visual: Texto azul e sublinhado
        format.setForeground(QColor("#0066cc"));
        format.setFontUnderline(true);
        format.setFontWeight(QFont::Bold);
    }

protected:
    void highlightBlock(const QString &text) override {
        static QRegularExpression regex(R"(\[(\d{2}):(\d{2}):(\d{2})\.(\d{3})\])");
        QRegularExpressionMatchIterator it = regex.globalMatch(text);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), format);
        }
    }

private:
    QTextCharFormat format;
};

class Editor : public QTextEdit {
    Q_OBJECT
public:
    explicit Editor(QWidget *parent = nullptr);
    void setMyViewportMargins(int left, int top, int right, int bottom);
    void setSpellHighlighter(SpellHighlighter *highlighter) { spellHighlighter = highlighter; }

    // Método público para inserir o timestamp na posição do cursor
    void insertTimestamp(qint64 positionMs);
public slots:
    void reloadSettings();
signals:
    void timestampClicked(qint64 positionMs);
    void playPauseRequested();
    void seekForwardRequested();
    void seekBackwardRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void insertFromMimeData(const QMimeData *source) override;

private:
    SpellHighlighter *spellHighlighter = nullptr;
    TimestampHighlighter *timestampHighlighter = nullptr;

    QRegularExpression timestampRegex{R"(\[(\d{2}):(\d{2}):(\d{2})\.(\d{3})\])"};
    bool parseTimestamp(const QString &text, qint64 &outMs);

    bool m_clickedOnTimestamp = false;
    QMap<QString, QString> m_shortcuts;
    QList<Snippet> m_snippets;
};

#endif // EDITOR_H
