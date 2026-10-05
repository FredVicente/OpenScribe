#include "editor.h"
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextImageFormat>
#include <QTextDocument>
#include <QImageReader>
#include <QBuffer>
#include <QUuid>
#include <QInputDialog>
#include <QMenu>
#include <QAction>
#include <QElapsedTimer>
#include <QDebug>

Editor::Editor(QWidget *parent) : QTextEdit(parent) {
    setAcceptRichText(true);
    setAutoFormatting(QTextEdit::AutoNone);
}

// Timestamp (old for test if some bug happen)
// void Editor::mouseMoveEvent(QMouseEvent *event) {
//     QTextCursor cursor = cursorForPosition(event->pos());
//     QTextBlock block = cursor.block();
//     QString blockText = block.text();
//     int cursorInBlockPos = cursor.position() - block.position();

//     bool hoverOnTimestamp = false;

//     QRegularExpressionMatchIterator it = timestampRegex.globalMatch(blockText);
//     while (it.hasNext()) {
//         QRegularExpressionMatch match = it.next();
//         if (cursorInBlockPos >= match.capturedStart() && cursorInBlockPos <= match.capturedEnd()) {
//             hoverOnTimestamp = true;
//             break;
//         }
//     }

//     if (hoverOnTimestamp) {
//         viewport()->setCursor(Qt::PointingHandCursor);
//     } else {
//         viewport()->setCursor(Qt::IBeamCursor);
//     }

//     QTextEdit::mouseMoveEvent(event);
// }

void Editor::mouseMoveEvent(QMouseEvent *event) {
    QTextCursor cursor = cursorForPosition(event->pos());
    QTextBlock block = cursor.block();
    QString blockText = block.text();

    bool hoverOnTimestamp = false;

    // 1. Verificação rápida: se o bloco não tem colchetes, pula o regex
    if (blockText.contains('[')) {
        int cursorInBlockPos = cursor.position() - block.position();

        // 2. Extrai apenas uma fatia curta de texto ao redor do cursor (~30 caracteres)
        int startPos = qMax(0, cursorInBlockPos - 15);
        int length = qMin(blockText.length() - startPos, 30);
        QString textSlice = blockText.mid(startPos, length);

        QRegularExpressionMatch match = timestampRegex.match(textSlice);
        if (match.hasMatch()) {
            int matchStartInBlock = startPos + match.capturedStart();
            int matchEndInBlock = startPos + match.capturedEnd();

            if (cursorInBlockPos >= matchStartInBlock && cursorInBlockPos <= matchEndInBlock) {
                hoverOnTimestamp = true;
            }
        }
    }

    // 3. Só altera o cursor no SO se o estado realmente mudou
    Qt::CursorShape targetShape = hoverOnTimestamp ? Qt::PointingHandCursor : Qt::IBeamCursor;
    if (viewport()->cursor().shape() != targetShape) {
        viewport()->setCursor(targetShape);
    }

    QTextEdit::mouseMoveEvent(event);
}

// Intercepta o PRESSIONAR do mouse para evitar que o QTextEdit mude o cursor de texto
void Editor::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        QTextCursor cursorAtClick = cursorForPosition(event->pos());
        QTextBlock block = cursorAtClick.block();
        QString blockText = block.text();
        int cursorInBlockPos = cursorAtClick.position() - block.position();

        QRegularExpressionMatchIterator it = timestampRegex.globalMatch(blockText);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            if (cursorInBlockPos >= match.capturedStart() && cursorInBlockPos <= match.capturedEnd()) {
                // Marca que o clique atual foi em um timestamp
                m_clickedOnTimestamp = true;

                // Aceita o evento SEM chamar QTextEdit::mousePressEvent,
                // impedindo que o Qt reposicione o cursor de edição!
                event->accept();
                return;
            }
        }
    }

    m_clickedOnTimestamp = false;
    QTextEdit::mousePressEvent(event);
}

// Intercepta o SOLTAR do mouse para emitir o sinal de seek do vídeo
void Editor::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_clickedOnTimestamp) {
        m_clickedOnTimestamp = false;

        QTextCursor cursorAtClick = cursorForPosition(event->pos());
        QTextBlock block = cursorAtClick.block();
        QString blockText = block.text();
        int cursorInBlockPos = cursorAtClick.position() - block.position();

        QRegularExpressionMatchIterator it = timestampRegex.globalMatch(blockText);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            if (cursorInBlockPos >= match.capturedStart() && cursorInBlockPos <= match.capturedEnd()) {
                qint64 positionMs = 0;
                if (parseTimestamp(match.captured(0), positionMs)) {
                    emit timestampClicked(positionMs);
                    event->accept();
                    return;
                }
            }
        }
    }

    m_clickedOnTimestamp = false;
    QTextEdit::mouseReleaseEvent(event);
}

