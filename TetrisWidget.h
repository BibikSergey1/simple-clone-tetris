#ifndef TETRISWIDGET_H
#define TETRISWIDGET_H

#include <QWidget>

class TetrisWidget : public QWidget
{
    Q_OBJECT

public:
    TetrisWidget(QWidget *parent = nullptr);
    ~TetrisWidget();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void updateGame();

private:

    struct Tetromino
    {
        QVector<QVector<int>> shape;
        int x, y;
        int type;
    };

    void initGame();
    void createNewTetromino();
    bool isValidMove(const Tetromino &t, int newX, int newY,
                     const QVector<QVector<int>> &newShape = QVector<QVector<int>>());
    void gameOver();
    void mergeTetromino();
    void clearLines();
    void rotateTetromino();
    void drawNextTetromino(QPainter &painter);
    void saveHighScore();
    void loadHighScores();
    void drawStartScreen(QPainter &painter);
    void drawGameScreen(QPainter &painter);
    void drawGameOverScreen(QPainter &painter);

    static const int BOARD_WIDTH = 10;
    static const int BOARD_HEIGHT = 20;
    static const int CELL_SIZE = 30;
    static const int NEXT_PREVIEW_SIZE = 4; // Размер превью следующей фигуры
    static const int MAX_HIGH_SCORES = 5;

    QVector<QVector<int>> board;
    Tetromino currentTetromino;
    Tetromino nextTetromino;
    QTimer *gameTimer;
    int score;
    int highScore;
    QVector<int> highScores;
    bool gameRunning;
    bool gameStarted;

    // Tetromino shapes
    const QVector<QVector<QVector<int>>> tetrominoes = {
        // I
        {{1, 1, 1, 1}},
        // J
        {{1, 0, 0}, {1, 1, 1}},
        // L
        {{0, 0, 1}, {1, 1, 1}},
        // O
        {{1, 1}, {1, 1}},
        // S
        {{0, 1, 1}, {1, 1, 0}},
        // T
        {{0, 1, 0}, {1, 1, 1}},
        // Z
        {{1, 1, 0}, {0, 1, 1}}
    };

};
#endif // TETRISWIDGET_H
