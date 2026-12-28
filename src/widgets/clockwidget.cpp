// ClockWidget implementation: compact two-player Xiangqi clock with rounded King icons.
#include "clockwidget.h"

#include <QApplication>
#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVBoxLayout>

namespace
{

QPixmap loadRoundPieceIcon(const QString& resourcePath, int iconSize)
{
    QPixmap src(resourcePath);
    if (src.isNull())
    {
        return QPixmap();
    }

    // Clip to a clean circle to remove square corners from .bmp piece assets
    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    const int d = qMin(img.width(), img.height());
    const int x = (img.width() - d) / 2;
    const int y = (img.height() - d) / 2;
    QImage square = img.copy(x, y, d, d)
                        .scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    QPixmap out(iconSize, iconSize);
    out.fill(Qt::transparent);

    QPainter painter(&out);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    QPainterPath path;
    path.addEllipse(0, 0, iconSize, iconSize);
    painter.setClipPath(path);
    painter.drawImage(0, 0, square);

    return out;
}

} // namespace

ClockWidget::ClockWidget(QWidget* parent) : QWidget(parent), seconds1(0), seconds2(0)
{
    // Use objectName selector + WA_StyledBackground so background/border apply only to
    // the container bar and do not leak onto child QLabels.
    setObjectName("ClockWidget");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#ClockWidget { background-color: #a6a6a6; border: none; } "
                  "#ClockWidget QLabel { background: transparent; border: none; }");

    const int iconSize = 30;

    // --- Player 1 (Black King 將 - Blue text) ---
    QLabel* icon1 = new QLabel(this);
    const QString middleImgDir = QCoreApplication::applicationDirPath() + "/img/middle/";
    QPixmap bkIcon = loadRoundPieceIcon(middleImgDir + "bk.bmp", iconSize);
    if (!bkIcon.isNull())
    {
        icon1->setPixmap(bkIcon);
        icon1->setFixedSize(iconSize, iconSize);
    }
    else
    {
        icon1->setText(QStringLiteral("將"));
        icon1->setStyleSheet("color: #0000ff; font-size: 18px; font-weight: bold;");
    }

    QLabel* title1 = new QLabel(tr("Player1"), this);
    title1->setStyleSheet("color: #0000ff; font-size: 14px;");
    title1->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    QHBoxLayout* header1 = new QHBoxLayout;
    header1->setContentsMargins(0, 0, 0, 0);
    header1->setSpacing(8);
    header1->addWidget(icon1);
    header1->addWidget(title1);
    header1->addStretch();

    labelPlayer1 = new QLabel("00:00:00", this);
    labelPlayer1->setStyleSheet("color: #0000ff; font-size: 24px; font-weight: bold; "
                                "font-family: 'Segoe UI', 'Consolas', sans-serif;");
    labelPlayer1->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QVBoxLayout* vbox1 = new QVBoxLayout;
    vbox1->setContentsMargins(0, 0, 0, 0);
    vbox1->setSpacing(2);
    vbox1->addLayout(header1);
    vbox1->addWidget(labelPlayer1);

    // --- Player 2 (Red King 帥 - Red text) ---
    QLabel* icon2 = new QLabel(this);
    QPixmap rkIcon = loadRoundPieceIcon(middleImgDir + "rk.bmp", iconSize);
    if (!rkIcon.isNull())
    {
        icon2->setPixmap(rkIcon);
        icon2->setFixedSize(iconSize, iconSize);
    }
    else
    {
        icon2->setText(QStringLiteral("帥"));
        icon2->setStyleSheet("color: #ff0000; font-size: 18px; font-weight: bold;");
    }

    QLabel* title2 = new QLabel(tr("Player2"), this);
    title2->setStyleSheet("color: #ff0000; font-size: 14px;");
    title2->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    QHBoxLayout* header2 = new QHBoxLayout;
    header2->setContentsMargins(0, 0, 0, 0);
    header2->setSpacing(8);
    header2->addWidget(icon2);
    header2->addWidget(title2);
    header2->addStretch();

    labelPlayer2 = new QLabel("00:00:00", this);
    labelPlayer2->setStyleSheet("color: #ff0000; font-size: 24px; font-weight: bold; "
                                "font-family: 'Segoe UI', 'Consolas', sans-serif;");
    labelPlayer2->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QVBoxLayout* vbox2 = new QVBoxLayout;
    vbox2->setContentsMargins(0, 0, 0, 0);
    vbox2->setSpacing(2);
    vbox2->addLayout(header2);
    vbox2->addWidget(labelPlayer2);

    // --- Main horizontal bar ---
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 6, 16, 6);
    mainLayout->setSpacing(48);
    mainLayout->addLayout(vbox1);
    mainLayout->addLayout(vbox2);

    // Lock widget to its compact sizeHint so QVBoxLayout never stretches it when the board shrinks.
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Keep the clock at its preferred size when the surrounding window is resized.
    setFixedSize(sizeHint());

    // Each player has a separate timer and update slot.
    timer1 = new QTimer(this);
    timer2 = new QTimer(this);

    connect(timer1, &QTimer::timeout, this, &ClockWidget::updatePlayer1);
    connect(timer2, &QTimer::timeout, this, &ClockWidget::updatePlayer2);
}

void ClockWidget::startTimers()
{
    timer1->start(1000);
    timer2->start(1000);
}

void ClockWidget::stopTimers()
{
    timer1->stop();
    timer2->stop();
}

void ClockWidget::resetTimers()
{
    seconds1 = 0;
    seconds2 = 0;
    labelPlayer1->setText("00:00:00");
    labelPlayer2->setText("00:00:00");
}

void ClockWidget::updatePlayer1()
{
    seconds1++;
    QTime time(0, 0);
    labelPlayer1->setText(time.addSecs(seconds1).toString("hh:mm:ss"));
}

void ClockWidget::updatePlayer2()
{
    seconds2++;
    QTime time(0, 0);
    labelPlayer2->setText(time.addSecs(seconds2).toString("hh:mm:ss"));
}
