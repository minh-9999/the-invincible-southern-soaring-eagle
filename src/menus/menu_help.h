#ifndef MENU_HELP_H
#define MENU_HELP_H

#include <QLabel>
#include <QMainWindow>
#include <QObject>
#include <QPixmap>
#include <QResizeEvent>

/**
 * @brief Event filter that keeps an image QLabel proportionally scaled when its dialog resizes.
 */
class ResizeHandler : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a ResizeHandler for the given pixmap and label.
     * @param pixmap Original full-resolution image to scale from.
     * @param label Target label displaying the scaled pixmap.
     * @param parent Optional parent QObject for automatic memory management.
     */
    ResizeHandler(const QPixmap& pixmap, QLabel* label, QObject* parent = nullptr)
        : QObject(parent), originalPixmap(pixmap), imageLabel(label)
    {
    }

protected:
    /**
     * @brief Rescales the pixmap on QEvent::Resize events.
     * @param watched Object receiving the event.
     * @param event Event to inspect.
     * @return Result of QObject::eventFilter().
     */
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::Resize && imageLabel)
        {
            auto* resizeEvent = static_cast<QResizeEvent*>(event);
            QSize targetSize = resizeEvent->size() - QSize(40, 100);
            QPixmap scaled =
                originalPixmap.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            imageLabel->setPixmap(scaled);
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QPixmap originalPixmap;
    QLabel* imageLabel = nullptr;
};

/**
 * @brief Manages the Help menu, local documentation launch, and About dialog.
 */
class MenuHelp : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuHelp controller.
     * @param mainWindow Parent main window hosting the menu bar and dialogs.
     */
    explicit MenuHelp(QMainWindow* mainWindow);

    /**
     * @brief Creates the Help menu and appends it to the main window menu bar.
     */
    void helpMenus();

public slots:
    /** @brief Opens the local help.html document or falls back to the project URL. */
    void showHelp();

    /** @brief Displays the modal About dialog with version info and emblem image. */
    void showAbout();

private:
    QMainWindow* m_mainWindow = nullptr;
};

#endif // MENU_HELP_H
