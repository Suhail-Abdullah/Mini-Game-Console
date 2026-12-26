#ifndef MEMORY_GAME_H
#define MEMORY_GAME_H
//don't forget that time in this file is in milliseconds
class MemoryGame
{
public:
    const char* const difficultyNames[3] = {"Easy", "Medium", "Hard"};
    const char* const phaseNames[6] = {"Idle", "Showing", "Selecting","Round complete", "Round failed", "Game complete"};
    const char* const tileNames[4] = {"Invalid", "Hidden", "Revealed", "Wrong"};
    const char* const resultNames[3] = {"Ignored", "Correct", "Wrong"};

    MemoryGame();

    void startGame(unsigned long long now);
    void exitGame();
    void update(unsigned long long now);
    // Returns: 0 = ignored, 1 = correct, 2 = wrong
    // Completion and failure are reported by the phase, not this return value
    int selectTile(int row, int column, unsigned long long now);
    bool nextRound(unsigned long long now);

    // Output: 0 = invalid/inactive, 1 = hidden, 2 = revealed, 3 = wrong
    // This fills all 25 entries, including the unused part of a smaller grid
    void getBoard(int board[5][5], unsigned long long now);
    // values must have room for 9 ints
    // [0] difficulty, [1] round, [2] correct selections, [3] mistakes,
    // [4] consecutive failures, [5] phase, [6] grid size,
    // [7] target count, [8] attempts remaining
    // times must have room for 3 unsigned long long values
    // [0] pattern start, [1] answer start, [2] answer duration
    // Duration increases while selecting, then freezes when the round ends
    // Pass 0 for either output pointer if that output is not needed
    void getProgress(int* values, unsigned long long* times,unsigned long long now);

    // Output must have room for 3 unsigned long long values
    // [0] total score, [1] last finished round's points, [2] its bonus
    // The last round's values stay available while the next round is played
    void getScore(unsigned long long* output);

    int getFailedRounds() const;

private:
    // Each row grid size, first-round targets, round points, maximum allowed bonus
    int difficultySettings[3][4] = {{3, 3, 100,   0},{4, 5, 200, 100},{5, 7, 300, 200}};
    // [0] pattern display duration, [1] wrong-tile flash duration (ms)
    unsigned long long durations[2] = {3000, 450};
    // Internal contents: 0 = empty, 1 = target, 2 = selected, 3 = wrong
    // These are game contents, not the display values returned by getBoard()
    int tiles[5][5];
    unsigned long long wrongStarted[5][5];
    // [0] difficulty, [1] round, [2] correct selections,
    // [3] mistakes, [4] consecutive failures, [5] phase
    int progress[6] = {0, 1, 0, 0, 0, 0};
    // [0] total score, [1] last round's points, [2] last round's bonus
    unsigned long long scores[3] = {0, 0, 0};
    // [0] pattern start, [1] answer start, [2] finished answer duration
    unsigned long long timing[3] = {0, 0, 0};
    int totalFailedRounds = 0;//for the full three failed rounds to fail the whole game(game over)

    void clearBoard();
    void prepareRound(unsigned long long now);
    void finishRound(bool successful, unsigned long long now);
};

#endif
