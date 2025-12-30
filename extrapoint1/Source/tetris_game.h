#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

// Expose constants
#define ROWS 20
#define COLS 10

// Expose states
#define STATE_RESET   0
#define STATE_PLAYING 1
#define STATE_PAUSED  2
#define STATE_GAMEOVER 3

// Expose variables so main.c can draw them
extern volatile int board[ROWS][COLS];
extern int current_x;
extern int current_y;
extern int current_shape;
extern int current_rotation;
extern int game_state;
extern int score;
extern int lines_cleared_total;
extern const int TETROMINOES[7][4][4][4];

// Expose functions
void ResetGame(void);
void UpdateGame(void);
int CheckCollision(int shape_idx, int rot, int test_x, int test_y);
void LockTetromino(void);
void RemoveFullLines(void);

#endif