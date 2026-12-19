#ifndef MENU_LANGUAGE_H
#define MENU_LANGUAGE_H

#include <QMainWindow>
#include <QMenu>
#include <QObject>
#include <QTranslator>

/**
 * @brief Manages the Language menu and runtime QTranslator switching.
 *
 * Persists the selected locale code using QSettings.
 */
class LanguageMenu : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a LanguageMenu and loads the saved language preference.
     * @param parent Optional parent widget.
     */
    explicit LanguageMenu(QWidget* parent = nullptr);

    /**
     * @brief Creates the Language menu and appends it to the main window menu bar.
     * @param window Main window whose menu bar receives the Language menu.
     */
    void languageMenus(QMainWindow* window);

    /**
     * @brief Returns the currently selected language code (e.g. "en", "vi").
     */
    QString currentLanguageCode() const;

signals:
    /**
     * @brief Emitted when the user selects a different language from the menu.
     * @param langCode Selected locale code.
     */
    void languageChanged(const QString& langCode);

public slots:
    /**
     * @brief Loads and installs the Qt translation file (.qm) for the given locale.
     * @param langCode Locale code such as "vi_VN" or "en".
     */
    void loadLanguage(const QString& langCode);

private slots:
    /** @brief Handles selection changes from the exclusive language action group. */
    void changeLanguage();

private:
    /**
     * @brief Adds a checkable language option to the given menu.
     * @param menu Target Language menu.
     * @param name Display label shown to the user.
     * @param code Locale code stored in action data.
     * @param checked Whether this option is initially checked.
     */
    void addLanguageOption(QMenu* menu, const QString& name, const QString& code, bool checked);

    QString currentLangCode;
    QActionGroup* group = nullptr;
    QTranslator translator;
};

#endif // MENU_LANGUAGE_H
