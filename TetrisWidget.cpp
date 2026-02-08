#include "TetrisWidget.h"

#include <QPainter>
#include <QKeyEvent>
#include <QTimer>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QSettings>
#include <QApplication>

TetrisWidget::TetrisWidget(QWidget *parent)
    : QWidget(parent)
    , score(0)
    , highScore(0)
    , gameRunning(false)
    , gameStarted(false)
{
    setFocusPolicy(Qt::StrongFocus);

    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout, this, &TetrisWidget::updateGame);

    loadHighScores();
    // Устанавливаем фиксированный размер окна для отображения следующей фигуры
    setFixedSize(BOARD_WIDTH * CELL_SIZE + 250, BOARD_HEIGHT * CELL_SIZE + 50);
}

TetrisWidget::~TetrisWidget()
{
    delete gameTimer;
}

void TetrisWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (!gameStarted)
    {
        drawStartScreen(painter);
    }
    else if (!gameRunning)
    {
        drawGameOverScreen(painter);
    }
    else
    {
        drawGameScreen(painter);

        // Draw pause message
        if (!gameTimer->isActive())
        {
            painter.fillRect(rect(), QColor(0, 0, 0, 150));
            painter.setFont(QFont("Arial", 24, QFont::Bold));
            painter.setPen(Qt::yellow);
            painter.drawText(rect(), Qt::AlignCenter, "ПАУЗА");
        }
    }
}

void TetrisWidget::keyPressEvent(QKeyEvent *event)
{
    if (!gameStarted)
    {
        // Обработка стартового экрана
        switch (event->key())
        {
        case Qt::Key_Enter:
        case Qt::Key_Return:
            initGame();
            gameTimer->start(500);
            break;
        case Qt::Key_Escape:
            QApplication::quit();
            break;
        default:
            break;
        }
        return;
    }

    if (!gameRunning)
    {
        // Обработка экрана окончания игры
        switch (event->key())
        {
        case Qt::Key_Enter:
        case Qt::Key_Return:
            initGame();
            gameTimer->start(500);
            break;
        case Qt::Key_Escape:
            gameStarted = false;
            update();
            break;
        default:
            break;
        }
        return;
    }

    // Обработка игрового процесса
    switch (event->key()) {
    case Qt::Key_Left:
        if (isValidMove(currentTetromino, currentTetromino.x - 1, currentTetromino.y))
        {
            currentTetromino.x--;
        }
        break;
    case Qt::Key_Right:
        if (isValidMove(currentTetromino, currentTetromino.x + 1, currentTetromino.y))
        {
            currentTetromino.x++;
        }
        break;
    case Qt::Key_Down:
        if (isValidMove(currentTetromino, currentTetromino.x, currentTetromino.y + 1))
        {
            currentTetromino.y++;
        }
        break;
    case Qt::Key_Up:
        rotateTetromino();
        break;
    case Qt::Key_Space:
        while (isValidMove(currentTetromino, currentTetromino.x, currentTetromino.y + 1))
        {
            currentTetromino.y++;
        }
        mergeTetromino();
        break;
    case Qt::Key_R:
    {
        gameTimer->stop();
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Новая игра", "Начать новую игру?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

        if (reply == QMessageBox::Yes)
        {
            initGame();
        }
        gameTimer->start(500);
        break;
    }
    case Qt::Key_P:
        if (gameTimer->isActive())
        {
            gameTimer->stop();
        }
        else
        {
            gameTimer->start(500);
        }
        update();
        break;
    case Qt::Key_Escape:
        gameRunning = false;
        gameStarted = false;
        gameTimer->stop();
        update();
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }

    update();
}

void TetrisWidget::showEvent(QShowEvent *event)
{
    Q_UNUSED(event);
    loadHighScores(); // Загружаем рекорды при показе виджета
}

void TetrisWidget::updateGame()
{
    if (!gameRunning) return;

    if (isValidMove(currentTetromino, currentTetromino.x, currentTetromino.y + 1))
    {
        currentTetromino.y++;
    }
    else
    {
        mergeTetromino();
    }
    update();
}

void TetrisWidget::initGame()
{
    board = QVector<QVector<int>>(BOARD_HEIGHT, QVector<int>(BOARD_WIDTH, 0));

    createNewTetromino();
    createNewTetromino(); // Create next tetromino

    score = 0;
    gameStarted = true;
    gameRunning = true;
}

