# CS213 – Assignment 3, Part 1

Cairo University, Faculty of Computers and Artificial Intelligence (FCAI)
CS213: Programming II – Object-Oriented Programming
Instructor: Dr. Mohammad El-Ramly · TA: Maya · Section S(13,14)

## Files

- `BoardGame_Framework.h` – the framework given with the assignment (namespace `bgf`). Never modified.
- `XO_Game.h` / `XO_Game.cpp` – the X-O example given with the assignment.
- `NumXO_Game.h` / `NumXO_Game.cpp` – Game #9, Numerical Tic-Tac-Toe.
- `Memory_XO.h` / `Memory_XO.cpp` – Game #13, Memory Tic-Tac-Toe.
- `main.cpp` – the menu that runs all three games.

Every game extends `Board<T>`, `Player<T>` and `UI<T>`, and runs on the same `GameEngine<T>` with no change to the framework.

## Games

**#9 Numerical Tic-Tac-Toe.** A normal 3x3 grid, but the players place the numbers 1 to 9 instead of X and O. Player 1 places odd numbers, Player 2 places even numbers, and each number can be used only once. The first player to make a row, a column or a diagonal that adds up to exactly 15 wins. A full board with no such line is a draw.

**#13 Memory Tic-Tac-Toe.** A normal 3x3 grid with X and O, but every mark is hidden as soon as it is played. You only see the empty cells, so you have to remember where the marks are. Three in a line wins.

## Build and run

```
g++ -std=c++17 main.cpp XO_Game.cpp NumXO_Game.cpp Memory_XO.cpp -o game
./game
```

C++17 is required (`std::optional`).

In Visual Studio: create an empty C++ Console project, add the 8 files above, set C/C++ > Language > C++ Language Standard to ISO C++17, then Ctrl+F5. Do not add `XO-Windows.cpp`, that is the Win32 GUI bonus build.

## Menu

1 Classic X-O, 2 Numerical X-O, 3 Memory X-O, 0 Exit.
Each game asks for the two player names and types: 1 Human, 2 Random Computer, 3 Smart AI.

## Team

Ali Yasser Ali 20250407 · Mohamed Alaa 20250578 · Yehia Nabil 20250742 · Mo'men Yasser 20251441

Game #9: Mo'men Yasser and Mohamed Alaa · Game #13: Ali Yasser Ali and Yehia Nabil · Menu and report: Mo'men Yasser
