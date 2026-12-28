// Book editor popup shown when Ctrl is held during a move.
#include "BoardBookMoveDialog.h"
#include "Piece.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

void BoardBookMoveDialog::show(QWidget* parent, const Piece& movingPiece, int fromRow, int fromCol,
                               int toRow, int toCol)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(tr("Book Editor"));
    dialog.setWindowIcon(QIcon(":/icons/book_add.png"));
    dialog.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);

    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(16);

    // Top green-bordered box: move label + book selector
    QGroupBox* topGroup = new QGroupBox(&dialog);
    topGroup->setStyleSheet("QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
                            "margin-top: 6px; padding: 10px; }");
    QVBoxLayout* topLayout = new QVBoxLayout(topGroup);
    topLayout->setSpacing(12);

    auto formatXiangqiMove = [](const Piece& p, int fRow, int fCol, int tRow, int tCol) -> QString
    {
        QString pieceChar;
        switch (p.type)
        {
        case PieceType::King:
            pieceChar = p.isRed ? QStringLiteral("帅") : QStringLiteral("将");
            break;
        case PieceType::Advisor:
            pieceChar = p.isRed ? QStringLiteral("仕") : QStringLiteral("士");
            break;
        case PieceType::Bishop:
            pieceChar = p.isRed ? QStringLiteral("相") : QStringLiteral("象");
            break;
        case PieceType::Knight:
            pieceChar = QStringLiteral("马");
            break;
        case PieceType::Rook:
            pieceChar = QStringLiteral("车");
            break;
        case PieceType::Cannon:
            pieceChar = QStringLiteral("炮");
            break;
        case PieceType::Pawn:
            pieceChar = p.isRed ? QStringLiteral("兵") : QStringLiteral("卒");
            break;
        default:
            pieceChar = QStringLiteral("?");
            break;
        }

        // Red counts files 1..9 from right to left; Black from left to right.
        int fromFile = p.isRed ? (9 - fCol) : (fCol + 1);
        int toFile = p.isRed ? (9 - tCol) : (tCol + 1);

        QString action;
        int value = 0;
        bool isDiagonalPiece = (p.type == PieceType::Knight || p.type == PieceType::Bishop ||
                                p.type == PieceType::Advisor);

        if (fRow == tRow)
        {
            action = QStringLiteral("平");
            value = toFile;
        }
        else
        {
            bool isAdvance = p.isRed ? (tRow < fRow) : (tRow > fRow);
            action = isAdvance ? QStringLiteral("进") : QStringLiteral("退");
            value = isDiagonalPiece ? toFile : qAbs(tRow - fRow);
        }

        return QString("%1%2%3%4").arg(pieceChar).arg(fromFile).arg(action).arg(value);
    };

    QString moveText = formatXiangqiMove(movingPiece, fromRow, fromCol, toRow, toCol);
    QLabel* moveLabel = new QLabel(tr("Add Move  %1").arg(moveText), topGroup);
    moveLabel->setStyleSheet("color: blue; font-weight: bold;");
    topLayout->addWidget(moveLabel);

    QHBoxLayout* bookRow = new QHBoxLayout();
    QLabel* bookLabel = new QLabel(tr("Book"), topGroup);
    bookLabel->setFixedWidth(60);
    QComboBox* bookCombo = new QComboBox(topGroup);
    QSettings bookSettings("XiangqiApp", "BookSettings");
    int bookCount = bookSettings.beginReadArray("LocalBooks");
    for (int i = 0; i < bookCount; ++i)
    {
        bookSettings.setArrayIndex(i);
        QString name = bookSettings.value("Name").toString();
        if (!name.isEmpty())
        {
            bookCombo->addItem(name, bookSettings.value("FilePath").toString());
        }
    }
    bookSettings.endArray();
    bookRow->addWidget(bookLabel);
    bookRow->addWidget(bookCombo, 1);
    topLayout->addLayout(bookRow);
    mainLayout->addWidget(topGroup);

    // Fields: Win / Draw / Lost / Score / Remark
    QFormLayout* formLayout = new QFormLayout();
    formLayout->setVerticalSpacing(14);
    formLayout->setHorizontalSpacing(16);

    QLineEdit* winEdit = new QLineEdit("1", &dialog);
    QLineEdit* drawEdit = new QLineEdit("0", &dialog);
    QLineEdit* lostEdit = new QLineEdit("0", &dialog);
    QLineEdit* scoreEdit = new QLineEdit("1", &dialog);
    QLineEdit* remarkEdit = new QLineEdit(&dialog);
    QCheckBox* validCheck = new QCheckBox(tr("Valid"), &dialog);
    validCheck->setChecked(true);

    formLayout->addRow(new QLabel(tr("Win"), &dialog), winEdit);
    formLayout->addRow(new QLabel(tr("Draw"), &dialog), drawEdit);
    formLayout->addRow(new QLabel(tr("Lost"), &dialog), lostEdit);
    formLayout->addRow(new QLabel(tr("Score"), &dialog), scoreEdit);
    formLayout->addRow(new QLabel(tr("Remark"), &dialog), remarkEdit);
    formLayout->addRow(QString(), validCheck);
    mainLayout->addLayout(formLayout);

    // Centered OK / Cancel buttons
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    QPushButton* okBtn = new QPushButton(tr("OK"), &dialog);
    okBtn->setDefault(true);
    okBtn->setMinimumSize(100, 30);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), &dialog);
    cancelBtn->setMinimumSize(100, 30);
    btnLayout->addWidget(okBtn);
    btnLayout->addSpacing(24);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    QObject::connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    dialog.exec();
}