// Converte a string [HH:MM:SS.sss] em milissegundos
bool Editor::parseTimestamp(const QString &text, qint64 &outMs) {
    QRegularExpressionMatch match = timestampRegex.match(text);
    if (!match.hasMatch()) return false;

    int hours   = match.captured(1).toInt();
    int minutes = match.captured(2).toInt();
    int seconds = match.captured(3).toInt();
    int ms      = match.captured(4).toInt();

    outMs = ((hours * 3600) + (minutes * 60) + seconds) * 1000 + ms;
    return true;
}

// Formata os milissegundos e insere o texto no cursor atual
void Editor::insertTimestamp(qint64 positionMs) {
    int totalSeconds = positionMs / 1000;
    int ms = positionMs % 1000;
    int seconds = totalSeconds % 60;
    int minutes = (totalSeconds / 60) % 60;
    int hours = totalSeconds / 3600;

    QString timeStr = QString("[%1:%2:%3.%4]")
                          .arg(hours, 2, 10, QChar('0'))
                          .arg(minutes, 2, 10, QChar('0'))
                          .arg(seconds, 2, 10, QChar('0'))
                          .arg(ms, 3, 10, QChar('0'));

    textCursor().insertText(timeStr + " ");
}

void Editor::setMyViewportMargins(int left, int top, int right, int bottom) {
    setViewportMargins(left, top, right, bottom);
}

void Editor::paintEvent(QPaintEvent *event) {
    QElapsedTimer timer;
    timer.start();
    QTextEdit::paintEvent(event);
    // qDebug() << "paintEvent took:" << timer.elapsed() << "ms";
}

bool Editor::viewportEvent(QEvent *event) {
    if (event->type() == QEvent::UpdateRequest) {
        // qDebug() << "Viewport update requested";
    }
    return QTextEdit::viewportEvent(event);
}

