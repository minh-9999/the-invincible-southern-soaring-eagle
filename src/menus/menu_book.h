#ifndef MENU_BOOK_H
#define MENU_BOOK_H

#include <QMainWindow>
#include <QObject>

/**
 * @brief Manages the Opening Book menu and its configuration actions.
 */
class MenuBook : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuBook controller.
     * @param parent Optional parent QObject.
     */
    explicit MenuBook(QObject* parent = nullptr);

    /**
     * @brief Creates the Book menu and appends it to the main window menu bar.
     * @param window Main window receiving the menu.
     */
    void bookMenus(QMainWindow* window);

signals:
    /** @brief Emitted whenever Enable OpenBook is toggled. */
    void bookEnabledChanged(bool enabled);

private:
    bool bookEnabled = true; ///< Whether book lookup is enabled.

private slots:
    /** @brief Opens the book settings dialog. */
    void onBookSettings();

    /** @brief Triggers adding the current game's moves to the book. */
    void onAddMovesToBook();

    /**
     * @brief Toggles book usage on or off.
     * @param enabled True to enable the book, false to disable it.
     */
    void onEnableBookToggled(bool enabled);
};

#endif // MENU_BOOK_H
