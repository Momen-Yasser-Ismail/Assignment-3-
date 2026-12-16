#include <iostream>
#include <limits>
#include <memory>

// Include the necessary headers for the game classes
#include "BoardGame_Framework.h"
#include "SUS.h"
#include "Four_in_a_Row.h"
#include "5x5_Tic_Tac_Toe.h"
#include "Word_Tic_Tac_Toe.h"
#include "Misere_Tic_Tac_Toe.h"
#include "Diamond_Tic_Tace_Toe.h"
#include "4x4_Tic_Tac_Toe.h"
#include "Pyramid_Tic_Tac_Toe.h"
#include "Numerical_Tic_Tac_Toe.h"
#include "Infinity_Tic_Tac_Toe.h"
#include "Memory_Tic_Tac_Toe.h"

// Game 1 (SUS)
void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 2 (Four-in-a-Row)
void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 3 (5 x5 Tic-Tac-Toe)
void play_5x5_tic_tac_toe() {
    auto ui = std::make_shared<fui>();
    auto board = std::make_shared<fivebyfiveboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 4 (Word Tic-Tac-Toe)
void play_word_tic_tac_toe() {
    auto ui = std::make_shared<wordui>();
    auto board = std::make_shared<wordboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
// Game 5 (Misere Tic-Tac-Toe)
void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 6 (Diamond Tic-Tac-Toe)
void play_diamond_xo() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 7 (4x4 Tic-Tac-Toe)
void play_xo4() {
    auto ui = std::make_shared<XO4ConsoleUI>();
    auto board = std::make_shared<XO4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 8 (Pyramid Tic-Tac-Toe)
void play_pyramid_xo() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 9 (Numerical Tic-Tac-Toe)
void play_numerical_xo() {
    auto ui = std::make_shared<NumXOConsoleUI>();
    auto board = std::make_shared<NumXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

// Game 11 (Infinity Tic-Tac-Toe)
void play_infinity_xo() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// Game 13 (Memory Tic-Tac-Toe)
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
                  << "  [1] SUS\n"
                  << "  [2] Four-in-a-Row\n"
                  << "  [3] 5 x5 Tic-Tac-Toe\n"
                  << "  [4] Word Tic-Tac-Toe\n"
                  << "  [5] Misere Tic-Tac-Toe\n"
                  << "  [6] Diamond X-O\n"
                  << "  [7] 4x4 Tic-Tac-Toe\n"
                  << "  [8] Pyramid Tic-Tac-Toe\n"
                  << "  [9] Numerical X-O (3x3)\n"
                  << "  [10] Infinity Tic-Tac-Toe (#11)\n"
                  << "  [11] Memory Tic-Tac-Toe (#13)\n"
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
            play_SUS();
            break;
        case 2:
            play_four_in_a_row();
            break;
        case 3:
            play_5x5_tic_tac_toe();
            break;
        case 4:
            play_word_tic_tac_toe();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond_xo();
            break;  
        case 7:
            play_xo4();
            break;
        case 8:
            play_pyramid_xo();
            break;
        case 9:
            play_numerical_xo();
            break;
        case 10:
            play_infinity_xo();
            break;
        case 11:
            play_memory_xo();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}