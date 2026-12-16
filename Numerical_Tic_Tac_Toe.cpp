#include "Numerical_Tic_Tac_Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== Numerical Board ====================

NumXOBoard::NumXOBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumXOBoard::is_valid_number(int num, int turn_symbol) const {
    if (num < 1 || num > 9 || used_numbers.count(num)) return false;
    return (turn_symbol == 1) ? (num % 2 == 1) : (num % 2 == 0);
}

bool NumXOBoard::sum_is_15(int a, int b, int c) const {
    return a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15);
}

bool NumXOBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();
    int turn_symbol = (n_moves % 2 == 0) ? 1 : 2;

    if (!in_bounds(x, y) || board[x][y] != BLANK || !is_valid_number(num, turn_symbol)) {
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

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    used_numbers.erase(board[x][y]);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumXOBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0; i < 3; ++i) {
        if (sum_is_15(board[i][0], board[i][1], board[i][2]) ||
            sum_is_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }
    return sum_is_15(board[0][0], board[1][1], board[2][2]) ||
           sum_is_15(board[0][2], board[1][1], board[2][0]);
}

bool NumXOBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumXOBoard::clone() const {
    return std::make_unique<NumXOBoard>(*this);
}

std::vector<int> NumXOBoard::get_available_numbers(int symbol) const {
    std::vector<int> nums;
    for (int n = 1; n <= 9; ++n) {
        if (is_valid_number(n, symbol)) nums.push_back(n);
    }
    return nums;
}

std::vector<bgf::Move<int>> NumXOBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    std::vector<int> nums = get_available_numbers(symbol);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                for (int n : nums) {
                    moves.emplace_back(r, c, n);
                }
            }
        }
    }
    return moves;
}

// ==================== Numerical MinimaxPlayer ====================

NumXOMinimaxPlayer::NumXOMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {}

int NumXOMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool maximizing) const {
    int opp_sym = (symbol == 1) ? 2 : 1;
    bgf::Player<int> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp("Opponent", opp_sym, bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me)) return 10 - depth;
    if (sim_board.is_win(opp)) return depth - 10;
    if (sim_board.is_draw(me) || depth >= 5) return 0;

    int turn_sym = maximizing ? symbol : opp_sym;
    auto moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !maximizing);
        sim_board.undo_move(move);
        best = maximizing ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

std::optional<bgf::Move<int>> NumXOMinimaxPlayer::choose_move() {
    const auto* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move;

    for (const auto& move : moves) {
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

// ==================== Numerical ConsoleUI ====================

NumXOConsoleUI::NumXOConsoleUI() : bgf::ConsoleUI<int>(3) {}

std::shared_ptr<bgf::Player<int>> NumXOConsoleUI::make_player(
    const std::string& label, int symbol, const std::string& hint) {
    std::cout << "\n--- " << label << " (" << hint << ") ---\n";
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<NumXOMinimaxPlayer>(name, symbol);
    }
    return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumXOConsoleUI::setup_players() {
    return {
        make_player("Player 1", 1, "Odd: 1, 3, 5, 7, 9"),
        make_player("Player 2", 2, "Even: 2, 4, 6, 8")
    };
}

std::optional<bgf::Move<int>> NumXOConsoleUI::get_human_move(const bgf::Player<int>& player) {
    if (const auto* num_board = dynamic_cast<const NumXOBoard*>(player.get_board_ptr())) {
        auto avail = num_board->get_available_numbers(player.get_symbol());
        std::cout << "\nAvailable numbers for " << player.get_name() << ": ";
        for (size_t i = 0; i < avail.size(); ++i) {
            std::cout << avail[i] << (i + 1 < avail.size() ? ", " : "\n");
        }
    }

    int x, y, num;
    std::cout << player.get_name() << " (Player " << player.get_symbol()
              << "), enter x y (0..2) and number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter three numbers (x y number): ";
    }

    return bgf::Move<int>(x, y, num);
}