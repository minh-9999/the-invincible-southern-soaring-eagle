// MenuHelp implementation: opens local documentation and displays the About dialog.
#include "menu_help.h"

#include <QAction>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QFileInfo>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QUrl>
#include <QVBoxLayout>

MenuHelp::MenuHelp(QMainWindow* mainWindow) : QObject(mainWindow), m_mainWindow(mainWindow)
{
}

void MenuHelp::helpMenus()
{
    QMenu* menuHelp = new QMenu(tr("Help"), m_mainWindow);

    QAction* doc = menuHelp->addAction(QIcon(":/icons/help.png"), tr("Document"));
    doc->setShortcut(QKeySequence("F1"));

    QAction* about = menuHelp->addAction(QIcon(":/icons/about.png"), tr("About..."));

    m_mainWindow->menuBar()->addMenu(menuHelp);

    connect(doc, &QAction::triggered, this, &MenuHelp::showHelp);
    connect(about, &QAction::triggered, this, &MenuHelp::showAbout);
}

void MenuHelp::showHelp()
{
    QString helpPath = QCoreApplication::applicationDirPath() + "/help.html";
    QUrl url = QUrl::fromLocalFile(helpPath);

    // Fall back to the web page if the local help cannot be opened.
    if (!QFileInfo::exists(helpPath) || !QDesktopServices::openUrl(url))
    {
        url.setUrl("https://github.com");
        QDesktopServices::openUrl(url);
    }
}

void MenuHelp::showAbout()
{
    QDialog* aboutDialog = new QDialog(m_mainWindow, Qt::Window | Qt::WindowCloseButtonHint |
                                                         Qt::WindowMinMaxButtonsHint);
    aboutDialog->setWindowTitle(tr("About"));
    aboutDialog->resize(800, 600);
    // Delete dialog automatically when closed and parent ResizeHandler to avoid memory leaks.
    aboutDialog->setAttribute(Qt::WA_DeleteOnClose, true);

    QVBoxLayout* layout = new QVBoxLayout(aboutDialog);

    QLabel* versionLabel = new QLabel(tr("Version: 1.0.0"), aboutDialog);
    layout->addWidget(versionLabel);

    QPixmap pixmap(QCoreApplication::applicationDirPath() + "/resources/eagle.jpg");
    if (pixmap.isNull())
    {
        QLabel* errorLabel = new QLabel(tr("Unable to load image."), aboutDialog);
        layout->addWidget(errorLabel);
    }
    else
    {
        QLabel* imageLabel = new QLabel(aboutDialog);
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setScaledContents(true);
        imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        layout->addWidget(imageLabel, 1);

        QSize initialSize = aboutDialog->size() - QSize(40, 100);
        imageLabel->setPixmap(
            pixmap.scaled(initialSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));

        ResizeHandler* handler = new ResizeHandler(pixmap, imageLabel, aboutDialog);
        aboutDialog->installEventFilter(handler);
    }

    aboutDialog->exec();
}
