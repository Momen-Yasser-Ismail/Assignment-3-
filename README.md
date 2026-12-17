# CS213 Assignment 3 Part 2: Board Games Collection

A collection of eleven board games written in C++ for CS213: Programming II at Cairo University, Faculty of Computers and Artificial Intelligence. Assignment 3, Part 2. The games run in the console, and a Qt GUI runs the same games in a window.

The games run on a small board-game framework the team wrote in `BoardGame_Framework.h`, built on the base framework given with the assignment. Each game plugs into that framework, and one menu in `main.cpp` starts any of them. Every game asks for the two players' names and types: human, random computer, or smart AI.

## Team

Section S(13,14).

| Name | ID |
| --- | --- |
| Ali Yasser Ali | 20250407 |
| Mohammed Alaa | 20250578 |
| Yehia Nabil | 20250742 |
| Mo'men Yasser | 20251441 |

Repository: https://github.com/Momen-Yasser-Ismail/Assignment-3-.git

The per-member file split is in `team.txt`.

## Games

The numbers below are the assignment sheet's numbers. Games 10 and 12 are the two the team did not build, so the list skips them and the numbering stays the same.

| # | Game | Rules |
| --- | --- | --- |
| 1 | SUS | 3x3. Each player plays one letter, S or U. Every S-U-S line scores one point, and the higher score after nine moves wins. |
| 2 | Four-in-a-Row | 6 rows by 7 columns. A move drops to the lowest empty cell in its column. Four in a row wins. |
| 3 | 5x5 Tic-Tac-Toe | 5x5 board, 24 moves. The player with more three-in-a-row lines wins. |
| 4 | Word Tic-Tac-Toe | 3x3. Players place letters. A three-letter word from `dic.txt` on a line wins. |
| 5 | Misere Tic-Tac-Toe | Normal 3x3, but making three in a row loses. |
| 6 | Diamond Tic-Tac-Toe | 7x7 board with a diamond of 25 playable cells. A line of four in one direction plus a line of three in another wins. |
| 7 | 4x4 Tic-Tac-Toe | 4x4 with four pieces each, already placed at the start. A turn moves one of your pieces to a neighbouring empty cell. Three in a row wins, and a repeated position three times is a draw. |
| 8 | Pyramid Tic-Tac-Toe | A pyramid of 9 cells in rows of 1, 3 and 5. Three in a row wins. |
| 9 | Numerical Tic-Tac-Toe | 3x3 with the numbers 1 to 9. Player 1 places odd numbers and player 2 places even numbers. A line adding to 15 wins. |
| 11 | Infinity Tic-Tac-Toe | 3x3 where only six marks stay on the board. After each move the oldest mark disappears. Three in a row wins. |
| 13 | Memory Tic-Tac-Toe | 3x3 where the marks are hidden while the game runs and shown at the end. Three in a row wins. |

## Build and run

Put `dic.txt` in the same folder as the source files, because game 4 reads it at start-up.

Then run this command in that folder:

```
g++ -std=c++17 main.cpp SUS.cpp Four_in_a_Row.cpp 5x5_Tic_Tac_Toe.cpp Word_Tic_Tac_Toe.cpp Misere_Tic_Tac_Toe.cpp Diamond_Tic_Tace_Toe.cpp 4x4_Tic_Tac_Toe.cpp Pyramid_Tic_Tac_Toe.cpp Numerical_Tic_Tac_Toe.cpp Infinity_Tic_Tac_Toe.cpp Memory_Tic_Tac_Toe.cpp -o game
```

And start the program with:

```
./game
```

The menu lists the eleven games; pick a number to play one, or 0 to exit.

## Project structure

- `BoardGame_Framework.h`: the framework, in namespace `bgf`. It holds `Move`, `Board` (with `update_board`, `is_win`, `is_draw`, plus `clone` and `undo_move` for the AI), `Player` and `RandomPlayer`, the `UI` and `ConsoleUI` classes, and `GameEngine`, which runs the turns and checks the result.
- Each game is a pair of files, a header and a `.cpp`, with its own board class, its players and its console UI:

```
SUS.h                     SUS.cpp
Four_in_a_Row.h           Four_in_a_Row.cpp
5x5_Tic_Tac_Toe.h         5x5_Tic_Tac_Toe.cpp
Word_Tic_Tac_Toe.h        Word_Tic_Tac_Toe.cpp
Misere_Tic_Tac_Toe.h      Misere_Tic_Tac_Toe.cpp
Diamond_Tic_Tace_Toe.h    Diamond_Tic_Tace_Toe.cpp
4x4_Tic_Tac_Toe.h         4x4_Tic_Tac_Toe.cpp
Pyramid_Tic_Tac_Toe.h     Pyramid_Tic_Tac_Toe.cpp
Numerical_Tic_Tac_Toe.h   Numerical_Tic_Tac_Toe.cpp
Infinity_Tic_Tac_Toe.h    Infinity_Tic_Tac_Toe.cpp
Memory_Tic_Tac_Toe.h      Memory_Tic_Tac_Toe.cpp
```

- `main.cpp`: the menu. It includes every game and starts the one you pick.
- `dic.txt`: the word list for game 4. Only the three-letter words are loaded.

## Smart AI players

All eleven games have a smart AI player. Ten of them search the game tree with minimax, using the board's `clone` and `undo_move` to try moves on a copy. SUS, Misere and Pyramid search to the end of the game, which is short at nine moves. Four-in-a-Row and 4x4 search four moves ahead, Diamond four, 5x5 and Numerical three, and Word two. Four-in-a-Row, 4x4, 5x5 and Diamond score a position that is not finished: Four-in-a-Row counts open windows of four, 5x5 counts three-in-a-row lines, 4x4 scores pieces in line. Four-in-a-Row, Word, Diamond and Infinity add alpha-beta pruning, and Diamond also tries its strongest moves first. Memory Tic-Tac-Toe uses a rule-based AI instead: it takes a winning move, blocks the opponent's win, then prefers the center, the corners and the edges.

Each game also offers a random computer player, which picks a legal move at random.

## GUI

The project also has a Qt 6 Widgets GUI that runs all eleven games in one window. It sits in `GUI Files/`, and it does not change the game code: `GUI Files/legacy_game_logic/` is the console source copied as it is, so the same classes and the same framework serve both builds.

- `gui/mainwindow.*`: the window. One `QMainWindow` holding one custom-painted widget. The four screens (Home, Games, Setup, Play) are all drawn with `QPainter`, so there are no `.ui` files and no widget per cell, and a click is matched against the rectangles pushed during the last paint.
- `gui/gamesession.*`: the link between the window and the game classes. `GameSession` is an abstract interface, `Session<T>` holds the board, the two players and one `bgf::GameEngine<T>`, and `makeSession()` maps a menu number to a board and a pair of players.
- `gui/sound.h`: four short sound cues generated in memory, so no audio files are needed.
- `CMakeLists.txt`: the Qt build. It compiles `legacy_game_logic/*.cpp` with the GUI files, links Qt6 Widgets, and copies `dic.txt` next to the built program.

To build it, open `CMakeLists.txt` in Qt Creator, choose the kit Desktop Qt 6 MinGW 64-bit and press Run. To run the `.exe` outside Qt Creator, use `windeployqt` and keep `dic.txt` next to it.
