#include "TetrisWidget.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    TetrisWidget tetris;
    tetris.setWindowTitle("Block Puzzle Master");
    tetris.show();
    return a.exec();
}
