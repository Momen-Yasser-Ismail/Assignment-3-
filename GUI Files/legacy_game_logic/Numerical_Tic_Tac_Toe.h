#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class NumXOBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    std::set<int> used_numbers;

    bool is_valid_number(int num, int turn_symbol) const;
    bool sum_is_15(int a, int b, int c) const;

public:
    NumXOBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    std::vector<int> get_available_numbers(int symbol) const;
};

class NumXOMinimaxPlayer : public bgf::Player<int> {
private:
    int minimax(bgf::Board<int>& sim_board, int depth, bool maximizing) const;

public:
    NumXOMinimaxPlayer(std::string name, int symbol);
    std::optional<bgf::Move<int>> choose_move() override;
};

class NumXOConsoleUI : public bgf::ConsoleUI<int> {
private:
    std::shared_ptr<bgf::Player<int>> make_player(const std::string& label, int symbol, const std::string& hint);

public:
    NumXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};