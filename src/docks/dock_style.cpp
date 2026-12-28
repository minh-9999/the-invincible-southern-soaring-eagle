#include "dock_style.h"
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QToolButton>

namespace
{
class DockTitleBar final : public QWidget
{
public:
    explicit DockTitleBar(QWidget* parent = nullptr) : QWidget(parent)
    {
    }

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        event->ignore();
    }
    void mouseMoveEvent(QMouseEvent* event) override
    {
        event->ignore();
    }
    void mouseReleaseEvent(QMouseEvent* event) override
    {
        event->ignore();
    }
    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        event->ignore();
    }
};

} // namespace

void applyAuxiliaryDockStyle(QDockWidget* dock)
{
    if (!dock)
        return;
    dock->setStyleSheet(R"(
        QDockWidget {
            background: #f1f1f1;
            border: 1px solid #8796a8;
        }
        QDockWidget::title {
            background: #b2c4da;
            color: #24384f;
            padding: 5px 9px;
            border-bottom: 1px solid #899bad;
            font-weight: 600;
        }
        QTableWidget, QPlainTextEdit, QTreeWidget {
            background: #ffffff;
            color: #171717;
            gridline-color: #dedede;
            border: 1px solid #aeb5bc;
            selection-background-color: #d2d2d2;
            selection-color: #111111;
        }
        QHeaderView::section {
            background: #f6f6f6;
            color: #1d1d1d;
            border: 1px solid #d5d5d5;
            padding: 5px 7px;
            font-weight: 600;
        }
        QLabel { color: #242424; }
    )");

    // Keep a blue-gray title bar on floating docks too. Ignore unhandled mouse
    // events so QDockWidget receives the drag/double-click gestures and can
    // show QMainWindow's standard dock and tab-merge indicators.
    auto* titleBar = new DockTitleBar(dock);
    titleBar->setObjectName(QStringLiteral("auxiliaryDockTitleBar"));
    titleBar->setStyleSheet(QStringLiteral(
        "QWidget#auxiliaryDockTitleBar { background:#b2c4da; border-bottom:1px solid #899bad; }"
        "QLabel { color:#24384f; padding:5px 9px; font-weight:600; }"
        "QToolButton { color:#41566d; background:transparent; border:0; padding:3px 8px; }"
        "QToolButton:hover { background:#d5dfeb; }"));
    auto* titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);
    auto* title = new QLabel(dock->windowTitle(), titleBar);
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleLayout->addWidget(title, 1);
    auto* closeButton = new QToolButton(titleBar);
    closeButton->setText(QStringLiteral("×"));
    closeButton->setToolTip(QObject::tr("Close"));
    closeButton->setAutoRaise(true);
    titleLayout->addWidget(closeButton);
    QObject::connect(closeButton, &QToolButton::clicked, dock, &QDockWidget::close);
    dock->setTitleBarWidget(titleBar);
}
