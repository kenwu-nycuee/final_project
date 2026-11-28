// pacman.cpp -- Final Project: Pac-Man (template)
//
// Build:  g++ -std=c++17 -Wall -o pacman pacman.cpp
// Run:    ./pacman              (uses maze.txt)
//         ./pacman other.txt    (uses another maze file)
//
// How to use this template:
//   This file is a suggested structure of the game. Complete every function
//   marked "TODO", following the steps in order (Step 1 to Step 5). The file
//   compiles and runs at every step, so you can build and test your game
//   after each function you finish.
//
//   main() at the bottom of this file is complete. It declares all the
//   variables of the game and passes them to your functions. Read it to see
//   when each of your functions is called.
//
//   The template is only a suggestion. You may change any part of this file
//   (or terminal.h), add your own functions, or write the program in your own
//   way, as long as the game works correctly.

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include "terminal.h"

using namespace std;

// ======================================================================
// Constants (given)
// ======================================================================
const int ROWS = 21;          // every maze has exactly 21 rows
const int COLS = 19;          // and exactly 19 columns
const int MAX_GHOSTS = 4;     // at most 4 ghosts ('G') in a maze

const int START_LIVES = 3;
const int DOT_SCORE = 10;     // points for eating one dot
const int PP_SCORE = 50;      // points for eating one power pellet
const int GST_SCORE = 200;    // points for eating one blue ghost
const int STEP_MS = 150;      // length of one game step, in milliseconds
const int PP_MS = 6000;       // length of one power pellet

// Directions. DR[d] and DC[d] are the row and column change of one step in
// direction d, so the cell next to (r, c) in direction d is (r + DR[d], c + DC[d]).
const int DIRS = 4;
const int NO_DIR = -1;
const int UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3;
const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};
const int OPPOSITE[4] = {DOWN, UP, RIGHT, LEFT};   // OPPOSITE[d] is the reverse of d

// ======================================================================
// Step 1: load the maze and draw it
// After this step, the maze, Pac-Man and the ghosts appear on the screen.
// (Nothing moves yet. Press Ctrl+C to stop the program.)
// ======================================================================

// Reads the maze file into maze and finds the starting cells.
// Returns false if the file cannot be opened or does not contain 21 lines
// of 19 characters; returns true otherwise.
bool loadMaze(string filename, char maze[ROWS][COLS],
              int& pacStartRow, int& pacStartCol,
              int ghostStartRow[], int ghostStartCol[], int& numGhosts,
              int& dotsLeft) {
    // TODO:
    // 1. Open the file with an ifstream. If it cannot be opened, return false.
    // 2. Set numGhosts and dotsLeft to 0.
    // 3. Read ROWS lines with getline(). If the file has fewer than ROWS lines,
    //    or a line does not have exactly COLS characters, return false.
    //    (If a line ends with '\r', the file was saved on Windows: remove the
    //    '\r' before checking the length.)
    // 4. Copy every character of row r into maze[r][0 .. COLS-1]. While doing
    //    so:
    //    - 'P': save (r, c) in pacStartRow and pacStartCol, and store ' ' in
    //           the maze instead.
    //    - 'G': save (r, c) in ghostStartRow[numGhosts] and
    //           ghostStartCol[numGhosts], add 1 to numGhosts, and store ' ' in
    //           the maze instead. Ignore any ghost after the first MAX_GHOSTS.
    //    - '.' or 'o': add 1 to dotsLeft.
    // 5. Return true.

    ifstream gameMap;
    gameMap.open(filename);

    if (gameMap.fail()){
        return false;
    }

    numGhosts = 0, dotsLeft = 0;

    int row = 0;

    string newLine;

    while (getline(gameMap, newLine)){
        if (!newLine.empty() && newLine.back() == '\r'){
            newLine.pop_back();
        }

        if (newLine.size() != COLS){
            return false;
        }

        for (int col = 0; col < newLine.size(); col++){
            maze[row][col] = newLine[col];
            if (newLine[col] == '.' || newLine[col] == 'o'){
                dotsLeft++;
            } else if (newLine[col] == 'G' && numGhosts < MAX_GHOSTS){
                maze[row][col] = ' ';
                ghostStartRow[numGhosts] = row; ghostStartCol[numGhosts] = col;
                numGhosts++;
            } else if (newLine[col] == 'P'){
                maze[row][col] = ' ';
                pacStartRow = row; pacStartCol = col;
            }
        }
        row++;
    }

    if (row < ROWS){
        return false;
    }

    gameMap.close();

    return true;
}

