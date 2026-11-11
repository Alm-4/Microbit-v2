# Assignment 2 Microbit v2 Tetris

## Building

Follow the microbit v2 [build instructions](https://github.com/lancaster-university/microbit-v2-samples) listed under 'Building', replacing `src/main.cpp` with `tetris.cpp`. Flash the generated .hex file onto the microbit v2.

`tetris.cpp` uses doxygen style comments. Documentation for the file can be generated using [doxygen](https://www.doxygen.nl/index.html) with:

```
doxygen -g
doxygen
```
Making sure to change the `EXTRACT_ALL` tag in the generated Doxyfile to YES: `EXTRACT_ALL = NO` => `EXTRACT_ALL = YES`. (The documentation isn't that helpful though).

## Controls

- Button A - Move the current piece left
- Button B - Move the current piece right
- Buttons A & B together - Rotate the current piece

## Serial output

The device sends a serial text message when:
- When a line is cleared sending the total number of lines cleared
- When a "tetris" occurs where two lines are cleared with a single block
- When the game speed increases
- When the game ends sending the total number of lines cleared 
- When a new game starts

## Features added

- Tetris effect     - A "tetris" where 2 lines are cleared with a single piece plays a sound.
- Speed increase    - The piece drop speed can increase twice during a game: once after 4 or more lines are cleared and again after 10 or more lines are cleared.