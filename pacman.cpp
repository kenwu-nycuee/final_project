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
const string BOLD_YELLOW = "\033[1;33m";
const string BOLD_BLUE = "\033[1;34m";
const string BOLD_RED = "\033[1;31m";
const string RESET_FONT = "\033[0m";
const string STARTSCREEN[] = {
    "╔════════════════════════════════════╗",
    "║                                    ║",
    "║              " + BOLD_YELLOW + "PAC-MAN" + RESET_FONT + "               ║",
    "║                                    ║",
    "╚════════════════════════════════════╝",
    "",
    "Rules:",
    "  1. Eat all dots to " + BOLD_YELLOW + "win" + RESET_FONT + ".",
    "  2. You " + BOLD_RED + "lose" + RESET_FONT + " after being caught",
    "     3 times.",
    "",
    "How to move:",
    "  Use WASD to move Pac-Man.",
    "",
    " - Press ENTER to start, Q to quit. -",
    ""
};

const string ENDSCREEN[] = {" - Press R to play again, Q to quit. -"};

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

    ifstream gameMap;
    gameMap.open(filename); // Open the file.

    if (gameMap.fail()){
        return false;
    }

    numGhosts = 0, dotsLeft = 0;

    int row = 0;    // Initialize the row count.

    string newLine;

    while (getline(gameMap, newLine)){  // Read the rows.
        // Remove '/r' on the end of the row if necessary.
        if (!newLine.empty() && newLine.back() == '\r'){
            newLine.pop_back(); 
        }

        if (newLine.size() != COLS){
            return false;   // Check the length of current row.
        }

        for (int col = 0; col < newLine.size(); col++){            
            maze[row][col] = newLine[col];  // Load the map.txt into the map matrix.
            if (newLine[col] == '.' || newLine[col] == 'o'){
                dotsLeft++; // Count dot and pp.
            } else if (newLine[col] == 'G' && numGhosts < MAX_GHOSTS){
                maze[row][col] = ' ';
                // Store the position of the ghosts.
                ghostStartRow[numGhosts] = row;
                ghostStartCol[numGhosts] = col;
                numGhosts++;
            } else if (newLine[col] == 'P'){
                maze[row][col] = ' ';
                // Store the position of the player.
                pacStartRow = row; pacStartCol = col;   
            }
        }
        row++;
    }

    if (row < ROWS){
        return false;   // Check the row counts of the map.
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

// Put a single ghost back at its starting cell.
// main() call this when a ghost was caught by Pac-man while PP is active.
void resetGhost(int ghostRow[], int ghostCol[], int ghostDir[],
                 const int ghostStartRow[], const int ghostStartCol[],
                 int i){

    ghostRow[i] = ghostStartRow[i]; ghostCol[i] = ghostStartCol[i];
    ghostDir[i] = NO_DIR;
}

// Puts every ghost back at its starting cell.
// main() calls this when a game starts and after Pac-Man is caught.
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

            if (!printed){  // If the address has neither the Pac-man of the ghosts.
                if (maze[row][col] == '#'){
                    cout << "##";   // Wall.
                } else if (maze[row][col] == '.'){
                    cout << ". ";   // Dots.
                } else if (maze[row][col] == 'o'){
                    cout << "o ";   // PP.
                } else if (maze[row][col] == ' '){
                    cout << "  ";   // Blank.
                }
            }
        }
        cout << '\n';
    }

    // Status end other messages.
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

    if (row < 0 || row > ROWS - 1 || col < 0 || col > COLS - 1){
        return true;    // (row, col) is outside the maze.
    }
    
    if (maze[row][col] == '#'){
        return true;    //(row, col) is a wall.
    }

    return false;
}

