#include "console.h"
#include "game.h"

int main()
{
    initConsole();
    initGame();
    runGame();
    closeConsole();
    return 0;
}
