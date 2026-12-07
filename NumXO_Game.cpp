#include "NumXO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== NumXOBoard ====================

NumXOBoard::NumXOBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumXOBoard::is_valid_number_for_symbol(int num, int symbol) const {
    if (num < 1 || num > 9) {
        return false;
    }
    // Player 1 uses odd numbers (1, 3, 5, 7, 9); Player 2 uses even numbers (2, 4, 6, 8)
    if (symbol == 1) {
        return (num % 2) == 1;
    }
    if (symbol == 2) {
        return (num % 2) == 0;
    }
    return false;
}

bool NumXOBoard::line_sums_to_15(int a, int b, int c) const {
    return a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15);
}

bool NumXOBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();
    int turn_symbol = (n_moves % 2 == 0) ? 1 : 2;

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (!is_valid_number_for_symbol(num, turn_symbol)) {
        return false;
    }
    if (used_numbers.count(num) > 0) {
        return false;
    }

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumXOBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int placed_num = board[x][y];
    board[x][y] = BLANK;
    used_numbers.erase(placed_num);
    --n_moves;
    return true;
}

bool NumXOBoard::is_win(const bgf::Player<int>& /*player*/) const {
    for (int i = 0; i < 3; ++i) {
        if (line_sums_to_15(board[i][0], board[i][1], board[i][2]) ||
            line_sums_to_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return line_sums_to_15(board[0][0], board[1][1], board[2][2]) ||
           line_sums_to_15(board[0][2], board[1][1], board[2][0]);
}

bool NumXOBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumXOBoard::clone() const {
    return std::make_unique<NumXOBoard>(*this);
}

std::vector<int> NumXOBoard::get_available_numbers(int symbol) const {
    std::vector<int> available;
    for (int num = 1; num <= 9; ++num) {
        if (is_valid_number_for_symbol(num, symbol) && used_numbers.count(num) == 0) {
            available.push_back(num);
        }
    }
    return available;
}

std::vector<bgf::Move<int>> NumXOBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    std::vector<int> nums = get_available_numbers(symbol);
    if (nums.empty()) {
        return moves;
    }

    moves.reserve((9 - n_moves) * nums.size());
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : nums) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}

// ==================== NumXOMinimaxPlayer ====================

NumXOMinimaxPlayer::NumXOMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int NumXOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 1) ? 2 : 1;
}

int NumXOMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<int> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    // Limit depth slightly so deep 9-number search stays fast in debug builds
    if (depth >= 5) {
        return 0;
    }

    int turn_sym = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<int>> moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty()) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<int>> NumXOMinimaxPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = std::nullopt;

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

// ==================== NumXOConsoleUI ====================

NumXOConsoleUI::NumXOConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol, const std::string& pool_hint)
        -> std::shared_ptr<bgf::Player<int>> {
        std::cout << "\n--- " << label << " (" << pool_hint << ") ---\n";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<NumXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 1, "Odd: 1, 3, 5, 7, 9"),
        create_player("Player 2", 2, "Even: 2, 4, 6, 8")
    };
}

std::optional<bgf::Move<int>> NumXOConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;

    if (const auto* num_board = dynamic_cast<const NumXOBoard*>(player.get_board_ptr())) {
        std::vector<int> avail = num_board->get_available_numbers(player.get_symbol());
        std::cout << "\nAvailable numbers for " << player.get_name() << ": ";
        for (size_t i = 0; i < avail.size(); ++i) {
            std::cout << avail[i] << (i + 1 < avail.size() ? ", " : "\n");
        }
    }

    std::cout << player.get_name() << " (Player " << player.get_symbol()
              << "), enter x y (0..2) and number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter three numbers (x y number): ";
    }

    return bgf::Move<int>(x, y, num);
}