void TetrisWidget::createNewTetromino()
{
    currentTetromino = nextTetromino;

    int type = QRandomGenerator::global()->bounded(tetrominoes.size());
    nextTetromino.shape = tetrominoes[type];
    nextTetromino.type = type;
    nextTetromino.x = BOARD_WIDTH / 2 - nextTetromino.shape[0].size() / 2;
    nextTetromino.y = 0;

    if (currentTetromino.shape.isEmpty())
    {
        currentTetromino = nextTetromino;
        type = QRandomGenerator::global()->bounded(tetrominoes.size());
        nextTetromino.shape = tetrominoes[type];
        nextTetromino.type = type;
        nextTetromino.x = BOARD_WIDTH / 2 - nextTetromino.shape[0].size() / 2;
        nextTetromino.y = 0;
    }

    // Check if game over
    if (!isValidMove(currentTetromino, currentTetromino.x, currentTetromino.y))
    {
        gameOver();
    }
}

bool TetrisWidget::isValidMove(const Tetromino &t, int newX, int newY, const QVector<QVector<int> > &newShape)
{
    const QVector<QVector<int>> &shapeToCheck = newShape.isEmpty() ? t.shape : newShape;

    for (int y = 0; y < shapeToCheck.size(); ++y)
    {
        for (int x = 0; x < shapeToCheck[y].size(); ++x)
        {
            if (shapeToCheck[y][x] == 0) continue;

            int boardX = newX + x;
            int boardY = newY + y;

            if (boardX < 0 || boardX >= BOARD_WIDTH || boardY >= BOARD_HEIGHT)
            {
                return false;
            }

            if (boardY >= 0 && board[boardY][boardX] != 0)
            {
                return false;
            }
        }
    }
    return true;
}

void TetrisWidget::gameOver()
{
    gameRunning = false;
    gameTimer->stop();
    saveHighScore();
    update();
}

void TetrisWidget::mergeTetromino()
{
    for (int y = 0; y < currentTetromino.shape.size(); ++y)
    {
        for (int x = 0; x < currentTetromino.shape[y].size(); ++x)
        {
            if (currentTetromino.shape[y][x] != 0)
            {
                int boardY = currentTetromino.y + y;
                int boardX = currentTetromino.x + x;
                if (boardY >= 0)
                {
                    board[boardY][boardX] = currentTetromino.type + 1;
                }
            }
        }
    }
    clearLines();
    createNewTetromino();
}

void TetrisWidget::clearLines()
{
    int linesCleared = 0;
    for (int y = BOARD_HEIGHT - 1; y >= 0; --y)
    {
        bool lineComplete = true;
        for (int x = 0; x < BOARD_WIDTH; ++x)
        {
            if (board[y][x] == 0)
            {
                lineComplete = false;
                break;
            }
        }

        if (lineComplete)
        {
            board.remove(y);
            board.prepend(QVector<int>(BOARD_WIDTH, 0));
            linesCleared++;
            y++; // Check the same line again
        }
    }

    if (linesCleared > 0)
    {
        score += linesCleared * 100;
        update(); // Redraw the board
    }
}

void TetrisWidget::rotateTetromino()
{
    QVector<QVector<int>> rotated(currentTetromino.shape[0].size(),
                                  QVector<int>(currentTetromino.shape.size()));

    for (int y = 0; y < currentTetromino.shape.size(); ++y)
    {
        for (int x = 0; x < currentTetromino.shape[y].size(); ++x)
        {
            rotated[x][currentTetromino.shape.size() - y - 1] = currentTetromino.shape[y][x];
        }
    }

    if (isValidMove(currentTetromino, currentTetromino.x, currentTetromino.y, rotated))
    {
        currentTetromino.shape = rotated;
    }
}

