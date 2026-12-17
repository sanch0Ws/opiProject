#include "world.h"
#include "screen.h"
#include <cstdlib>

static int grassBack[W];
static int grassFront[W];

static int clampValue(int value, int low, int high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void makeGrass()
{
    int h1 = 10;
    int h2 = 7;
    for (int x = 0; x < W; x++)
    {
        h1 = clampValue(h1 + (std::rand() % 3) - 1, 8, 13);
        grassBack[x] = h1;

        h2 = clampValue(h2 + (std::rand() % 3) - 1, 5, 9);
        grassFront[x] = h2;
    }
}

void initWorld()
{
    makeGrass();
}

void drawBackground()
{
    clearScreen(SKY);

    for (int x = 7; x <= 13; x++) setPixel(x, 4, CLOUD);
    for (int x = 8; x <= 12; x++) setPixel(x, 3, CLOUD);
    for (int x = 32; x <= 39; x++) setPixel(x, 6, CLOUD);
    for (int x = 34; x <= 37; x++) setPixel(x, 5, CLOUD);

    for (int x = 0; x < W; x++)
    {
        for (int y = H - grassBack[x]; y < H; y++)
        {
            setPixel(x, y, GRASS_BACK);
        }
    }
}

void drawForeground()
{
    for (int x = 0; x < W; x++)
    {
        for (int y = H - grassFront[x]; y < H - 2; y++)
        {
            setPixel(x, y, GRASS_FRONT);
        }
        setPixel(x, H - 2, DIRT);
        setPixel(x, H - 1, DIRT);
    }
}
