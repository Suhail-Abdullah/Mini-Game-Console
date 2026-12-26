#ifndef TICTACTOE_H_INCLUDED
#define TICTACTOE_H_INCLUDED

class TicTacToe
{
public:
    TicTacToe();
    void reset();
    char getresult() const;
    bool playmove(unsigned int row,unsigned int column);
    char getcell(unsigned int row, unsigned int column) const;
    char getcurrentplayer() const;
private:
    char board[3][3];
    char currentplayer = 'x';
};


#endif // TICTACTOE_H_INCLUDED