// Reads every key pressed since the last game step and updates wantDir.
// Returns false if the player pressed Q (quit); returns true otherwise.
bool handleInput(int& wantDir) {

    int key = readKey();
    while (key != KEY_NONE){
        if (key == 'q' || key == 'Q') return false; // Returns false if the player pressed Q to quit.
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

    // Turn dir if exist and valid.
    if (wantDir != NO_DIR && !isWall(maze, pacRow + DR[wantDir], pacCol + DC[wantDir])){
        pacDir = wantDir;
    }

    // Don't move if not vaild.
    if (pacDir == NO_DIR || isWall(maze, pacRow + DR[pacDir], pacCol + DC[pacDir])){
        return;
    }

    // Move Pac-man.
    pacRow += DR[pacDir]; pacCol += DC[pacDir]; 
}

// Eats the dot at Pac-Man's cell, if there is one.
// Turn pp into -1 if Pac-man ate the PP.
void eatDot(char maze[ROWS][COLS], int pacRow, int pacCol,
            int& score, int& dotsLeft, int& pp) {

    if (maze[pacRow][pacCol] == '.'){
        maze[pacRow][pacCol] = ' ';
        score += DOT_SCORE;
        dotsLeft -= 1;
    } else if (maze[pacRow][pacCol] == 'o'){
        maze[pacRow][pacCol] = ' ';
        pp = -1;    // ========================== Activate PP ==========================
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

void moveGhostRamdon(const char maze[ROWS][COLS], int& row, int& col, int& dir){
    int directions[DIRS] = {0}, counter = 0;
    for (int d = 0; d < DIRS; d++){
        if (!isWall(maze, row + DR[d], col + DC[d]) && (dir == NO_DIR || d != OPPOSITE[dir])){
            directions[d] = 1; counter++;   // Count the valid dirs.
        }
    }

    if (counter == 0){
        if (dir == NO_DIR){
            return;
        } else {
            dir = OPPOSITE[dir];
        }
    }

    int randNum = (counter != 0) ? rand() % counter : DIRS;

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
}

void BFSmapMaker(const char maze[ROWS][COLS], int BFSmap[ROWS][COLS], int pacRow, int pacCol){
    for (int i = 0; i < ROWS; i++){
        for (int j = 0; j < COLS; j++){
            BFSmap[i][j] = -1;
        }
    }

    BFSmap[pacRow][pacCol] = 0;
    int d = 0;
    bool changed = true;

    while (changed) {
        changed = false;
        for (int row = 0; row < ROWS; row++) {
            for (int col = 0; col < COLS; col++) {
                if (BFSmap[row][col] == d) {
                    for (int k = 0; k < DIRS; k++) {
                        if (!isWall(maze, row + DR[k], col + DC[k])
                             && BFSmap[row + DR[k]][col + DC[k]] == -1){
                            BFSmap[row + DR[k]][col + DC[k]] = d + 1;
                            changed = true;
                        }
                    }
                }
            }
        }
        d++;
    }
}

void moveGhostBFS(const int BFSmap[ROWS][COLS], int& row, int& col, int& dir){
    dir = 0;
    for (int d = 1; d < 4; d++){
        if (BFSmap[row + DR[d]][col + DC[d]] < BFSmap[row + DR[dir]][col + DC[dir]]){
            dir = d;
        }
    }
    row += DR[dir]; col += DC[dir];
}

void moveGhostPP(const int BFSmap[ROWS][COLS], int& row, int& col, int& dir){
    dir = 0;
    for (int d = 1; d < 4; d++){
        if (BFSmap[row + DR[d]][col + DC[d]] > BFSmap[row + DR[dir]][col + DC[dir]]){
            dir = d;
        }
    }
    row += DR[dir]; col += DC[dir];
}

void moveGhost(const char maze[ROWS][COLS], const int BFSmap[ROWS][COLS], int& row, int& col, int& dir, int pp) {
    if (pp == 0){
        moveGhostRamdon(maze, row, col, dir);
        // moveGhostBFS(BFSmap, row, col, dir);
    } else {
        moveGhostPP(BFSmap, row, col, dir);
    }
    
}

// ======================================================================
// Step 4: getting caught
// After this step, a ghost that catches Pac-Man costs a life, and the game
// ends when no lives are left.
// ======================================================================

// Returns the id of the ghost if any ghost is on the same cell as Pac-Man.
// Returns -1 if no any ghost is on the same cell as Pac-man.
int checkCaught(int pacRow, int pacCol,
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
    clearScreen();
    moveCursorHome();
    for (int i = 0; i < 16; i++){
        cout << STARTSCREEN[i] << '\n';
    }

}

// Shows the end screen after a game. main() then waits for R or Q.
void showEndScreen(bool won, int score) {
    // TODO:
    // Call clearScreen(), then print "YOU WIN!" if won is true, or
    // "GAME OVER" otherwise. Then print the final score and the line
    // "Press R to play again, Q to quit." The design is up to you.
    clearScreen();
    moveCursorHome();
    if (won){
        cout << BOLD_YELLOW + "YOU WIN!\n" + RESET_FONT;
    } else {
        cout << BOLD_RED + "GAME OVER\n" + RESET_FONT;
    }

    cout << "Final score: " << score << '\n';

    // "Press R to play again, Q to quit."
    for (int i = 0; i < 1; i++){
        cout << ENDSCREEN[i] << '\n';
    }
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
    int BFSmap[ROWS][COLS] = {};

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
        int pp = 0; // The defult value of pp (inactive).
        while (true) {
            // Handle input.
            if (!handleInput(wantDir)) {
                quit = true;
                break;
            }

            // Pac-Man moves first. Collisions are checked after Pac-Man moves
            // AND after the ghosts move; otherwise Pac-Man and a ghost could
            // swap cells in one step and pass through each other.
            movePacman(maze, pacRow, pacCol, pacDir, wantDir);
            eatDot(maze, pacRow, pacCol, score, dotsLeft, pp);

            // PP check.
            if (pp == -1){
                pp = step;  // When PP is set to -1 at eatDot, means that Pac-Man had eaten PP.
            } else {
                if (pp > 0){
                    if ((step - pp) * STEP_MS >= PP_MS){
                        pp = 0;
                    }
                }
            }

            // Fill BFSmap with -1;
            for (int i = 0; i < ROWS; i++){
                for (int j = 0; j < COLS; j++){
                    BFSmap[i][j] = -1;
                }
            }

            // Move ghost.
            int caught = -1;
            caught = checkCaught(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
            BFSmapMaker(maze, BFSmap, pacRow, pacCol);
            if (caught == -1 && step % 5 != 4) {   // ghosts rest every 5th step
                for (int i = 0; i < numGhosts; i++) {
                    moveGhost(maze, BFSmap, ghostRow[i], ghostCol[i], ghostDir[i], pp);
                }
                caught = checkCaught(pacRow, pacCol, ghostRow, ghostCol, numGhosts);
            }
            step++;

            // Win check.
            if (dotsLeft == 0) {
                drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                         score, lives, "ALL DOTS EATEN!");
                sleepMs(1500);
                won = true;
                break;
            }

            // Caught check.
            if (caught >= 0) {
                if (pp == 0){       // If a ghost caught Pac-Man.
                    lives--;
                    drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                            score, lives, BOLD_RED + "CAUGHT!" + RESET_FONT);
                    sleepMs(1200);
                    if (lives == 0) break;   // game over
                    resetPacman(pacRow, pacCol, pacDir, wantDir, pacStartRow, pacStartCol);
                    resetGhosts(ghostRow, ghostCol, ghostDir, ghostStartRow, ghostStartCol, numGhosts);
                    drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                            score, lives, BOLD_YELLOW + "READY!" + RESET_FONT);
                    sleepMs(1000);
                    continue;
                } else if (pp > 0){ // If Pac-Man caught a ghost.
                    drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                            score, lives, BOLD_BLUE + "CAUGHT A GHOST!" + RESET_FONT);
                    sleepMs(600);
                    score += GST_SCORE;
                    resetGhost(ghostRow, ghostCol, ghostDir, ghostStartRow, ghostStartCol, caught);
                    drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts,
                            score, lives, BOLD_YELLOW + "READY!" + RESET_FONT);
                    sleepMs(1000);
                    continue;
                }
            }

            drawGame(maze, pacRow, pacCol, ghostRow, ghostCol, numGhosts, score, lives, "");
            sleepMs(STEP_MS);

            if (quit) break;
        }

        // ---- the game is over ----
        showEndScreen(won, score);
        if (waitForKey("rq") == 'q') quit = true;
    }

    clearScreen();
    cout << "Thanks for playing!\n";
    return 0;
}