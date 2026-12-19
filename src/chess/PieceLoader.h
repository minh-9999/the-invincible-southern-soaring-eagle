#ifndef PIECELOADER_H
#define PIECELOADER_H

#include "ChessBoardWidget.h"
#include "Piece.h"

/**
 * @brief Utility functions for resolving, loading, and drawing Xiangqi piece pixmaps.
 */
namespace PieceLoader
{

/**
 * @brief Sets the active custom piece set directory prefix.
 * @param prefix Path to the piece set folder.
 */
void setPieceSetPrefix(const QString& prefix);

/**
 * @brief Returns the currently configured custom piece set directory prefix.
 */
QString getPieceSetPrefix();

/**
 * @brief Loads the pixmap for a specific piece type, color, and board size.
 * @param type Type of piece to load.
 * @param isRed True for Red piece, false for Black piece.
 * @param boardSize Active board size determining the resolution subfolder.
 * @param baseThemePath Optional override base directory for theme assets.
 * @return Loaded QPixmap, or a null QPixmap if not found.
 */
QPixmap loadPiecePixmap(PieceType type, bool isRed, ChessBoardWidget::BoardSize boardSize,
                        const QString& baseThemePath = "");

/**
 * @brief Draws a piece centered at the given board intersection.
 * @param painter Active QPainter to draw with.
 * @param type Type of piece to draw.
 * @param isRed True for Red piece, false for Black piece.
 * @param row Board row index (0..9).
 * @param col Board column index (0..8).
 * @param cellSize Target cell size in pixels.
 * @param size Active board size.
 * @param boardWidget Owning ChessBoardWidget providing cell-to-pixel mapping.
 */
void drawPieceAt(QPainter& painter, PieceType type, bool isRed, int row, int col, int cellSize,
                 ChessBoardWidget::BoardSize size, const ChessBoardWidget* boardWidget);

} // namespace PieceLoader

#endif // PIECELOADER_H
