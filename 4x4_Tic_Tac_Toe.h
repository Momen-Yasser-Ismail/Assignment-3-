#pragma once
#include "BoardGame_Framework.h"
#include <map>
#include <string>

class XO4Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::map<std::string, int> position_counts;

    std::string position_key() const;
public:
    XO4Board();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class XO4MinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    XO4MinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class XO4ConsoleUI : public bgf::ConsoleUI<char> {
public:
    XO4ConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
