#include <iostream>
#include <cstdio>
#include <string>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include "../TicTacToe version 6-12-2026 21.01/TicTacToe/TicTacToe.h"
#include "OLED_Abdullah/OLED_Abdullah.h"
#include <chrono>
#include <cstdlib>
#include "../Memory Game (2) version 09-12-2026 18.28/Memory Game/MemoryGame.h"
#include "../Math Game/MathGame.h"
const char KEYS[] = "0123456789ABCD*#";

int openSerial(const char* port)
{
    int fd = open(port, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return -1;

    termios tty{};
    tcgetattr(fd, &tty);
    cfmakeraw(&tty);
    cfsetspeed(&tty, B9600);
    tty.c_cflag |= CLOCAL | CREAD;
    tcsetattr(fd, TCSANOW, &tty);
    tcflush(fd, TCIFLUSH);

    return fd;
}

void readSerial(int fd, std::string& keys, int& pot)
{
    static std::string line;
    static bool synced = false;
    char buf[256];
    int n;

    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < n; i++) {
            if (buf[i] != '\n') {
                if (line.size() < 30) line += buf[i];
                continue;
            }
            int k, p;

            if (synced &&
                sscanf(line.c_str(), "%d,%d", &k, &p) == 2) {
                pot = p;
                if (k >= 0 && k < 16) {
                    keys += KEYS[k];
                }
            }
            synced = true;
            line.clear();
        }
    }
}

void printMenu()
{
    std::cout << "\nMENU: turn the pot to choose, # = play (shortcuts: A = Tic-Tac-Toe, B = Memory, C = Math)\n";
    std::cout << "Memory: 2 up, 8 down, 4 left, 6 right, 5 select\n";
    std::cout << "Math: 0-9 type, D delete, # submit\n";
    std::cout << "# next round or replay, * return\n" << std::flush;
}

void printTicTacToe(const TicTacToe& xo)
{
    std::cout << '\n';
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            char cell = xo.getcell(row, column);
            std::cout << (cell == ' ' ? '.' : cell) << ' ';
        }
        std::cout << '\n';
    }
    char result = xo.getresult();

    if (result == ' ') {
        std::cout << "Turn: " << xo.getcurrentplayer() << '\n';
        std::cout << "1-9: move    *: menu\n";
    }
    else {
        if (result == 'd') {
            std::cout << "Draw!\n";
        }
        else {
            std::cout << "Winner: " << result << '\n';
        }
        std::cout << "#: play again    *: menu\n";
    }
    std::cout << std::flush;
}

void drawKeySymbol(OLED& screen, int x, int y, char key)
{
    const unsigned char symbols[2][7] = {{10,10,31,10,31,10,10},{0,4,21,14,21,4,0}};
    int index;

    if (key == '#')
    {
        index = 0;
    }
    else if (key == '*')
    {
        index = 1;
    }
    else
    {
        return;
    }

    for (int row = 0; row < 7; row++)
    {
        for (int column = 0; column < 5; column++)
        {
            bool on = (symbols[index][row] & (1 << (4 - column))) != 0;
            screen.OLED_pixel(x + column, y + row, on);
        }
    }
}

// The OLED font only has 0-9 and A-Z, so other symbols are drawn here (same style as drawKeySymbol)
void drawSymbol(OLED& screen, int x, int y, char symbol, int size = 1)
{
    const char names[] = "#*+-x/=>_";
    const unsigned char symbols[9][7] = {
        {10,10,31,10,31,10,10}, {0,4,21,14,21,4,0}, {0,4,4,31,4,4,0},
        {0,0,0,31,0,0,0}, {0,0,17,10,4,10,17}, {1,1,2,4,8,16,16},
        {0,0,31,0,31,0,0}, {16,8,4,2,4,8,16}, {0,0,0,0,0,0,31}
    };
    int index = -1;
    for (int i = 0; names[i] != '\0'; i++) if (names[i] == symbol) index = i;

    for (int row = 0; row < 8; row++)
        for (int column = 0; column < 6; column++)
        {
            bool on = index >= 0 && row < 7 && column < 5 && (symbols[index][row] & (1 << (4 - column)));
            for (int dy = 0; dy < size; dy++)
                for (int dx = 0; dx < size; dx++)
                    screen.OLED_pixel(x + column * size + dx, y + row * size + dy, on);
        }
}

