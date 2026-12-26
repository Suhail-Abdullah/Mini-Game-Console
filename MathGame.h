#ifndef MATH_GAME_H
#define MATH_GAME_H
//don't forget that time in this file is in milliseconds
// Keys: 0-9 type the answer, D deletes a digit, # submits / next question / replay
// Every 3 correct answers = next level: bigger numbers, new operations (+ - x /), less time
// A wrong answer or running out of time costs a life, 3 lives per game
class MathGame
{
public:
    MathGame();

    void startGame(unsigned long long now);
    void update(unsigned long long now);          // checks the timer
    bool pressKey(char key, unsigned long long now);  // returns true if something changed

    // 0 = answering, 1 = correct, 2 = wrong, 3 = time up, 4 = game over
    int getPhase() const { return phase; }
    int getLevel() const { return level; }
    int getLives() const { return lives; }
    int getScore() const { return score; }
    int getAnswer() const { return answer; }
    const char* getQuestion() const { return question; }  // e.g. "12+7="
    const char* getTyped() const { return typed; }
    int getTimeLeft(unsigned long long now) const;        // 0 to 100 (percent)

private:
    char question[16];
    char typed[6];
    int answer, level, lives, score, phase;
    unsigned long long deadline, timeLimit;

    void newQuestion(unsigned long long now);
    void loseLife(int reason);
};

#endif