void TetrisWidget::drawNextTetromino(QPainter &painter)
{
    // Рисуем область для следующей фигуры
    int previewX = BOARD_WIDTH * CELL_SIZE + 60;
    int previewY = 100;
    int previewSize = NEXT_PREVIEW_SIZE * CELL_SIZE;

    // Фон области предпросмотра
    painter.fillRect(previewX, previewY, previewSize, previewSize, QColor(50, 50, 50));
    painter.setPen(QColor(150, 150, 150));
    painter.drawRect(previewX, previewY, previewSize, previewSize);

    // Заголовок
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 12, QFont::Bold));
    painter.drawText(previewX, 90, "Next:");

    // Центрируем следующую фигуру в области предпросмотра
    int centerX = previewX + (previewSize - nextTetromino.shape[0].size() * CELL_SIZE) / 2;
    int centerY = previewY + (previewSize - nextTetromino.shape.size() * CELL_SIZE) / 2;

    // Рисуем следующую фигуру
    for (int y = 0; y < nextTetromino.shape.size(); ++y)
    {
        for (int x = 0; x < nextTetromino.shape[y].size(); ++x)
        {
            if (nextTetromino.shape[y][x] != 0)
            {
                QRect cellRect(centerX + x * CELL_SIZE,
                               centerY + y * CELL_SIZE,
                               CELL_SIZE, CELL_SIZE);

                QColor colors[] = {
                    QColor(0, 255, 255), // I - Cyan
                    QColor(0, 0, 255),   // J - Blue
                    QColor(255, 165, 0), // L - Orange
                    QColor(255, 255, 0), // O - Yellow
                    QColor(0, 255, 0),   // S - Green
                    QColor(128, 0, 128), // T - Purple
                    QColor(255, 0, 0)    // Z - Red
                };

                painter.fillRect(cellRect, colors[nextTetromino.type]);
                painter.setPen(Qt::black);
                painter.drawRect(cellRect);
            }
        }
    }
}

void TetrisWidget::saveHighScore()
{
    if (score > 0)
    {
        // Добавляем текущий счет в список рекордов
        highScores.append(score);

        // Сортируем по убыванию и оставляем только лучшие
        std::sort(highScores.begin(), highScores.end(), std::greater<int>());
        while (highScores.size() > MAX_HIGH_SCORES)
        {
            highScores.removeLast();
        }

        highScore = highScores.first();

        // Сохраняем в QSettings
        QSettings settings("TetrisGame", "HighScores");
        settings.beginWriteArray("highScores");
        for (int i = 0; i < highScores.size(); ++i)
        {
            settings.setArrayIndex(i);
            settings.setValue("score", highScores[i]);
        }
        settings.endArray();
    }
}

void TetrisWidget::loadHighScores()
{
    highScores.clear();

    // Используем QSettings для простого хранения рекордов
    QSettings settings("TetrisGame", "HighScores");

    int size = settings.beginReadArray("highScores");
    for (int i = 0; i < size; ++i)
    {
        settings.setArrayIndex(i);
        highScores.append(settings.value("score").toInt());
    }
    settings.endArray();

    // Если нет сохраненных рекордов, создаем пустой список
    if (highScores.isEmpty())
    {
        for (int i = 0; i < MAX_HIGH_SCORES; ++i)
        {
            highScores.append(0);
        }
    }

    // Сортируем по убыванию
    std::sort(highScores.begin(), highScores.end(), std::greater<int>());
    highScore = highScores.first();
}

void TetrisWidget::drawStartScreen(QPainter &painter)
{
    painter.fillRect(rect(), QColor(30, 30, 30));

    // Заголовок
    painter.setFont(QFont("Arial", 32, QFont::Bold));
    painter.setPen(QColor(255, 215, 0)); // Gold
    painter.drawText(rect().adjusted(0, -380, 0, 0), Qt::AlignCenter, "BLOCK PUZZLE MASTER");

    // Лучший результат
    painter.setFont(QFont("Arial", 16, QFont::Bold));
    painter.setPen(Qt::white);
    painter.drawText(rect().adjusted(0, -100, 0, 0), Qt::AlignCenter,
                     QString("Рекорд: %1").arg(highScore));

    // Таблица рекордов
    painter.setFont(QFont("Arial", 14));
    painter.drawText(rect().adjusted(0, -60, 0, 0), Qt::AlignCenter, "Лучшие результаты:");

    int yPos = -10;
    for (int i = 0; i < qMin(highScores.size(), 5); ++i)
    {
        if (highScores[i] > 0)
        {
            painter.drawText(rect().adjusted(0, yPos, 0, 0), Qt::AlignCenter,
                             QString("%1. %2").arg(i + 1).arg(highScores[i]));
            yPos += 40;
        }
    }

    // Инструкция
    painter.setFont(QFont("Arial", 12));
    painter.setPen(QColor(200, 200, 200));
    painter.drawText(rect().adjusted(0, 290, 0, 0), Qt::AlignCenter, "Нажмите ENTER чтобы начать");
    painter.drawText(rect().adjusted(0, 320, 0, 0), Qt::AlignCenter, "Нажмите ESC для выхода");

    // Управление
    painter.drawText(rect().adjusted(0, 375, 0, 0), Qt::AlignCenter, "Управление:");
    painter.drawText(rect().adjusted(0, 410, 0, 0), Qt::AlignCenter, "← → - Движение");
    painter.drawText(rect().adjusted(0, 445, 0, 0), Qt::AlignCenter, "↑ - Поворот");
    painter.drawText(rect().adjusted(0, 480, 0, 0), Qt::AlignCenter, "↓ - Ускорить");
    painter.drawText(rect().adjusted(0, 520, 0, 0), Qt::AlignCenter, "Пробел - Сбросить");
    painter.drawText(rect().adjusted(0, 550, 0, 0), Qt::AlignCenter, "P - Пауза");
    painter.drawText(rect().adjusted(0, 580, 0, 0), Qt::AlignCenter, "R - Новая игра");
}

