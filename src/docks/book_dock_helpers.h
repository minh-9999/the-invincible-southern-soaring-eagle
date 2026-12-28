#pragma once

class QComboBox;
class QTableWidget;
class QWidget;

namespace BookDockDetail
{
void populateBookCombo(QComboBox* combo);
QTableWidget* createBookTable(QWidget* parent);
} // namespace BookDockDetail
