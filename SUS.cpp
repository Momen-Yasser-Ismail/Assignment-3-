#include "SUS.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool SUSBoard::is_sus_line(int x1, int y1, int x2, int y2, int x3, int y3) const {
    return board[x1][y1] == 'S' &&
        board[x2][y2] == 'U' &&
        board[x3][y3] == 'S';
}

int SUSBoard::count_sus_lines() const {
    int count = 0;

    for (int i = 0; i < 3; ++i) {
        if (is_sus_line(i, 0, i, 1, i, 2)) ++count;
        if (is_sus_line(0, i, 1, i, 2, i)) ++count;
    }

    if (is_sus_line(0, 0, 1, 1, 2, 2)) ++count;
    if (is_sus_line(0, 2, 1, 1, 2, 0)) ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        (sym != 'S' && sym != 'U')) {
        return false;
    }

    int old_count = count_sus_lines();

    board[x][y] = sym;
    ++n_moves;

    int new_count = count_sus_lines();
    int points = new_count - old_count;

    if (sym == 'S') {
        scoreS += points;
    }
    else {
        scoreU += points;
    }

    move_history.push_back({ x, y, sym, points });
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (move_history.empty() || !in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    const MoveRecord& last_move = move_history.back();

    if (last_move.x != x || last_move.y != y ||
        last_move.symbol != move.get_symbol()) {
        return false;
    }

    if (last_move.symbol == 'S') {
        scoreS -= last_move.points;
    }
    else {
        scoreU -= last_move.points;
    }

    board[x][y] = BLANK;
    --n_moves;
    move_history.pop_back();

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'S') ? 'U' : 'S';

    return get_score(symbol) > get_score(opponent);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'S') ? 'U' : 'S';

    return get_score(symbol) < get_score(opponent);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'S') ? 'U' : 'S';

    return get_score(symbol) == get_score(opponent);
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return scoreS;
    if (symbol == 'U') return scoreU;
    return 0;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }

        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    char first_symbol = ' ';

    while (first_symbol != 'S' && first_symbol != 'U') {
        std::cout << "\nPlayer 1, choose your letter (S/U): ";
        std::cin >> first_symbol;

        if (first_symbol >= 'a' && first_symbol <= 'z') {
            first_symbol = static_cast<char>(first_symbol - 'a' + 'A');
        }
    }

    char second_symbol = (first_symbol == 'S') ? 'U' : 'S';

    std::cout << "Player 1 will use " << first_symbol << ".\n";
    std::cout << "Player 2 will use " << second_symbol << ".\n";

    players = {
        create_player("Player 1", first_symbol),
        create_player("Player 2", second_symbol)
    };

    return players;
}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    if (!players[0] || !players[1]) return;

    const SUSBoard* board = dynamic_cast<const SUSBoard*>(players[0]->get_board_ptr());

    if (!board) return;

    std::cout << "Score: " << players[0]->get_name() << " (" << players[0]->get_symbol()
        << ") " << board->get_score(players[0]->get_symbol())
        << "   " << players[1]->get_name() << " (" << players[1]->get_symbol()
        << ") " << board->get_score(players[1]->get_symbol()) << "\n";
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid move. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