// Like OLED_text, but also draws the symbols above
void drawMixedText(OLED& screen, int x, int y, const char* text, int size = 1)
{
    for (int i = 0; text[i] != '\0'; i++, x += 6 * size)
    {
        char c = text[i];
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == ' ')
            screen.OLED_character(x, y, c, size);
        else
            drawSymbol(screen, x, y, c, size);
    }
}

// Main menu: the pot chooses, # plays
bool drawMenu(OLED& screen, int selected)
{
    const char* names[3] = {"X-O", "MEMORY", "MATH"};
    screen.OLED_clear();
    screen.OLED_text(28, 0, "GAME CONSOLE");

    for (int i = 0; i < 3; i++)
    {
        int y = 12 + i * 17;
        drawMixedText(screen, 24, y, names[i], 2);
        if (i == selected)
        {
            drawSymbol(screen, 4, y, '>', 2);
            screen.OLED_rectangle(0, y - 1, 128, 18);
        }
    }
    return screen.OLED_update();
}

bool drawMathGame(OLED& screen, const MathGame& math, unsigned long long now)
{
    char label[32];
    int phase = math.getPhase();
    screen.OLED_clear();

    std::snprintf(label, sizeof(label), "LV%d  PTS %d  LIVES %d", math.getLevel(), math.getScore(), math.getLives());
    screen.OLED_text(0, 0, label);
    drawMixedText(screen, 0, 12, math.getQuestion(), 2);

    if (phase == 0)
    {
        std::snprintf(label, sizeof(label), "%s_", math.getTyped());
        drawMixedText(screen, 0, 30, label, 2);
        drawMixedText(screen, 0, 47, "D DEL   # OK");
        screen.OLED_rectangle(0, 56, 128, 8);                                   // timer bar
        screen.OLED_rectangle(2, 58, 124 * math.getTimeLeft(now) / 100, 4, true);
    }
    else
    {
        const char* messages[5] = {"", "CORRECT", "WRONG", "TIME UP", "GAME OVER"};
        if (phase == 1) screen.OLED_text(0, 32, messages[1]);
        else
        {
            std::snprintf(label, sizeof(label), "%s ANSWER %d", messages[phase], math.getAnswer());
            screen.OLED_text(0, 32, label);
        }
        drawMixedText(screen, 0, 47, phase == 4 ? "# REPLAY   * MENU" : "# NEXT   * MENU");
    }
    return screen.OLED_update();
}

bool drawMemoryGame(OLED& screen, MemoryGame& game,unsigned long long now, int selectedRow, int selectedColumn)
{
    int board[5][5];
    int progress[9];
    unsigned long long scores[3];
    game.getProgress(progress, nullptr, now);
    game.getBoard(board, now);
    game.getScore(scores);
    int gridSize = progress[6];
    int phase = progress[5];

    if (gridSize < 3 || gridSize > 5 || progress[0] < 0 || progress[0] > 2 || phase < 0 || phase > 5) return false;
    const char* difficulties[3] = {"EASY", "MEDIUM", "HARD"};
    const char* phases[6] = {"IDLE","MEMORIZE","SELECT","ROUND WON","ROUND LOST","FINISHED"};
    int cellSize = 60 / gridSize;
    screen.OLED_clear();

    for (int row = 0; row < gridSize; row++)
    {
        for (int column = 0; column < gridSize; column++)
        {
            int x = column * cellSize;
            int y = 2 + row * cellSize;

            screen.OLED_rectangle(
                x + 2, y + 2,
                cellSize - 4, cellSize - 4
            );
            if (board[row][column] == 2)
            {
                screen.OLED_rectangle(
                    x + 4, y + 4,
                    cellSize - 8, cellSize - 8,
                    true
                );
            }
            else if (board[row][column] == 3)
            {
                int length = cellSize - 8;

                for (int i = 0; i < length; i++)
                {
                    screen.OLED_pixel(x + 4 + i, y + 4 + i);
                    screen.OLED_pixel(
                        x + 4 + i,
                        y + 4 + length - 1 - i
                    );
                }
            }

            if (phase == 2 &&
                row == selectedRow &&
                column == selectedColumn)
            {
                screen.OLED_rectangle(x, y, cellSize, cellSize);
            }
        }
    }
    char label[32];
    screen.OLED_text(66, 0, difficulties[progress[0]]);
    std::snprintf(label, sizeof(label), "ROUND %d", progress[1]);
    screen.OLED_text(66, 9, label);

    if (phase == 5 && game.getFailedRounds() >= 3) screen.OLED_text(66, 18, "GAME OVER");
    else
    {
        screen.OLED_text(66, 18, phases[phase]);
    }
    std::snprintf(label, sizeof(label), "TRIES %d", progress[8]);
    screen.OLED_text(66, 28, label);
    std::snprintf(label, sizeof(label), "S %llu", scores[0]);
    screen.OLED_text(66, 38, label);

    if (phase == 2) screen.OLED_text(66, 48, "5 PICK");
    else if (phase == 3 || phase == 4 || phase == 5)
    {
        drawKeySymbol(screen, 66, 48, '#');
        if (phase == 5) screen.OLED_text(74, 48, "REPLAY");
        else
        {
            screen.OLED_text(74, 48, "NEXT");
        }
    }
    drawKeySymbol(screen, 66, 57, '*');
    screen.OLED_text(74, 57, "MENU");

    return screen.OLED_update();
}