void Editor::keyPressEvent(QKeyEvent *event) {
    // Converte o evento de tecla atual para uma sequência no formato de texto (ex: "Ctrl+C", "Tab")
    QKeySequence keySeq(event->modifiers() | event->key());
    QString currentKeyString = keySeq.toString(QKeySequence::PortableText);

    // Trata Play/Pause
    if (m_shortcuts.contains(ShortcutManager::ACTION_PLAY_PAUSE)) {
        if (currentKeyString == m_shortcuts.value(ShortcutManager::ACTION_PLAY_PAUSE)) {
            emit playPauseRequested();
            event->accept();
            return;
        }
    }

    // Trata Avançar 5s
    if (m_shortcuts.contains(ShortcutManager::ACTION_SEEK_FORWARD)) {
        if (currentKeyString == m_shortcuts.value(ShortcutManager::ACTION_SEEK_FORWARD)) {
            emit seekForwardRequested();
            event->accept();
            return;
        }
    }

    // Trata Voltar 5s
    if (m_shortcuts.contains(ShortcutManager::ACTION_SEEK_BACKWARD)) {
        if (currentKeyString == m_shortcuts.value(ShortcutManager::ACTION_SEEK_BACKWARD)) {
            emit seekBackwardRequested();
            event->accept();
            return;
        }
    }

    // 3. Trata Snippets Dinâmicos (Atalhos por combinação de teclas)
    for (const Snippet &snip : m_snippets) {
        if (!snip.shortcut.isEmpty() && currentKeyString == snip.shortcut) {
            textCursor().insertText(snip.text);
            event->accept();
            return;
        }
    }

    // -------------------------------------------------------------
    // Atalhos fixos de navegação mantidos
    // -------------------------------------------------------------
    if ((event->modifiers() == (Qt::AltModifier | Qt::ShiftModifier)) && event->key() == Qt::Key_Left) {
        moveCursor(QTextCursor::StartOfLine, QTextCursor::KeepAnchor);
        event->accept();
        return;
    }

    if ((event->modifiers() == (Qt::AltModifier | Qt::ShiftModifier)) && event->key() == Qt::Key_Right) {
        moveCursor(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
        event->accept();
        return;
    }

    if ((event->modifiers() & Qt::AltModifier) && event->key() == Qt::Key_Left) {
        moveCursor(QTextCursor::StartOfLine);
        event->accept();
        return;
    }

    if ((event->modifiers() & Qt::AltModifier) && event->key() == Qt::Key_Right) {
        moveCursor(QTextCursor::EndOfLine);
        event->accept();
        return;
    }

    // -------------------------------------------------------------
    // Trata Enter/Return para novos parágrafos
    // -------------------------------------------------------------
    const bool isReturn = (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter);

    if (isReturn && !(event->modifiers() & Qt::ShiftModifier)) {
        QTextCursor cursor = textCursor();
        cursor.beginEditBlock();

        QTextBlockFormat blockFmt = cursor.blockFormat();
        blockFmt.setTopMargin(0);
        blockFmt.setBottomMargin(0);

        QTextCharFormat charFmt = cursor.charFormat();
        charFmt.setUnderlineStyle(QTextCharFormat::NoUnderline);

        cursor.insertBlock(blockFmt, charFmt);
        cursor.endEditBlock();

        setTextCursor(cursor);
        ensureCursorVisible();
        event->accept();
        return;
    }

    QTextEdit::keyPressEvent(event);

    if (event->key() == Qt::Key_Space) {
        QTextBlock block = textCursor().block();
        if (block.isValid()) {
            SpellHighlighter *highlighter = qobject_cast<SpellHighlighter*>(document()->findChild<QSyntaxHighlighter*>());
            if (highlighter) {
                highlighter->rehighlightBlock(block);
            }
        }
    }
}

void Editor::contextMenuEvent(QContextMenuEvent *event) {
    // Figure out which word was right-clicked
    QTextCursor cursor = cursorForPosition(event->pos());
    cursor.select(QTextCursor::WordUnderCursor);
    const QString word = cursor.selectedText();

    // Start from Qt's normal menu (cut/copy/paste/etc.)
    QMenu *menu = createStandardContextMenu(event->pos());

    // If that word is currently flagged as misspelled, prepend spell options
    if (spellHighlighter && !word.isEmpty() && spellHighlighter->checkMisspelled(word)) {
        QAction *firstAction = menu->actions().isEmpty() ? nullptr : menu->actions().first();

        QAction *ignoreAct = new QAction(tr("Ignore \"%1\"").arg(word), menu);
        connect(ignoreAct, &QAction::triggered, this, [this, word]() {
            spellHighlighter->ignoreWord(word);
        });

        QAction *addAct = new QAction(tr("Add \"%1\" to Dictionary").arg(word), menu);
        connect(addAct, &QAction::triggered, this, [this, word]() {
            spellHighlighter->addWordToDictionary(word);
        });

        menu->insertAction(firstAction, ignoreAct);
        menu->insertAction(firstAction, addAct);
        menu->insertSeparator(firstAction);
    }

    menu->exec(event->globalPos());
    delete menu;
}

bool Editor::canInsertFromMimeData(const QMimeData *source) const {
    // Accept images in addition to whatever QTextEdit normally accepts
    return source->hasImage() || QTextEdit::canInsertFromMimeData(source);
}

void Editor::insertFromMimeData(const QMimeData *source) {
    // QTextEdit's default implementation ignores clipboard image data, which
    // is why pasting a copied picture did nothing. Handle it here.
    if (source->hasImage()) {
        QImage image = qvariant_cast<QImage>(source->imageData());
        if (image.isNull()) {
            QTextEdit::insertFromMimeData(source);
            return;
        }

        // Ask how wide the image should appear, matching the prompt shown by
        // Insert ▸ Image. Cancelling the dialog cancels the paste.
        QStringList options;
        options << "200" << "300" << "400" << "500" << "600";
        bool ok;
        QString widthStr = QInputDialog::getItem(
            this, tr("Select Image Width"), tr("Width (px):"), options, 2, false, &ok);
        if (!ok || widthStr.isEmpty())
            return;
        int selectedWidth = widthStr.toInt();

        // Downscale the stored pixels if they're wider than the chosen width,
        // same as insertImage() does, so the saved file doesn't carry huge
        // screenshot-sized data for a small displayed image.
        if (image.width() > selectedWidth)
            image = image.scaledToWidth(selectedWidth, Qt::SmoothTransformation);

        // Encode as PNG bytes — same storage form used by Insert Image /
        // Insert Drawing, so saveToFile() can embed it as a data URI.
        QByteArray ba;
        QBuffer buffer(&ba);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "PNG");
        buffer.close();

        // The "myimage/" prefix matters: the save routine's regex looks for
        // it when embedding images into the saved HTML.
        QString resourceName =
            "myimage/pasted_" +
            QUuid::createUuid().toString(QUuid::Id128).left(8) + ".png";
        document()->addResource(QTextDocument::ImageResource,
                                QUrl(resourceName), ba);

        QTextImageFormat imageFormat;
        imageFormat.setName(resourceName);
        imageFormat.setWidth(selectedWidth);

        textCursor().insertImage(imageFormat);
        ensureCursorVisible();
        return;
    }

    QTextEdit::insertFromMimeData(source);
}

void Editor::reloadSettings() {
    m_shortcuts.clear();
    m_snippets.clear();

    // Carrega através do ShortcutManager
    ShortcutManager::loadShortcuts(m_shortcuts);
    ShortcutManager::loadSnippets(m_snippets);
}