void TetrisWidget::drawGameScreen(QPainter &painter)
{
    // Draw background
    painter.fillRect(rect(), QColor(30, 30, 30));

    // Draw board
    for (int y = 0; y < BOARD_HEIGHT; ++y)
    {
        for (int x = 0; x < BOARD_WIDTH; ++x)
        {
            QRect cellRect(x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE);

            if (board[y][x] != 0)
            {
                QColor colors[] = {
                    QColor(0, 255, 255), QColor(0, 0, 255),
                    QColor(255, 165, 0), QColor(255, 255, 0),
                    QColor(0, 255, 0), QColor(128, 0, 128),
                    QColor(255, 0, 0)
                };
                painter.fillRect(cellRect, colors[board[y][x] - 1]);
                painter.setPen(Qt::black);
                painter.drawRect(cellRect);
            }
            else
            {
                painter.setPen(QColor(80, 80, 80));
                painter.drawRect(cellRect);
            }
        }
    }

    // Draw current tetromino
    for (int y = 0; y < currentTetromino.shape.size(); ++y)
    {
        for (int x = 0; x < currentTetromino.shape[y].size(); ++x)
        {
            if (currentTetromino.shape[y][x] != 0)
            {
                int boardX = currentTetromino.x + x;
                int boardY = currentTetromino.y + y;

                if (boardY >= 0)
                {
                    QRect cellRect(boardX * CELL_SIZE, boardY * CELL_SIZE, CELL_SIZE, CELL_SIZE);

                    QColor colors[] = {
                        QColor(0, 255, 255), QColor(0, 0, 255),
                        QColor(255, 165, 0), QColor(255, 255, 0),
                        QColor(0, 255, 0), QColor(128, 0, 128),
                        QColor(255, 0, 0)
                    };

                    painter.fillRect(cellRect, colors[currentTetromino.type]);
                    painter.setPen(Qt::black);
                    painter.drawRect(cellRect);
                }
            }
        }
    }

    // Draw next tetromino preview
    drawNextTetromino(painter);

    // Draw score and high score
    int infoX = BOARD_WIDTH * CELL_SIZE + 60;
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 14));
    painter.drawText(infoX, 30, QString("Очки: %1").arg(score));
    painter.drawText(infoX, 60, QString("Рекорд: %1").arg(highScore));

    // Draw controls help
    int helpY = NEXT_PREVIEW_SIZE * CELL_SIZE + 130;
    painter.setFont(QFont("Arial", 10));
    painter.drawText(infoX, helpY, "Управление:");
    painter.drawText(infoX, helpY + 20, "← → - Движение");
    painter.drawText(infoX, helpY + 40, "↑ - Поворот");
    painter.drawText(infoX, helpY + 60, "↓ - Ускорить");
    painter.drawText(infoX, helpY + 80, "Пробел - Сбросить");
    painter.drawText(infoX, helpY + 100, "P - Пауза");
    painter.drawText(infoX, helpY + 120, "R - Новая игра");
    painter.drawText(infoX, helpY + 140, "ESC - В меню");
}

void TetrisWidget::drawGameOverScreen(QPainter &painter)
{
    drawGameScreen(painter);

    // Затемнение
    painter.fillRect(rect(), QColor(0, 0, 0, 150));

    // Сообщение о конце игры
    painter.setFont(QFont("Arial", 24, QFont::Bold));
    painter.setPen(Qt::red);
    painter.drawText(rect().adjusted(0, -50, 0, 0), Qt::AlignCenter, "GAME OVER");

    painter.setFont(QFont("Arial", 16));
    painter.setPen(Qt::white);
    painter.drawText(rect().adjusted(0, 70, 0, 0), Qt::AlignCenter,
                     QString("Ваш счет: %1\nРекорд: %2").arg(score).arg(highScore));

    painter.setFont(QFont("Arial", 12));
    painter.drawText(rect().adjusted(0, 160, 0, 0), Qt::AlignCenter,
                     "Нажмите ENTER для новой игры\nESC для выхода в меню");
}
