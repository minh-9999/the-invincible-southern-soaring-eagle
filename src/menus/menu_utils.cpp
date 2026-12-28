// MenuUtils implementation: shared helper for full-width QMenu separators.
#include "menu_utils.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidgetAction>

void MenuUtils::addFullWidthSeparator(QMenu* menu, int height)
{
    if (!menu)
        return;

    QLabel* separatorLabel = new QLabel(menu);
    separatorLabel->setFixedHeight(height > 0 ? height : 2);
    separatorLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    separatorLabel->setStyleSheet("background-color: #a0a0a0; margin: 0; padding: 0;");

    // QWidgetAction lets the menu host a label with a custom separator height.
    QWidgetAction* separatorAction = new QWidgetAction(menu);
    separatorAction->setDefaultWidget(separatorLabel);
    menu->addAction(separatorAction);
}