// Computer plays 'o': win if it can, else block the player, else center, else a corner, else any cell
int computerMove(const TicTacToe& xo)
{
    const int lines[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    const char players[2] = {'o', 'x'};   // first try to win, then to block

    for (char player : players)
        for (const auto& line : lines)
        {
            int count = 0, empty = -1;
            for (int cell : line)
            {
                char value = xo.getcell(cell / 3, cell % 3);
                if (value == player) count++;
                else if (value == ' ') empty = cell;
            }
            if (count == 2 && empty >= 0) return empty;
        }

    if (xo.getcell(1, 1) == ' ') return 4;

    const int order[2][4] = {{0, 2, 6, 8}, {1, 3, 5, 7}};   // corners first, then edges
    for (const auto& group : order)
    {
        int free[4], count = 0;
        for (int cell : group) if (xo.getcell(cell / 3, cell % 3) == ' ') free[count++] = cell;
        if (count > 0) return free[rand() % count];
    }
    return -1;
}

bool drawTicTacToe(OLED& screen, const TicTacToe& xo)
{
    screen.OLED_clear();
    screen.OLED_rectangle(0, 2, 61, 61);
    for (int i = 1; i < 3; i++)
    {
        screen.OLED_rectangle(i * 20, 2, 1, 61, true);
        screen.OLED_rectangle(0, 2 + i * 20, 61, 1, true);
    }
    for (int row = 0; row < 3; row++)
    {
        for (int column = 0; column < 3; column++)
        {
            char cell = xo.getcell(row, column);
            if (cell == ' ')
            {
                char label = '1' + row * 3 + column;
                screen.OLED_character(column * 20 + 8,row * 20 + 9,label,1);
            }
            else
            {
                screen.OLED_character(column * 20 + 5,row * 20 + 5,cell,2);
            }
        }
    }
    char result = xo.getresult();

    if (result == ' ')
    {
        screen.OLED_text(68, 5, xo.getcurrentplayer() == 'x' ? "YOUR TURN" : "CPU TURN");
        screen.OLED_character(68, 18, xo.getcurrentplayer(), 2);
        screen.OLED_text(68, 45, "1 TO 9");
    }
    else if (result == 'd')
    {
        screen.OLED_text(68, 5, "DRAW");
    }
    else
    {
        screen.OLED_text(68, 5, result == 'x' ? "YOU WIN" : "CPU WINS");
        screen.OLED_character(68, 18, result, 2);
    }
    if (result != ' ')
    {
        drawKeySymbol(screen, 68, 40, '#');
        screen.OLED_text(76, 40, "REPLAY");
    }
    drawKeySymbol(screen, 68, 54, '*');
    screen.OLED_text(76, 54, "MENU");
    return screen.OLED_update();
}

bool playStartup(OLED& screen)
{
    const char* jokes[3][2] = {
        {"BOOTING 2 BRAIN CELLS", "ONE ALREADY QUIT"},
        {"CHECKING YOUR SKILL", "LOWER EXPECTATIONS"},
        {"IF YOU LOSE", "BLAME THE BUTTONS"}
    };
    auto start = std::chrono::steady_clock::now();
    int lastFrame = -1;
    while (true)
    {
        auto now = std::chrono::steady_clock::now();
        int elapsed = std::chrono::duration_cast< std::chrono::milliseconds>(now - start).count();
        if (elapsed >= 10000) break;

        int frame = elapsed / 100;
        if (frame == lastFrame)
        {
            usleep(5000);
            continue;
        }
        lastFrame = frame;
        int joke = elapsed / 3000;

        if (joke > 2) joke = 2;
        screen.OLED_clear();
        for (int line = 0; line < 2; line++)
        {
            int length = 0;
            while (jokes[joke][line][length] != '\0')
            {
                length++;
            }
            int x = (128 - length * 6) / 2;
            screen.OLED_text(x, 18 + line * 14, jokes[joke][line], 1);
        }
        int progress = elapsed * 116 / 9000;
        if (progress > 116) progress = 116;
        screen.OLED_rectangle(4, 54, 120, 8);
        screen.OLED_rectangle(6, 56, progress, 4, true);

        if (elapsed < 9000)
        {
            int reveal = (elapsed - joke * 3000) * 128 / 300;
            if (reveal > 128) reveal = 128;
            for (int x = reveal; x < 128; x++)
            {
                for (int y = 0; y < 50; y++)
                {
                    screen.OLED_pixel(x, y, false);
                }
            }
        }
        else
        {
            int wipe = (elapsed - 9000) * 128 / 1000;
            for (int x = 0; x < wipe; x++)
            {
                for (int y = 0; y < 64; y++)
                {
                    screen.OLED_pixel(x, y, false);
                }
            }
        }
        if (!screen.OLED_update()) return false;
    }
    screen.OLED_clear();
    return screen.OLED_update();
}

unsigned long long gameTimeMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool handleMemoryKey(MemoryGame& memory, char key, unsigned long long now, int& selectedRow, int& selectedColumn)
{
    memory.update(now);
    int progress[9];
    memory.getProgress(progress, nullptr, now);
    int phase = progress[5];
    int gridSize = progress[6];

    if (key == '#')
    {
        bool started = false;

        if (phase == 3 || phase == 4)
        {
            started = memory.nextRound(now);
        }
        else if (phase == 5)
        {
            memory.startGame(now);
            started = true;
        }

        if (started)
        {
            selectedRow = 0;
            selectedColumn = 0;
        }

        return started;
    }

    if (phase != 2)
    {
        return false;
    }

    if (key == '2' && selectedRow > 0)
    {
        selectedRow--;
        return true;
    }

    if (key == '8' && selectedRow < gridSize - 1)
    {
        selectedRow++;
        return true;
    }

    if (key == '4' && selectedColumn > 0)
    {
        selectedColumn--;
        return true;
    }

    if (key == '6' && selectedColumn < gridSize - 1)
    {
        selectedColumn++;
        return true;
    }

    if (key == '5')
    {
        return memory.selectTile(selectedRow, selectedColumn, now) != 0;
    }

    return false;
}

int main()
{
    OLED screen;

    if (!screen.OLED_init())
    {
        std::perror("OLED initialization failed");
        return 1;
    }

    if (!playStartup(screen))
    {
        std::perror("OLED startup failed");
        return 1;
    }

    int serial = openSerial("/dev/serial0");

    if (serial < 0)
    {
        std::perror("Serial");
        return 1;
    }

    TicTacToe xo;
    MemoryGame memory;
    int currentGame = 0;
    int selectedRow = 0;
    int selectedColumn = 0;
    int pot = -1;
    bool memoryChanged = false;
    int lastMemoryPhase = -1;
    unsigned long long lastMemoryFrame = 0;
    MathGame math;
    bool mathChanged = false;
    unsigned long long lastMathFrame = 0;
    int menuSelected = 0;
    int menuDrawn = -1;    // -1 = menu must be redrawn
    unsigned long long computerTime = 0;   // when the computer plays its move (0 = not waiting)

    printMenu();

    while (true)
    {
        std::string keys;
        readSerial(serial, keys, pot);

        // pot (0-1023) chooses the menu item; small dead zone so it does not flicker at the edges
        const int band = 1024 / 3;
        if (pot >= 0 && std::abs(pot - (menuSelected * band + band / 2)) > band / 2 + 15)
        {
            menuSelected = pot / band > 2 ? 2 : pot / band;
        }

        if (currentGame == 2)
        {
            memory.update(gameTimeMs());
        }

        for (char key : keys)
        {
            unsigned long long now = gameTimeMs();

            if (key == '*')
            {
                if (currentGame == 2)
                {
                    memory.exitGame();
                }

                currentGame = 0;
                menuDrawn = -1;
                printMenu();
                continue;
            }

            if (currentGame == 0)
            {
                if (key == '#')
                {
                    key = "ABC"[menuSelected];
                }

                if (key == 'A')
                {
                    xo.reset();
                    computerTime = 0;
                    currentGame = 1;
                    printTicTacToe(xo);

                    if (!drawTicTacToe(screen, xo))
                    {
                        std::perror("OLED update failed");
                        close(serial);
                        return 1;
                    }
                }
                else if (key == 'B')
                {
                    memory.startGame(now);
                    currentGame = 2;
                    selectedRow = 0;
                    selectedColumn = 0;
                    memoryChanged = true;
                    lastMemoryPhase = -1;
                }
                else if (key == 'C')
                {
                    math.startGame(now);
                    currentGame = 3;
                    mathChanged = true;
                }
                continue;
            }
            if (currentGame == 3)
            {
                if (math.pressKey(key, now))
                {
                    mathChanged = true;
                }
                continue;
            }
            if (currentGame == 2)
            {
                if (handleMemoryKey(
                    memory, key, now, selectedRow, selectedColumn))
                {
                    memoryChanged = true;
                }
                continue;
            }
            bool xoChanged = false;

            if (key == '#' && xo.getresult() != ' ')
            {
                xo.reset();
                computerTime = 0;
                xoChanged = true;
            }
            //else if (key >= '1' && key <= '9' && xo.getcurrentplayer() == 'x' && computerTime == 0)
            else if (key >= '1' && key <= '9')
            {
                int cell = key - '1';
                xoChanged = xo.playmove(cell / 3, cell % 3);

                /*if (xoChanged && xo.getresult() == ' ')
                {
                    computerTime = now + 400;   // short pause so the computer seems to think
                }*/
            }
            if (xoChanged)

            {
                printTicTacToe(xo);

                if (!drawTicTacToe(screen, xo))
                {
                    std::perror("OLED update failed");
                    close(serial);
                    return 1;
                }
            }
        }

        if (currentGame == 2)
        {
            unsigned long long now = gameTimeMs();
            memory.update(now);
            int progress[9];
            memory.getProgress(progress, nullptr, now);
            if (memoryChanged || progress[5] != lastMemoryPhase ||
                now - lastMemoryFrame >= 100)
            {
                if (!drawMemoryGame(
                    screen, memory, now, selectedRow, selectedColumn))
                {
                    std::cerr << "Memory display update failed\n";
                    close(serial);
                    return 1;
                }
                memoryChanged = false;
                lastMemoryPhase = progress[5];
                lastMemoryFrame = gameTimeMs();
            }
        }
        if (currentGame == 1 && computerTime != 0 && gameTimeMs() >= computerTime)
        {
            computerTime = 0;
            int cell = computerMove(xo);

            if (cell >= 0 && xo.playmove(cell / 3, cell % 3))
            {
                printTicTacToe(xo);

                if (!drawTicTacToe(screen, xo))
                {
                    std::perror("OLED update failed");
                    close(serial);
                    return 1;
                }
            }
        }

        if (currentGame == 3)
        {
            unsigned long long now = gameTimeMs();
            math.update(now);
            if (mathChanged || now - lastMathFrame >= 100)   // timer bar needs regular redraws
            {
                if (!drawMathGame(screen, math, now))
                {
                    std::cerr << "Math display update failed\n";
                    close(serial);
                    return 1;
                }
                mathChanged = false;
                lastMathFrame = gameTimeMs();
            }
        }

        if (currentGame == 0 && menuDrawn != menuSelected)
        {
            if (!drawMenu(screen, menuSelected))
            {
                std::cerr << "Menu display update failed\n";
                close(serial);
                return 1;
            }
            menuDrawn = menuSelected;
        }
        usleep(5000);
    }
}