// Puts Pac-Man back at his starting cell, standing still.
// main() calls this when a game starts and after Pac-Man is caught.
void resetPacman(int& pacRow, int& pacCol, int& pacDir, int& wantDir,
                 int pacStartRow, int pacStartCol) {

    pacRow = pacStartRow; pacCol = pacStartCol;
    pacDir = NO_DIR; wantDir = NO_DIR;
}

// Puts every ghost back at its starting cell.
// main() calls this when a game starts and after Pac-Man is caught.

void resetGhost(int ghostRow[], int ghostCol[], int ghostDir[],
                 const int ghostStartRow[], const int ghostStartCol[],
                 int i){
    ghostRow[i] = ghostStartRow[i]; ghostCol[i] = ghostStartCol[i];
    ghostDir[i] = NO_DIR;
}
void resetGhosts(int ghostRow[], int ghostCol[], int ghostDir[],
                 const int ghostStartRow[], const int ghostStartCol[],
                 int numGhosts) {

    for (int i = 0; i < numGhosts; i++){
        resetGhost(ghostRow, ghostCol, ghostDir,
                 ghostStartRow, ghostStartCol, i);
    }
}

// Draws one frame: the maze with Pac-Man and the ghosts, then a status line.
// `message` is a short text from main(), such as "READY!"; it may be empty.
void drawGame(const char maze[ROWS][COLS], int pacRow, int pacCol,
              const int ghostRow[], const int ghostCol[], int numGhosts,
              int score, int lives, string message) {
    // TODO:
    // 1. Call moveCursorHome(), so the new frame is printed over the old one.
    // 2. For every row r and every column c, print TWO characters for the cell
    //    (terminal characters are tall and narrow, so this keeps the maze from
    //    looking squashed). Check in this order:
    //      Pac-Man is at (r, c)   ->  "C "
    //      a ghost is at (r, c)   ->  "M "
    //      otherwise, by maze[r][c]:
    //        '#' -> "##"    '.' -> ". "    'o' -> "o "    ' ' -> "  "
    //    Print "\n" at the end of every row.
    // 3. Print a status line with the score, the lives and the message, e.g.
    //      Score: 120   Lives: 2   READY!
    //    End it with "\033[K\n". ("\033[K" erases any characters left over
    //    from a longer status line in the previous frame.)
    // 4. Print the line "W/A/S/D: move   Q: quit", then call cout.flush() so
    //    the whole frame appears at once.

    moveCursorHome();
    for (int row = 0; row < ROWS; row++){
        for (int col = 0; col < COLS; col++){
            bool printed = false;
            if (row == pacRow && col == pacCol){
                cout << "C ";
                printed = true;
            } else {
                for (int i = 0; i < numGhosts; i++){
                    if (row == ghostRow[i] && col == ghostCol[i]){
                        cout << "M ";
                        printed = true;
                        break;
                    }
                }
            }
            if (!printed){
                if (maze[row][col] == '#'){
                    cout << "##";
                } else if (maze[row][col] == '.'){
                    cout << ". ";
                } else if (maze[row][col] == 'o'){
                    cout << "o ";
                } else if (maze[row][col] == ' '){
                    cout << "  ";
                }
            }
        }
        cout << '\n';
    }

    cout << "Score: " << score << "    Lives: " << lives << "    " << message << "\033[K\n";

    cout << "W/A/S/D: move   Q: quit";

    cout.flush();
}

// ======================================================================
// Step 2: move Pac-Man
// After this step, Pac-Man moves with W/A/S/D, eats dots and scores points.
// Q quits the game.
// ======================================================================

// Returns true if (row, col) is a wall or is outside the maze.
bool isWall(const char maze[ROWS][COLS], int row, int col) {
    // TODO:
    // Return true if row is not between 0 and ROWS - 1, col is not between 0
    // and COLS - 1, or maze[row][col] is '#'. Otherwise, return false.
    // (Check the range first: maze[row][col] must never be read with a row or
    // col outside the maze.)

    if (row < 0 || row > ROWS - 1 || col < 0 || col > COLS - 1){
        return true;
    }
    
    if (maze[row][col] == '#'){
        return true;
    }

    return false;
}

