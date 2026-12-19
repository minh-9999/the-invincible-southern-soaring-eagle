#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "move_data.h"
#include <QVector>

/**
 * @brief Stores the move history of a game and tracks the current replay index.
 */
class GameState
{
public:
    /** @brief Clears all recorded moves and resets the current index to zero. */
    void reset();

    /**
     * @brief Jumps to the specified move index within the valid range.
     * @param index Target move index (0 = initial position).
     */
    void applyMove(int index);

    /**
     * @brief Appends a move to the history, discarding any redo branch beyond currentIndex().
     * @param move Move record to add.
     */
    void addMove(const Move& move);

    /** @brief Removes the last recorded move and decrements the current index. */
    void undoLastMove();

    /** @brief Jumps to the initial board position (index 0). */
    void goToFirst();

    /** @brief Jumps to the latest recorded move. */
    void goToLast();

    /** @brief Steps backward by one move if possible. */
    void stepBack();

    /** @brief Steps forward by one move if possible. */
    void stepForward();

    /** @brief Returns the active move index in the history. */
    int currentIndex() const;

    /** @brief Returns the total number of recorded moves. */
    int moveCount() const;

    /** @brief Returns a const reference to the full move list. */
    const QVector<Move>& getMoveList() const;

private:
    QVector<Move> moves; ///< Ordered list of recorded moves.
    int current = 0;     ///< Current position index within moves.
};

#endif // GAME_STATE_H
