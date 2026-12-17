#include "screen.h"
#include "console.h"
#include <cstdio>
#include <vector>

static int screenBuf[H][W];

// Динамический буфер для всего кадра целиком (размер зависит от масштаба)
static std::vector<char> outStorage;
static int outPos = 0;

void clearScreen(int color)
{
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++)
			screenBuf[y][x] = color;
}

void setPixel(int x, int y, int color)
{
	if (x >= 0 && x < W && y >= 0 && y < H)
	{
		screenBuf[y][x] = color;
	}
}

static const int COLORS[][3] = {
 { 60, 188, 252 }, // SKY
 { 252, 252, 252 }, // CLOUD
 { 0, 148, 0 }, // GRASS_BACK
 { 128, 208, 16 }, // GRASS_FRONT
 { 172, 124, 0 }, // DIRT
 { 168, 16, 0 }, // DUCK_BODY
 { 0, 168, 68 }, // DUCK_HEAD
 { 252, 152, 56 }, // DUCK_BEAK
 { 255, 40, 40 }, // CROSSHAIR
 { 255, 255, 255 } // FLASH
};

// Записываем код цвета не в консоль, а в наш массив outStorage
static void addColorToBuf(int color, bool isBg)
{
	int r = COLORS[color][0];
	int g = COLORS[color][1];
	int b = COLORS[color][2];
	const char* format = isBg ? "\033[48;2;%d;%d;%dm" : "\033[38;2;%d;%d;%dm";
	outPos += std::sprintf(outStorage.data() + outPos, format, r, g, b);
}

// Поле растягивается на всё окно консоли, кроме двух нижних строк
// (строка счёта и строка подсказки). Каждая текстовая строка вмещает
// 2 логических пикселя по вертикали.
void getFieldSize(int& outW, int& outH)
{
	int cols = getConsoleCols();
	int rows = getConsoleRows();

	outW = cols > 0 ? cols : W;
	int textRows = rows - 2;
	if (textRows < 1) textRows = 1;
	outH = textRows * 2;
}

// Собираем весь кадр в один массив outStorage и выводим его ОДНИМ вызовом.
// Поле растягивается на весь экран: каждый символ кадра берётся из
// ближайшего пикселя поля (масштабирование методом ближайшего соседа).
void renderFrame(int score, int misses)
{
	int outW, outH;
	getFieldSize(outW, outH);
	int textRows = outH / 2;

	// Запас: на каждую ячейку максимум два цветовых кода и сам символ
	size_t need = (size_t)outW * textRows * 48 + 512;
	if (outStorage.size() < need) outStorage.resize(need);

	outPos = 0;
	outPos += std::sprintf(outStorage.data() + outPos, "\033[H");

	for (int oy = 0; oy < outH; oy += 2)
	{
		int srcTop = oy * H / (outH + 1);
		int srcBot = (oy + 1) * H / outH;
		if (srcTop >= H) srcTop = H - 1;
		if (srcBot >= H) srcBot = H - 1;

		int lastTop = -1;
		int lastBot = -1;
		for (int ox = 0; ox < outW; ox++)
		{
			int srcX = ox * (W - 1) / outW;
			int top = screenBuf[srcTop][srcX];
			int bot = screenBuf[srcBot][srcX];

			// Меняем цвет только если он отличается от предыдущего пикселя
			if (top != lastTop)
			{
				addColorToBuf(top, true);
				lastTop = top;
			}
			if (bot != lastBot)
			{
				addColorToBuf(bot, false);
				lastBot = bot;
			}
			outPos += std::sprintf(outStorage.data() + outPos, "\xe2\x96\x84"); // ▄
		}
		outPos += std::sprintf(outStorage.data() + outPos, "\033[0m\n");
	}

	outPos += std::sprintf(outStorage.data() + outPos, "\033[0mСБИТО: %d | УЛЕТЕЛО: %d\n", score, misses);
	outPos += std::sprintf(outStorage.data() + outPos, "[Мышь] - Прицел | [ЛКМ] - Выстрел | [ПКМ / Q] - Выход");

	std::fwrite(outStorage.data(), 1, outPos, stdout);
	std::fflush(stdout);
}