// Reads every key pressed since the last game step and updates wantDir.
// Returns false if the player pressed Q (quit); returns true otherwise.
bool handleInput(int& wantDir) {
    // TODO:
    // Call readKey() repeatedly until it returns KEY_NONE (no more keys):
    //     int key = readKey();
    //     while (key != KEY_NONE) {
    //         ... handle key ...
    //         key = readKey();
    //     }
    // Handle each key as follows:
    //     'w' or 'W'  ->  wantDir = UP
    //     's' or 'S'  ->  wantDir = DOWN
    //     'a' or 'A'  ->  wantDir = LEFT
    //     'd' or 'D'  ->  wantDir = RIGHT
    //     'q' or 'Q'  ->  return false
    // (Optional: also accept the arrow keys KEY_UP, KEY_DOWN, KEY_LEFT and
    // KEY_RIGHT.)

    int key = readKey();
    while (key != KEY_NONE){
        if (key == 'q' || key == 'Q') return false;
        else if (key == 'w' || key == 'W' || key == KEY_UP) wantDir = UP;
        else if (key == 'a' || key == 'A' || key == KEY_LEFT) wantDir = LEFT;
        else if (key == 's' || key == 'S' || key == KEY_DOWN) wantDir = DOWN;
        else if (key == 'd' || key == 'D' || key == KEY_RIGHT) wantDir = RIGHT;
           
        key = readKey();
    }
    return true;
}

// Moves Pac-Man one cell, if he can.
void movePacman(const char maze[ROWS][COLS], int& pacRow, int& pacCol,
                int& pacDir, int wantDir) {
    // TODO:
    // 1. Turn: if wantDir is not NO_DIR and the cell next to Pac-Man in
    //    direction wantDir is not a wall (use isWall), set pacDir to wantDir.
    //    (wantDir is not reset. If the player presses a direction slightly
    //    before reaching a corner, Pac-Man turns as soon as he can.)
    // 2. If pacDir is NO_DIR, or the cell next to Pac-Man in direction pacDir
    //    is a wall, return: Pac-Man stays where he is.
    // 3. Move Pac-Man one cell in direction pacDir.

    /*
    // Directions. DR[d] and DC[d] are the row and column change of one step in
    // direction d, so the cell next to (r, c) in direction d is (r + DR[d], c + DC[d]).
    const int NO_DIR = -1;
    const int UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3;
    const int DR[4] = {-1, 1, 0, 0};
    const int DC[4] = {0, 0, -1, 1};
    const int OPPOSITE[4] = {DOWN, UP, RIGHT, LEFT};   // OPPOSITE[d] is the reverse of d
    */

    if (wantDir != NO_DIR && !isWall(maze, pacRow + DR[wantDir], pacCol + DC[wantDir])){
        pacDir = wantDir;
    }
    
    if (pacDir == NO_DIR || isWall(maze, pacRow + DR[pacDir], pacCol + DC[pacDir])){
        return;
    }

    pacRow += DR[pacDir]; pacCol += DC[pacDir];
}

// Eats the dot at Pac-Man's cell, if there is one.
void eatDot(char maze[ROWS][COLS], int pacRow, int pacCol,
            int& score, int& dotsLeft, bool& pp) {
    // TODO:
    // If maze[pacRow][pacCol] is '.' or 'o', change it to ' ', add DOT_SCORE
    // to score, and subtract 1 from dotsLeft.

    if (maze[pacRow][pacCol] == '.'){
        maze[pacRow][pacCol] = ' ';
        score += DOT_SCORE;
        dotsLeft -= 1;
    } else if (maze[pacRow][pacCol] == 'o'){
        maze[pacRow][pacCol] = ' ';
        pp = true;
        score += PP_SCORE;
        dotsLeft -= 1;
    }
}

// ======================================================================
// Step 3: move the ghosts
// After this step, the ghosts wander around the maze.
// ======================================================================

