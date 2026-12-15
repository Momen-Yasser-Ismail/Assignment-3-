#pragma once
 
#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MemoryBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '#';
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    std::vector<std::vector<char>> get_display_matrix() const override;

private:
    bool has_line(char symbol) const;
};

class MemoryAIPlayer : public bgf::Player<char> {
public:
    MemoryAIPlayer(std::string name, char symbol)
        : Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override;
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI() : ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
