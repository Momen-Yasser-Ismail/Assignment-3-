#include <iostream>
#include <limits>
#include <memory>

// Include the necessary headers for the game classes
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Misere_game.h"
#include "Diamond_Game.h"
#include "XO4_Game.h"
#include "Pyramid_XO.h"
#include "NumXO_Game.h"
#include "Infinity_XO.h"
#include "Memory_XO.h"

// Example game 
void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 5
void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 6
void play_diamond_xo() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 7
void play_xo4() {
    auto ui = std::make_shared<XO4ConsoleUI>();
    auto board = std::make_shared<XO4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 8 
void play_pyramid_xo() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 9
void play_numerical_xo() {
    auto ui = std::make_shared<NumXOConsoleUI>();
    auto board = std::make_shared<NumXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

// Game 11 
void play_infinity_xo() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 13
void play_memory_xo() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

int main() {
    while (true) {
        std::cout << "\n====================================\n"
                  << "      FCAI Board Games Menu\n"
                  << "====================================\n"
                  << "  [1] Classic X-O (3x3)\n"
                  << "  [2] Numerical X-O (3x3)\n"
                  << "  [3] Memory X-O (3x3)\n"
                  << "  [4] 4x4 Tic-Tac-Toe\n"
                  << "  [5] Pyramid Tic-Tac-Toe\n"
                  << "  [6] Diamond X-O\n"
                  << "  [7] Misere Tic-Tac-Toe\n"
                  << "  [8] Infinity X-O\n"
                  << "  [0] Exit\n"
                  << "------------------------------------\n"
                  << "Choose an option: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_numerical_xo();
            break;
        case 3:
            play_memory_xo();
            break;
        case 4:
            play_xo4();
            break;
        case 5:
            play_pyramid_xo();
            break;
        case 6:
            play_diamond_xo();
            break;
        case 7:
            play_misere();
            break;
        case 8:
            play_infinity_xo();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}