#ifndef CUSTOMTOOLBAR_2_H
#define CUSTOMTOOLBAR_2_H

#include <QAction>
#include <QToolBar>

#include "CustomToolBar.h"

/**
 * @brief Secondary toolbar hosting connection and book-related actions.
 */
class CustomToolBar_2 : public QToolBar
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the secondary toolbar and reuses spacer helpers from CustomToolBar.
     * @param custom Primary CustomToolBar instance used for layout spacing.
     * @param parent Optional parent widget.
     */
    explicit CustomToolBar_2(CustomToolBar* custom, QWidget* parent = nullptr);

    CustomToolBar* c1 = nullptr; ///< Reference to the primary toolbar for shared helpers.
};

#endif // CUSTOMTOOLBAR_2_H
