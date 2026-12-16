#pragma once

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class wordboard : public bgf::Board<char> {
    private:
        static constexpr char empty = ' ' ;

        static const std::unordered_set<std::string>& dictionary();

        bool is_word(int x1, int y1, int x2, int y2, int x3, int y3) const;

    public:
        wordboard();

        bool update_board(const bgf::Move<char>& move) override ;

        bool undo_move(const bgf::Move<char>& move) override ;

        bool has_word() const;

        bool is_win(const bgf::Player<char>& player) const override;

        bool is_draw(const bgf::Player<char>& player) const override ;

        std::unique_ptr<bgf::Board<char>> clone() const override;

        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class wordplayer : public bgf::Player<char> {

    private:

        int minimax(wordboard& sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

    public:

        wordplayer(std::string name, char symbol);

        std::optional<bgf::Move<char>> choose_move() override;
};

class wordrandomplayer : public bgf::Player<char> {

    public:

        wordrandomplayer(std::string name, char symbol);

        std::optional<bgf::Move<char>> choose_move() override;
};

class wordui : public bgf::ConsoleUI<char> {

    public:
        wordui();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override ;

        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>&) override;

};
