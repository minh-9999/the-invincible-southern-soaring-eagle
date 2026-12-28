#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QResizeEvent>

#include "../menus/menu_engine.h"
#include "../menus/menu_settings.h"
#include "../menus/menu_view.h"
#include "../widgets/BackgroundWidget.h"
#include "../xiangqi/ChessBoardWidget.h"

class MenuFile;
class MenuPosition;
class MenuMove;
class MenuHelp;
class LanguageMenu;

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @brief Top-level application window assembling the board, clock, menus, and toolbars.
 *
 * Delegates domain logic to dedicated menu controllers (MenuFile, MenuPosition,
 * MenuMove, MenuEngine, MenuSettings, MenuHelp, and LanguageMenu).
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the main window and initializes all child widgets and controllers.
     * @param parent Optional parent widget.
     */
    explicit MainWindow(QWidget* parent = nullptr);

    /** @brief Destroys the main window and frees the UI object. */
    ~MainWindow() override;

public slots:
    /** @brief Opens a file passed to the application by the operating system. */
    void openAssociatedFile(const QString& fileName);

    /**
     * @brief Forwards a language load request to the LanguageMenu controller.
     * @param langCode Locale code such as "en" or "vi_VN".
     */
    void loadLanguage(const QString& langCode);

protected:
    /**
     * @brief Keeps the clock widget size synchronized when the window is resized.
     * @param event Resize event data.
     */
    void resizeEvent(QResizeEvent* event) override;

private:
    Ui::MainWindow* ui = nullptr;

    ChessBoardWidget* chessBoard = nullptr;
    BackgroundWidget* background = nullptr;
    ClockWidget* clockWidget = nullptr;

    MenuFile* menuFile = nullptr;
    MenuPosition* menuPosition = nullptr;
    MenuMove* menuMove = nullptr;
    MenuEngine* menuEngine = nullptr;
    MenuSettings* menuSettings = nullptr;
    MenuHelp* menuHelp = nullptr;
    LanguageMenu* menuLanguage = nullptr;

    /** @brief Requests the opening ("begin") sound via MenuSettings. */
    void playBeginSound();
};

#endif // MAINWINDOW_H
