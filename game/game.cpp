#include "game.h"
#include "console.h"
#include "screen.h"
#include "world.h"
#include "duck.h"
#include <cstdlib>
#include <ctime>

namespace
{
int score = 0;
int misses = 0;
int flashFrames = 0;
bool gameOver = false;

Duck duck;
InputState input;

void drawCrosshair()
{
    for (int d = -2; d <= 2; d++)
    {
        if (d == 0) continue;
        setPixel(input.mouseX + d, input.mouseY, CROSSHAIR);
        setPixel(input.mouseX, input.mouseY + d, CROSSHAIR);
    }
}

void handleClick()
{
    if (!input.leftClick) return;
    flashFrames = 1;
    if (hitDuck(duck, input.mouseX, input.mouseY)) score++;
}

void drawGame()
{
    if (flashFrames > 0)
    {
        clearScreen(FLASH);
        flashFrames--;
    }
    else
    {
        drawBackground();
        drawDuck(duck);
        drawForeground();
    }
    drawCrosshair();
}
} // namespace

void initGame()
{
    std::srand((unsigned)std::time(0));
    initWorld();
    spawnDuck(duck);

    input.mouseX = W / 2;
    input.mouseY = H / 2;
    input.leftClick = false;
    input.quit = false;
}

void runGame()
{
    while (!gameOver)
    {
        // 1. Обработка ввода
        readInput(input);
        if (input.quit) gameOver = true;

        // 2. Выстрел
        handleClick();

        // 3. Движение утки
        updateDuck(duck, misses);

        // 4. Отрисовка и вывод кадра
        drawGame();
        renderFrame(score, misses);

        waitMs(35);
    }
}
