#include "MemoryGame.h"
#include <stdlib.h>
#include <time.h>

MemoryGame::MemoryGame()
{
    clearBoard();
}

void MemoryGame::startGame(unsigned long long now)
{
    totalFailedRounds = 0;
    // seed once so starting another game does not restart the random sequence
    static bool randomSeeded = false;
    if (!randomSeeded)
    {
        srand((unsigned int)time(0));
        randomSeeded = true;
    }

    progress[0] = 0;  // easy
    progress[1] = 1;  // round 1
    progress[2] = 0;  // correct selections
    progress[3] = 0;  // mistakes
    progress[4] = 0;  // Consecutive failures
    progress[5] = 0;  // idle until prepareRound() starts showing

    for (int index = 0; index < 3; index++)
        scores[index] = 0;

    prepareRound(now);
}

void MemoryGame::exitGame()
{
    progress[5] = 0;  //game completed
    progress[2] = 0; //clear correct slected tiles
    clearBoard();
    for (int index = 0; index < 3; index++)
        timing[index] = 0; //clear all timestamps and recorded durations
    // keep scores available and the main console handles returning to its menu
}

void MemoryGame::update(unsigned long long now)
{
    if (progress[5] == 1 && now - timing[0] >= durations[0])//if showing and now-startpatterntimestamp is greater than
    {
        progress[5] = 2;  //selecting phase
        timing[1] = now; //record timestamp of answering
    }
}
// player actions
int MemoryGame::selectTile(int row, int column, unsigned long long now)
{
    update(now);
    if (progress[5] != 2) return 0;//ignore any input if not in selecting (answering) phase

    //rejecting input for invalid rows and columns
    if (row < 0 || column < 0|| row >= difficultySettings[progress[0]][0]|| column >= difficultySettings[progress[0]][0])return 0;

    //already selected tiles rejection
    if (tiles[row][column] == 2) return 0;

    //target tiles are selected
    if (tiles[row][column] == 1)
    {
        tiles[row][column] = 2;//make this tile revealed(correct selection)
        progress[2]++; //increase correct selections
        if (progress[2] == difficultySettings[progress[0]][1]+ progress[1] - 1)finishRound(true, now);
        return 1;  //correct including the final correct selection
    }
    tiles[row][column] = 3;//revealed tiles
    wrongStarted[row][column] = now;//record timestamp of every wrong tile
    progress[3]++;//increase mistakes

    if (progress[3] == 3) finishRound(false, now);//3 mistakes so round failed

    return 2;  //wrong including the selection that fails the round
}

bool MemoryGame::nextRound(unsigned long long now)
{
    if (progress[5] != 3 && progress[5] != 4)
    {
        return false;
    }

    if (progress[5] == 3 && progress[3] == 0)
    {
        if (progress[1] < 3)
        {
            progress[1]++;
        }
        else if (progress[0] < 2)
        {
            progress[0]++;
            progress[1] = 1;
        }
    }
    else if (progress[5] == 4 && progress[4] >= 2)
    {
        if (progress[1] > 1)
        {
            progress[1]--;
        }
        else if (progress[0] > 0)
        {
            progress[0]--;
            progress[1] = 3;
        }
    }

    prepareRound(now);
    return true;
}
// Round setup and scoring
void MemoryGame::clearBoard()
{
    for (int row = 0; row < 5; row++)
        for (int column = 0; column < 5; column++)
        {
            tiles[row][column] = 0;
            wrongStarted[row][column] = 0;
        }
}

void MemoryGame::prepareRound(unsigned long long now)
{
    clearBoard();
    progress[2] = 0; //clear correct selected tiles
    progress[3] = 0; //clear mistake
    timing[0] = now; //start pattern timestamp
    timing[1] = 0; //clear start of answering timestamp
    timing[2] = 0; //clear total time for round

    int count = 0;
    //                                difficulty  tiles round
    while (count < difficultySettings[progress[0]][1] + progress[1] - 1)
    {
        int row = rand() % difficultySettings[progress[0]][0];
        int column = rand() % difficultySettings[progress[0]][0];

        if (tiles[row][column] == 0) //if empty...
        {
            tiles[row][column] = 1;//...let it be a target
            count++;
        }
    }

    progress[5] = 1;  // show tiles or showwing
    // no bonus inteference
}

void MemoryGame::finishRound(bool successful, unsigned long long now)
{
    timing[2] = now - timing[1]; //time took to answer this round
    scores[1] = 0; //clear last finished round points
    scores[2] = 0; //clear last finished round bonus

    if (!successful)
    {
        progress[4]++;
        totalFailedRounds++;

        if (totalFailedRounds >= 3)
        {
            progress[5] = 5;
        }
        else
        {
            progress[5] = 4;
        }

        return;
    }
    progress[4] = 0; //clear the mistakes
    scores[1] = difficultySettings[progress[0]][2];//score based on difficulty and max points

    //fast answer bonus logic
    if (difficultySettings[progress[0]][3] > 0)
    {
        double referenceTime = (difficultySettings[progress[0]][1] + progress[1] - 1) * 1000.0;//
        //bonus formula
        scores[2] = (unsigned long long)((difficultySettings[progress[0]][3] * referenceTime) / (referenceTime + timing[2]));
    }
    scores[0] = scores[0] + scores[1] + scores[2];//total game score
    progress[5] = 3;  // round is completed
    if ((progress[0] == 2) && (progress[1] == 3) && (progress[3] == 0))progress[5] = 5;//if difficulty hard & final round & no mistakes finish the game
}

// outputs for the console/display code
void MemoryGame::getBoard(int board[5][5], unsigned long long now)
{
    if (board == 0)return;
    //
    for (int row = 0; row < 5; row++)
        for (int column = 0; column < 5; column++)
        {
            if ((row >= difficultySettings[progress[0]][0])|| (column >= difficultySettings[progress[0]][0]))board[row][column] = 0; //invalid/inactive
            else if ((progress[5] == 1) && (tiles[row][column] == 1)|| (tiles[row][column] == 2)) board[row][column] = 2;  // reveal it
            else if ((tiles[row][column] == 3) && ((now - wrongStarted[row][column]) < durations[1])) board[row][column] = 3; //wrong
            else
                board[row][column] = 1;  //hidden
        }
}

void MemoryGame::getProgress(int* values, unsigned long long* times,unsigned long long now)
{
    if (values != 0)
    {
        for (int index = 0; index < 6; index++)
            values[index] = progress[index];
        values[6] = difficultySettings[progress[0]][0];
        values[7] = difficultySettings[progress[0]][1] + progress[1] - 1;
        values[8] = 3 - progress[3];
    }

    if (times != 0)
    {
        for (int index = 0; index < 3; index++) times[index] = timing[index];
        if (progress[5] == 2) times[2] = now - timing[1];
    }
}

void MemoryGame::getScore(unsigned long long* output)
{
    if (output == 0)
        return;

    for (int index = 0; index < 3; index++)
        output[index] = scores[index];
}

int MemoryGame::getFailedRounds() const
{
    return totalFailedRounds;
}
