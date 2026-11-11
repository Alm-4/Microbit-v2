/**
 * @file tetris.cpp
 * Tetris for the Microbit v2
 */
#include <cstdlib>
#include <cstring>
#include "MicroBit.h"

// Speeds
static const int FAST  = 300;
static const int MED   = 600;
static const int SLOW  = 1000;
static const int LINES_FOR_FAST = 10;
static const int LINES_FOR_MED  = 4;
// Other constants
static const int NUM_BRICKS = 4;
static const int ROWS = 4;
static const int COLS = 5;
static const int START_X = 2;
static const int START_Y = 0;
static const int GAME_OVER_SLEEP = 600;
static const int MAX_BRIGHTNESS = 255;
// Game speed
static int sleep_time = SLOW;
// Current piece
static int brick[2][2];
// Current piece's top left coords
static int x = 2;
static int y = 0;
// Game stats
static int total_lines = 0;
static bool game_over = false;
static MicroBit uBit;
static ManagedString data;
/** 5x5 game grid including a border */
static int grid[6][7] = {
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1}
};
/** Available 2x2 piece shapes */
static const int BRICKS[NUM_BRICKS][2][2] = {
    {{9, 9}, {9, 0}},
    {{9, 9}, {0, 9}},
    {{9, 9}, {9, 9}},
    {{9, 9}, {0, 0}}
};


/**
 * Set a single LED's brightness in the game grid
 * @param row Grid row
 * @param col Grid coloum
 * @param value Brightness value. Any value greater
 * than 1 is drawn at full brightness
 */
void drawCell(int row, int col, int value){
    if (value > 0){
        value = MAX_BRIGHTNESS;
    }
    if (row >= 0 && row <= ROWS && col >= 1 && col <= COLS){
        uBit.display.image.setPixelValue(col - 1, row, value);
    }
}


/** Draw the current piece's filled cells onto the grid */
void displayB(){
    for (int r = 0; r < 2; r++){
        for (int c = 0; c < 2; c++){
            if (brick[r][c] > 0){
                drawCell(y + r, x + c, brick[r][c]);
            }
        }
    }
}


/** Redraw the current piece with the underlying grid to erase it */
void hideB(){
    for (int r = 0; r < 2; r++){
        for (int c = 0; c < 2; c++){
            drawCell(y + r, x + c, grid[y + r][x + c]);
        }
    }
}


/**
 * Check whether a piece can be placed in the given coords
 * @param x Target grid column.
 * @param y Target grid row.
 * @param b The 2x2 piece to test.
 * @return true if none of the piece's filled cells overlap a filled grid cell
 */
bool canPlace(int bx, int by, int b[2][2]){
    for (int r = 0; r < 2; r++){
        for (int c = 0; c < 2; c++){
            if (b[r][c] > 0 && grid[by + r][bx + c] > 0){
                return false;
            }
        }
    }
    return true;
}


/**
 * Pick a new random piece and spawn it at the top of the board.
 * @return true if the new piece has room to spawn otherwise return false
 */
bool newB(){
    memcpy(brick, BRICKS[uBit.random(NUM_BRICKS)], sizeof(brick));
    x = START_X;
    y = START_Y;
    return canPlace(x, y, brick);
}


/** Copy the current piece's filled cells into the grid */
void lockB(){
    for (int r = 0; r < 2; r++){
        for (int c = 0; c < 2; c++){
            if (brick[r][c] > 0){
                grid[y + r][x + c] = brick[r][c];
            }
        }
    }
}


/**
 * Rotate the current piece 90 degrees if possible.
 * @param e Unused
 */
void rotate(MicroBitEvent e){
    int rotated[2][2] = {
        {brick[1][0], brick[0][0]},
        {brick[1][1], brick[0][1]}
    };
    if (!game_over && canPlace(x, y, rotated)){
        hideB();
        memcpy(brick, rotated, sizeof(brick));
        displayB();
    }
}


/**
 * Send serial data stored in the 'data' variable
 */
void sendSerial(){
    while (1){
        if (data.length() > 0){
            ManagedString data_copy = data;
            data = "";
            uBit.serial.send(data_copy);
        }
        uBit.sleep(20);
    }
}


