#ifndef CLOCKWIDGET_H
#define CLOCKWIDGET_H

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QWidget>

/**
 * @brief Compact two-player Xiangqi clock bar displayed underneath the chessboard.
 *
 * Shows circular King icons (Black 將 / Red 帥) alongside each player's label
 * and elapsed time in hh:mm:ss format.
 */
class ClockWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the ClockWidget with default 00:00:00 displays.
     * @param parent Optional parent widget.
     */
    explicit ClockWidget(QWidget* parent = nullptr);

    /** @brief Starts both player timers (1-second interval). */
    void startTimers();

    /** @brief Stops both player timers. */
    void stopTimers();

    /** @brief Resets both elapsed counters and labels back to 00:00:00. */
    void resetTimers();

private slots:
    /** @brief Increments Player 1's elapsed seconds and refreshes the label. */
    void updatePlayer1();

    /** @brief Increments Player 2's elapsed seconds and refreshes the label. */
    void updatePlayer2();

private:
    QLabel* labelPlayer1;
    QLabel* labelPlayer2;
    QTimer* timer1;
    QTimer* timer2;
    int seconds1;
    int seconds2;
};

#endif // CLOCKWIDGET_H
