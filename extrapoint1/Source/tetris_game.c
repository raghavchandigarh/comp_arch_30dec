#include <stdlib.h>

// --- TETRIS CONSTANTS ---
#define ROWS 20
#define COLS 10

// --- GLOBAL VARIABLES (Spec 3 & 1) ---
// The game board: 0 = Empty, 1-7 = Occupied by a color
volatile int board[ROWS][COLS];

// 7 Shapes x 4 Rotations x 4 Rows x 4 Cols
// 1 = Block part, 0 = Empty space
const int TETROMINOES[7][4][4][4] = {
    // 0: I-Shape (Cyan)
    {
        {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, // Rot 0
        {{0,0,1,0}, {0,0,1,0}, {0,0,1,0}, {0,0,1,0}}, // Rot 90
        {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, // Rot 180
        {{0,0,1,0}, {0,0,1,0}, {0,0,1,0}, {0,0,1,0}}  // Rot 270
    },
    // 1: O-Shape (Yellow) - Doesn't rotate effectively
    {
        {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}
    },
    // 2: T-Shape (Purple)
    {
        {{0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}, // T pointing up
        {{0,1,0,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}}, // T pointing right
        {{0,0,0,0}, {1,1,1,0}, {0,1,0,0}, {0,0,0,0}}, // T pointing down
        {{0,1,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0}}  // T pointing left
    },
    // 3: J-Shape (Blue)
    {
        {{1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,1,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}},
        {{0,0,0,0}, {1,1,1,0}, {0,0,1,0}, {0,0,0,0}},
        {{0,1,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,0,0}}
    },
    // 4: L-Shape (Orange)
    {
        {{0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,0,0}, {0,1,0,0}, {0,1,1,0}, {0,0,0,0}},
        {{0,0,0,0}, {1,1,1,0}, {1,0,0,0}, {0,0,0,0}},
        {{1,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}}
    },
    // 5: S-Shape (Green)
    {
        {{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}},
        {{0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0}},
        {{1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0}}
    },
    // 6: Z-Shape (Red)
    {
        {{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
        {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}},
        {{0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0}},
        {{0,1,0,0}, {1,1,0,0}, {1,0,0,0}, {0,0,0,0}}
    }
};

// Current Piece State
int current_x = 3;
int current_y = 0;
int current_shape = 0;
int current_rotation = 0;

// --- LOGIC FUNCTIONS ---

// Returns 1 if collision detected, 0 if safe
int CheckCollision(int shape_idx, int rot, int test_x, int test_y) {
    for(int r = 0; r < 4; r++) {
        for(int c = 0; c < 4; c++) {
            if(TETROMINOES[shape_idx][rot][r][c] != 0) {
                int board_row = test_y + r;
                int board_col = test_x + c;

                // 1. Check Walls and Floor
                if (board_col < 0 || board_col >= COLS || board_row >= ROWS) {
                    return 1; 
                }

                // 2. Check overlap with existing blocks
                // We only check if the row is >= 0 (inside the board)
                if (board_row >= 0 && board[board_row][board_col] != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Global score variables
int score = 0;
int lines_cleared_total = 0;

// Freezes the current piece into the board array
void LockTetromino() {
    for(int r = 0; r < 4; r++) {
        for(int c = 0; c < 4; c++) {
            if(TETROMINOES[current_shape][current_rotation][r][c] != 0) {
                int board_row = current_y + r;
                int board_col = current_x + c;
                
                if(board_row >= 0 && board_row < ROWS && board_col >= 0 && board_col < COLS) {
                    // Store the color/ID of the shape in the grid
                    board[board_row][board_col] = current_shape + 1; 
                }
            }
        }
    }
    score += 10; // Spec 9: 10 points for placement
}

// Scans for full lines and removes them
void RemoveFullLines() {
    int lines_this_turn = 0;

    for (int r = ROWS - 1; r >= 0; r--) { 
        int is_full = 1;
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == 0) {
                is_full = 0;
                break;
            }
        }

        if (is_full) {
            lines_this_turn++;
            // Shift rows down
            for (int k = r; k > 0; k--) {
                for (int c = 0; c < COLS; c++) {
                    board[k][c] = board[k-1][c];
                }
            }
            // Clear top row
            for (int c = 0; c < COLS; c++) {
                board[0][c] = 0;
            }
            r++; // Check the same row index again since new blocks fell into it
        }
    }

    // Scoring (Spec 9)
    lines_cleared_total += lines_this_turn;
    if (lines_this_turn == 1) score += 110;      // 100 + 10 (already added)
    else if (lines_this_turn == 2) score += 210; // 200 + 10
    else if (lines_this_turn == 3) score += 310; // 300 + 10
    else if (lines_this_turn == 4) score += 610; // 600 (Tetris) + 10
}

// --- GAME CONTROL FUNCTIONS ---

// Game States
#define STATE_RESET   0
#define STATE_PLAYING 1
#define STATE_PAUSED  2
#define STATE_GAMEOVER 3

int game_state = STATE_RESET; // Starts in reset/paused state (Spec 2)

// Spawn a new random piece at the top
void SpawnNewPiece() {
    current_x = 3;  // Center horizontally
    current_y = 0;  // Top of the board
    current_shape = rand() % 7;     // Random shape 0-6
    current_rotation = rand() % 4;  // Random rotation 0-3
    
    // Spec 10: Check if the new piece overlaps immediately (Game Over)
    if (CheckCollision(current_shape, current_rotation, current_x, current_y)) {
        game_state = STATE_GAMEOVER;
    }
}

// Reset everything for a new game
void ResetGame() {
    // Clear board
    for(int r=0; r<ROWS; r++) {
        for(int c=0; c<COLS; c++) {
            board[r][c] = 0;
        }
    }
    score = 0;
    lines_cleared_total = 0;
    game_state = STATE_PLAYING; // Or PAUSED, depending on how you want to start
    SpawnNewPiece();
}

// The main function called every 1 second by the Timer
void UpdateGame() {
    if (game_state != STATE_PLAYING) return;

    // Try moving down by 1
    if (CheckCollision(current_shape, current_rotation, current_x, current_y + 1) == 0) {
        current_y++; // Safe to move
    } 
    else {
        // Hit something! Lock it.
        LockTetromino();
        
        // Check for full lines (Spec 8)
        RemoveFullLines();
        
        // Spawn next piece (Spec 4)
        SpawnNewPiece();
    }
}