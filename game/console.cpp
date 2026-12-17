#include "console.h"
#include "screen.h"
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
static HANDLE hIn, hOut;
static DWORD origIn, origOut;
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
static termios origTerm;
#endif

// Проверка клавиши выхода
static bool isQuitKey(char c)
{
    return c == 'q' || c == 'Q';
}

// Перевод координат окна консоли в координаты игрового поля
static void setMouse(InputState &input, int mx, int my)
{
    int outW, outH;
    getFieldSize(outW, outH);
    input.mouseX = mx * W / outW;
    input.mouseY = my * 2 * H / outH;
    if (input.mouseX < 0) input.mouseX = 0;
    if (input.mouseX >= W) input.mouseX = W - 1;
    if (input.mouseY < 0) input.mouseY = 0;
    if (input.mouseY >= H) input.mouseY = H - 1;
}

void initConsole()
{
#ifdef _WIN32
    hIn = GetStdHandle(STD_INPUT_HANDLE);
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleMode(hIn, &origIn);
    GetConsoleMode(hOut, &origOut);
    SetConsoleMode(hOut, origOut | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleMode(hIn, (origIn | ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    SetConsoleOutputCP(CP_UTF8);
    std::printf("\033[?25l\033[2J");
#else
    tcgetattr(STDIN_FILENO, &origTerm);
    termios raw = origTerm;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);
    std::printf("\033[?1003h\033[?1006h\033[?25l\033[2J");
    std::fflush(stdout);
#endif
}

void closeConsole()
{
#ifdef _WIN32
    std::printf("\033[?25h\033[0m\n");
    SetConsoleMode(hIn, origIn);
    SetConsoleMode(hOut, origOut);
#else
    std::printf("\033[?1003l\033[?1006l\033[?25h\033[0m\n");
    tcsetattr(STDIN_FILENO, TCSANOW, &origTerm);
#endif
}

void waitMs(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

int getConsoleCols()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(hOut, &info))
    {
        return info.srWindow.Right - info.srWindow.Left + 1;
    }
    return 80;
#else
    winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
    {
        return ws.ws_col;
    }
    return 80;
#endif
}

int getConsoleRows()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(hOut, &info))
    {
        return info.srWindow.Bottom - info.srWindow.Top + 1;
    }
    return 25;
#else
    winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0)
    {
        return ws.ws_row;
    }
    return 25;
#endif
}

void readInput(InputState &input)
{
    input.leftClick = false;
#ifdef _WIN32
    DWORD events = 0;
    GetNumberOfConsoleInputEvents(hIn, &events);
    if (events == 0) return;
    if (events > 64) events = 64;

    INPUT_RECORD rec[64];
    DWORD readCount = 0;
    ReadConsoleInput(hIn, rec, events, &readCount);

    for (DWORD i = 0; i < readCount; i++)
    {
        INPUT_RECORD &ev = rec[i];
        if (ev.EventType == KEY_EVENT && ev.Event.KeyEvent.bKeyDown &&
            isQuitKey(ev.Event.KeyEvent.uChar.AsciiChar))
        {
            input.quit = true;
        }
        if (ev.EventType == MOUSE_EVENT)
        {
            MOUSE_EVENT_RECORD &m = ev.Event.MouseEvent;
            setMouse(input, m.dwMousePosition.X, m.dwMousePosition.Y);
            if (m.dwEventFlags != 0) continue;
            if (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) input.leftClick = true;
            if (m.dwButtonState & RIGHTMOST_BUTTON_PRESSED) input.quit = true;
        }
    }
#else
    char buf[256];
    int n = read(STDIN_FILENO, buf, 255);
    if (n <= 0) return;
    buf[n] = '\0';

    for (int i = 0; i < n; i++)
    {
        if (isQuitKey(buf[i])) input.quit = true;
        if (i + 2 >= n || buf[i] != '\033' || buf[i + 1] != '[' || buf[i + 2] != '<')
            continue;

        int btn, x, y, len;
        char type;
        if (std::sscanf(&buf[i + 3], "%d;%d;%d%c%n", &btn, &x, &y, &type, &len) == 4)
        {
            setMouse(input, x - 1, y - 1);
            if (btn == 0 && type == 'M') input.leftClick = true;
            if (btn == 2 && type == 'M') input.quit = true;
            i += 2 + len;
        }
    }
#endif
}
