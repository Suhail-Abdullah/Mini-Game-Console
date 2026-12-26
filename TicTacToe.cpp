#include "TicTacToe.h"

TicTacToe::TicTacToe(){reset();}
void TicTacToe::reset()
{
    for (int i = 0; i<3;i++){
        for (int j = 0; j<3; j++){
            board[i][j] = ' ';
        }
    }
    currentplayer = 'x';
}
char TicTacToe::getresult() const
{
    for (int i = 0; i < 3; i++) {
        if ((board[i][0] != ' ') && (board[i][0] == board[i][1]) && (board[i][1] == board[i][2])) return board[i][0];
        else if ((board[0][i] != ' ') && (board[0][i] == board[1][i]) && (board[1][i] == board[2][i])) return board[0][i];
    }

    if ((board[0][0] != ' ') && (board[0][0] == board[1][1]) && (board[1][1] == board[2][2])) return board[0][0];
    else if ((board[0][2] != ' ') && (board[0][2] == board[1][1]) && (board[1][1] == board[2][0])) return board[0][2];

    for (int i = 0; i < 9; i++) {
        if (board[i / 3][i % 3] == ' ') return ' ';
    }

    return 'd';
}
bool TicTacToe::playmove(unsigned int row,unsigned int column)
{
    if ((row>=3) || (column>=3)) return false;
    if (getresult() != ' ') return false;
    if (board[row][column] != ' ') return false;
    board[row][column] = currentplayer;
    if(getresult()== ' ') currentplayer = (currentplayer == 'x') ? 'o' : 'x';
    return true;

}
char TicTacToe::getcurrentplayer() const{
    return currentplayer;
}
char TicTacToe::getcell(unsigned int row, unsigned int column) const{
    if ((row>=3) || (column>=3)) return '?';
    return board[row][column];
}