// Moves one ghost one cell in a random direction. row, col and dir are the
// variables of that ghost; main() calls this once for every ghost, e.g.
// moveGhost(maze, ghostRow[i], ghostCol[i], ghostDir[i]).
void moveGhost(const char maze[ROWS][COLS], int& row, int& col, int& dir) {
    // TODO:
    // 1. Make a list (an int array of size 4 and a count) of the directions d
    //    the ghost may take: the cell in direction d is not a wall, and d is
    //    not OPPOSITE[dir] (ghosts do not turn back). If dir is NO_DIR, every
    //    direction that is not a wall may be taken.
    // 2. If the list is empty, the ghost is in a dead end:
    //    - if dir is NO_DIR, return (the ghost cannot move);
    //    - otherwise, OPPOSITE[dir] is the only choice.
    // 3. Pick a random direction from the list using rand() % counter, set dir
    //    to it, and move the ghost one cell in that direction.

    int directions[DIRS] = {0}, counter = 0;
    for (int d = 0; d < DIRS; d++){
        if (!isWall(maze, row + DR[d], col + DC[d]) && (dir == NO_DIR || d != OPPOSITE[dir])){
            directions[d] = 1; counter++;
        }
    }

    if (counter == 0){
        if (dir == NO_DIR){
            return;
        } else {
            dir = OPPOSITE[dir];
        }
    }

    int randNum = (counter != 0) ? rand() % counter : DIRS; // I don't want to write line 374 twice

    for (int i = 0; i < DIRS; i++){
        if (directions[i] != 1){
            randNum += 1;
        } else {
            if (i == randNum){
                dir = i;
            }
        }
    }

    row += DR[dir]; col += DC[dir];

    // Shortest path ghosts(BFS)
    // Avoid player after a power pellet is eaten, i.e. pp == 1
}

void BFSmapMaker(const char maze[ROWS][COLS], int pacRow, int pacCol){

}

void moveGhostBFS(const char BFSmap[ROWS][COLS], int& row, int& col, int& dir){

}

void moveGhostPP(const char BFSmap[ROWS][COLS], int& row, int& col, int& dir){

}

// ======================================================================
// Step 4: getting caught
// After this step, a ghost that catches Pac-Man costs a life, and the game
// ends when no lives are left.
// ======================================================================

// Returns true if any ghost is on the same cell as Pac-Man.
bool checkCaught(int pacRow, int pacCol,
                 const int ghostRow[], const int ghostCol[], int numGhosts) {
    // TODO:
    // Go through the ghosts (0 to numGhosts - 1). If one is at
    // (pacRow, pacCol), return true. Otherwise, return false.

    for (int i = 0; i < numGhosts; i++){
        if (ghostRow[i] == pacRow && ghostCol[i] == pacCol){
            return true;
        }
    }
    return false;
}

int cheakCaughtGhost(int pacRow, int pacCol,
                 const int ghostRow[], const int ghostCol[], int numGhosts) {

    for (int i = 0; i < numGhosts; i++){
        if (ghostRow[i] == pacRow && ghostCol[i] == pacCol){
            return i;
        }
    }
    return -1;
}

// ======================================================================
// Step 5: start and end screens
// After this step, the game is complete.
// ======================================================================

// Shows the start screen. main() then waits for ENTER, SPACE or Q.
void showStartScreen() {
    // TODO:
    // Call clearScreen(), then print the title of the game, the rules, the
    // controls, and the line "Press ENTER or SPACE to start, Q to quit."
    // The design is up to you.
}

// Shows the end screen after a game. main() then waits for R or Q.
void showEndScreen(bool won, int score) {
    // TODO:
    // Call clearScreen(), then print "YOU WIN!" if won is true, or
    // "GAME OVER" otherwise. Then print the final score and the line
    // "Press R to play again, Q to quit." The design is up to you.
}