/**
 * Move the current piece one column left if possible.
 * @param e Unused
 */
void moveBLeft(MicroBitEvent e){
    if (!game_over && canPlace(x - 1, y, brick)){
        hideB();
        x--;
        displayB();
    }
}


/**
 * Move the current piece one column right if possible.
 * @param e Unused
 */
void moveBRight(MicroBitEvent e){
    if (!game_over && canPlace(x + 1, y, brick)){
        hideB();
        x++;
        displayB();
    }
}


/**
 * Detect and clear any full rows shifting above rows down.
 * Increase the game speed after certain numbers of rows
 * are cleared
 */
void fullLine(){
    int num_removed = 0;
    bool removed = false;
    for (int i = ROWS; i >= 0; i--){
        bool full = true;
        // Check if each row is full
        for (int j = 1; j <= COLS; j++){
            if (grid[i][j] == 0){
                full = false;
            }
        }
        if (full){
            // Move above rows down. Removes the full row
            for (int k = i; k > 0; k--){
                memcpy(grid[k], grid[k - 1], sizeof(grid[k]));
            }
            for (int m = 1; m <= COLS; m++){
                grid[0][m] = 0;
            }
            num_removed++;
            total_lines++;
            removed = true;
            i++;    // Check the same row again since rows above are moved into it
        }
    }
    if (removed){
        // Redraw the grid
        for (int r = 0; r <= ROWS; r++){
            for (int c = 1; c <= COLS; c++){
                drawCell(r, c, grid[r][c]);
            }
        }

        data = ManagedString("Lines: ") + ManagedString(total_lines);
        // Play sound on a "tetris" when 2 lines are cleared at once
        if (num_removed >= 2){
            uBit.audio.soundExpressions.playAsync("happy");
            data = data + ManagedString(" Tetris!");
        }

        // Increase speed as more lines are cleared
        if (total_lines >= LINES_FOR_FAST && sleep_time != FAST){
            sleep_time = FAST;
            data = data + ManagedString(" Game speed increased");
        }
        else if (total_lines >= LINES_FOR_MED && sleep_time != MED){
            sleep_time = MED;
            data = data + ManagedString(" Game speed increased");
        }

        data = data + ManagedString("\r\n");
    }
}



/**
 * Spawn a piece and move it down while checking if the game is over
 */
void gameLoop(){
    data = ManagedString("New game\r\n");
    newB();
    displayB();
    while (!game_over){
        uBit.sleep(sleep_time);
        // Move the current piece down a row
        if (canPlace(x, y + 1, brick)){
            hideB();
            y++;
            displayB();
        } else {
            // At the top of the grid
            lockB();
            fullLine();
            if (newB()){
                displayB();
            } else {
                game_over = true;
                // Show the game is over
                if (uBit.display.image.getPixelValue(START_X - 1, START_Y) == 0 && uBit.display.image.getPixelValue(START_X, START_Y) == 0){
                    drawCell(START_Y, START_X, MAX_BRIGHTNESS);
                    drawCell(START_Y, START_X + 1, MAX_BRIGHTNESS);
                }
                uBit.sleep(GAME_OVER_SLEEP);
                break;
            }
        }
    }
    // Send and display game over stats
    data = ManagedString("Game Over Lines: ") + ManagedString(total_lines) + "\r\n";
    uBit.display.clear();
    uBit.sleep(GAME_OVER_SLEEP);
    uBit.display.scroll(ManagedString("Lines: ") + ManagedString(total_lines));
    uBit.reset();
}


/**
 * Initialize and start the game
 */
int main(void){
    uBit.init();

    uBit.messageBus.listen(DEVICE_ID_BUTTON_A, DEVICE_BUTTON_EVT_CLICK, moveBLeft);
    uBit.messageBus.listen(DEVICE_ID_BUTTON_B, DEVICE_BUTTON_EVT_CLICK, moveBRight);
    uBit.messageBus.listen(DEVICE_ID_BUTTON_AB, DEVICE_BUTTON_EVT_CLICK, rotate);

    create_fiber(sendSerial);
    create_fiber(gameLoop);
    release_fiber();
    return 0;
}