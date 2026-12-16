#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr int SIZE = 7;
    static constexpr char BLANK = '.';
    static constexpr char OUTSIDE = ' ';

    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    DiamondBoard();

    static bool is_inside(int r, int c) {
        return std::abs(r - 3) + std::abs(c - 3) <= 3;
    }

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

private:
    bool has_line(char symbol, int length, int dir) const;
};

class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;
    static constexpr int WIN_SCORE = 1000000;

    char opponent_symbol() const;
    int score_for(const bgf::Board<char>& board, char s) const;
    int evaluate(const bgf::Board<char>& board) const;
    std::vector<bgf::Move<char>> ordered_moves(const bgf::Board<char>& board, char s) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