// ======================================================================
// main (given)
// ======================================================================
int main(int argc, char* argv[]) {
    string mazeFile = "maze.txt";
    if (argc > 1) mazeFile = argv[1];
    srand(time(NULL));
    initTerminal();

    // ---- the variables of the game ----
    // (Everything starts at 0; your functions set the real values.)
    char maze[ROWS][COLS] = {};          // '#' wall, '.' dot, 'o' power pellet, ' ' floor
    int pacRow = 0, pacCol = 0;          // Pac-Man's current cell
    int pacStartRow = 0, pacStartCol = 0;  // Pac-Man's starting cell ('P')
    int pacDir = NO_DIR;                 // direction Pac-Man is moving in (NO_DIR: standing still)
    int wantDir = NO_DIR;                // direction the player asked for with the keyboard
    int numGhosts = 0;                   // number of ghosts in the maze
    int ghostRow[MAX_GHOSTS] = {}, ghostCol[MAX_GHOSTS] = {};            // each ghost's current cell
    int ghostStartRow[MAX_GHOSTS] = {}, ghostStartCol[MAX_GHOSTS] = {};  // each ghost's starting cell ('G')
    int ghostDir[MAX_GHOSTS] = {};       // each ghost's last direction (NO_DIR: has not moved yet)
    int dotsLeft = 0;                    // dots ('.' and 'o') not eaten yet
    int score = 0, lives = 0;

    showStartScreen();
    if (waitForKey(" \nq") == 'q') {
        clearScreen();
        return 0;
    }

    bool quit = false;
    while (!quit) {
        // ---- set up a new game ----
        if (!loadMaze(mazeFile, maze, pacStartRow, pacStartCol,
                      ghostStartRow, ghostStartCol, numGhosts, dotsLeft)) {
            clearScreen();
            cout << "Cannot load the maze from " << mazeFile << ".\n"
                 << "(Check the file, and finish loadMaze() in Step 1.)\n";
            return 1;
        }
        score = 0;
        lives = START_LIVES;
        resetPacman(pacRow, pacCol, pacDir, wantDir, pacStartRow, pacStartCol);
        resetGhosts(ghostRow, ghostCol, ghostDir, ghostStartRow, ghostStartCol, numGhosts);

        clearScreen();
        drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts, score, lives, "READY!");
        sleepMs(1500);

        // ---- the game loop: one iteration is one game step ----
        bool won = false;
        int step = 0;
        bool pp = false;
        int pp_step = 0;
        while (true) {
            if (!handleInput(wantDir)) {
                quit = true;
                break;
            }

            // Pac-Man moves first. Collisions are checked after Pac-Man moves
            // AND after the ghosts move; otherwise Pac-Man and a ghost could
            // swap cells in one step and pass through each other.
            movePacman(maze, pacRow, pacCol, pacDir, wantDir);
            eatDot(maze, pacRow, pacCol, score, dotsLeft, pp);

            // cheak if power pellet should still function or not
            if (pp){
                if (pp_step == 0){
                    pp_step = step;
                } else {
                    if ((step - pp_step) * STEP_MS >= PP_MS){
                        pp = 0;
                        pp_step = 0;
                    }
                }
                    
            }
            
            bool caught = checkCaught(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
            int caughtGhost = cheakCaughtGhost(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
            if (!caught && caughtGhost == -1 && step % 5 != 4) {   // ghosts rest every 5th step
                for (int i = 0; i < numGhosts; i++) {
                    if (!pp){
                        moveGhost(maze, ghostRow[i], ghostCol[i], ghostDir[i]);
                    } else {

                    }
                    
                }
                caught = checkCaught(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
                caughtGhost = cheakCaughtGhost(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
            }
            step++;

            if (dotsLeft == 0) {
                drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                         score, lives, "ALL DOTS EATEN!");
                sleepMs(1500);
                won = true;
                break;
            }
            if (caught) {
                lives--;
                drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                         score, lives, "CAUGHT!");
                sleepMs(1200);
                if (lives == 0) break;   // game over
                resetPacman(pacRow, pacCol, pacDir, wantDir, pacStartRow, pacStartCol);
                resetGhosts(ghostRow, ghostCol, ghostDir, ghostStartRow, ghostStartCol, numGhosts);
                drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                         score, lives, "READY!");
                sleepMs(1000);
                continue;
            }
            if (caughtGhost != -1) {
                score += GST_SCORE;
                resetGhost(ghostRow, ghostCol, ghostDir, ghostStartRow, ghostStartCol, caughtGhost);
                continue;
            }

            drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts, score, lives, "");
            sleepMs(STEP_MS);
        }
        if (quit) break;

        // ---- the game is over ----
        showEndScreen(won, score);
        if (waitForKey("rq") == 'q') quit = true;
    }

    clearScreen();
    cout << "Thanks for playing!\n";
    return 0;
}
