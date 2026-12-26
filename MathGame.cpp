#include "MathGame.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

MathGame::MathGame()
{
    question[0] = 0;
    typed[0] = 0;
    answer = 0; level = 1; lives = 3; score = 0; phase = 4;
    deadline = 0; timeLimit = 1;
}

void MathGame::startGame(unsigned long long now)
{
    static bool randomSeeded = false;
    if (!randomSeeded) { srand((unsigned int)time(0)); randomSeeded = true; }

    level = 1;
    lives = 3;
    score = 0;
    newQuestion(now);
}

void MathGame::newQuestion(unsigned long long now)
{
    // level 1: +   level 2: + -   level 3-4: + - x   level 5+: + - x /
    int operations = level < 2 ? 1 : level < 3 ? 2 : level < 5 ? 3 : 4;
    int op = rand() % operations;
    int biggest = 10 * level;
    int a, b;

    if (op == 0)        // +
    {
        a = 1 + rand() % biggest; b = 1 + rand() % biggest; answer = a + b;
    }
    else if (op == 1)   // - (never negative)
    {
        a = 1 + rand() % biggest; b = 1 + rand() % biggest;
        if (b > a) { int t = a; a = b; b = t; }
        answer = a - b;
    }
    else if (op == 2)   // x
    {
        a = 2 + rand() % (level + 3); b = 2 + rand() % 8; answer = a * b;
    }
    else                // / (always a whole answer)
    {
        b = 2 + rand() % 8; answer = 2 + rand() % (level + 3); a = b * answer;
    }
    snprintf(question, sizeof(question), "%d%c%d=", a, "+-x/"[op], b);

    typed[0] = 0;
    timeLimit = 10000 - (level - 1) * 1000;   // 10 s, then 1 s less per level
    if (timeLimit < 4000) timeLimit = 4000;   // never below 4 s
    deadline = now + timeLimit;
    phase = 0;
}

void MathGame::loseLife(int reason)
{
    lives--;
    phase = lives > 0 ? reason : 4;
}

void MathGame::update(unsigned long long now)
{
    if (phase == 0 && now >= deadline) loseLife(3);  // time up
}

bool MathGame::pressKey(char key, unsigned long long now)
{
    update(now);

    if (phase != 0)   // result screen: # continues
    {
        if (key != '#') return false;
        if (phase == 4) startGame(now);
        else newQuestion(now);
        return true;
    }

    int length = strlen(typed);
    if (key >= '0' && key <= '9' && length < 5)
    {
        typed[length] = key;
        typed[length + 1] = 0;
        return true;
    }
    if (key == 'D' && length > 0)
    {
        typed[length - 1] = 0;
        return true;
    }
    if (key == '#' && length > 0)
    {
        if (atoi(typed) == answer)
        {
            score++;
            level = 1 + score / 3;
            phase = 1;
        }
        else loseLife(2);
        return true;
    }
    return false;
}

int MathGame::getTimeLeft(unsigned long long now) const
{
    if (phase != 0 || now >= deadline) return 0;
    return (int)((deadline - now) * 100 / timeLimit);
}
