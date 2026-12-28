#pragma once

#include "../xiangqi/MoveNotation.h"
#include <QPainter>
#include <QPlainTextEdit>
#include <QTextBlock>

class QDockWidget;

void applyAuxiliaryDockStyle(QDockWidget* dock);

// Draw separators in viewport coordinates so they follow the dock width.
class AnalysisOutput final : public QPlainTextEdit
{
public:
    explicit AnalysisOutput(QWidget* parent = nullptr) : QPlainTextEdit(parent)
    {
    }

    void appendVariation(const QStringList& chinese, const QStringList& wxf,
                         const QStringList& coordinates, MoveNotation notation)
    {
        const QStringList variants = {chinese.join(QStringLiteral("   ")),
                                      wxf.join(QStringLiteral("   ")),
                                      coordinates.join(QStringLiteral("   "))};
        // Reset character format so the PV line never inherits color/bold from appendHtml().
        QTextCursor cursor(document());
        cursor.movePosition(QTextCursor::End);
        QTextCharFormat plainFormat;
        plainFormat.setForeground(palette().color(QPalette::Text));
        plainFormat.setFontWeight(QFont::Normal);
        cursor.setCharFormat(plainFormat);
        cursor.insertBlock();
        cursor.insertText(variants.value(static_cast<int>(notation)), plainFormat);
        auto* data = new VariationData;
        data->variants = variants;
        document()->lastBlock().setUserData(data);
        setTextCursor(cursor);
    }

    void appendResult(const QStringList& htmlVariants, MoveNotation notation)
    {
        appendHtml(htmlVariants.value(static_cast<int>(notation)));
        auto* data = new VariationData;
        data->variants = htmlVariants;
        data->html = true;
        document()->lastBlock().setUserData(data);
    }

    void setNotation(MoveNotation notation)
    {
        QTextCursor cursor(document());
        for (QTextBlock block = document()->begin(); block.isValid(); block = block.next())
        {
            auto* data = dynamic_cast<VariationData*>(block.userData());
            if (!data)
                continue;
            const QString text = data->variants.value(static_cast<int>(notation));
            if (!data->html && text == block.text())
                continue;
            cursor.setPosition(block.position());
            cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            if (data->html)
                cursor.insertHtml(text);
            else
                cursor.insertText(text);
        }
    }

    void appendSeparator()
    {
        appendPlainText(QString());
        QTextBlock block = document()->lastBlock();
        block.setUserState(SeparatorBlock);
        viewport()->update();
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        QPlainTextEdit::paintEvent(event);
        QPainter painter(viewport());
        painter.setPen(QPen(palette().color(QPalette::Text), 1, Qt::DashLine));
        QTextBlock block = firstVisibleBlock();
        while (block.isValid())
        {
            const QRectF rect = blockBoundingGeometry(block).translated(contentOffset());
            if (rect.top() > event->rect().bottom())
                break;
            if (block.userState() == SeparatorBlock && rect.bottom() >= event->rect().top())
            {
                const qreal margin = document()->documentMargin();
                const qreal y = qRound(rect.center().y());
                painter.drawLine(QPointF(margin, y), QPointF(viewport()->width() - margin, y));
            }
            block = block.next();
        }
    }

private:
    struct VariationData : QTextBlockUserData
    {
        QStringList variants;
        bool html = false;
    };
    static constexpr int SeparatorBlock = 7319;
};
