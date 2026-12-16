#include "Four_in_a_Row.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

int FourInARowBoard::get_lowest_empty_row(int column) const {
    if (column < 0 || column >= columns) return -1;

    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            return row;
        }
    }

    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK ||
        (symbol != 'X' && symbol != 'O')) {
        return false;
    }

    if (get_lowest_empty_row(column) != row) {
        return false;
    }

    board[row][column] = symbol;
    ++n_moves;
    move_history.push_back({ row, column, symbol });

    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    if (move_history.empty()) return false;

    const MoveRecord& last_move = move_history.back();

    if (last_move.row != move.get_x() ||
        last_move.column != move.get_y() ||
        last_move.symbol != move.get_symbol()) {
        return false;
    }

    board[last_move.row][last_move.column] = BLANK;
    --n_moves;
    move_history.pop_back();

    return true;
}

bool FourInARowBoard::check_direction(
    int row,
    int column,
    int row_step,
    int column_step,
    char symbol
) const {
    for (int i = 0; i < 4; ++i) {
        int r = row + i * row_step;
        int c = column + i * column_step;

        if (!in_bounds(r, c) || board[r][c] != symbol) {
            return false;
        }
    }

    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != symbol) continue;

            if (check_direction(row, column, 0, 1, symbol) ||
                check_direction(row, column, 1, 0, symbol) ||
                check_direction(row, column, 1, 1, symbol) ||
                check_direction(row, column, 1, -1, symbol)) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int column = 0; column < columns; ++column) {
        int row = get_lowest_empty_row(column);

        if (row != -1) {
            moves.emplace_back(row, column, symbol);
        }
    }

    return moves;
}

int FourInARowBoard::evaluate_window(
    int count_symbol,
    int count_opponent,
    int count_blank
) const {
    if (count_symbol == 4) return 100;
    if (count_symbol == 3 && count_blank == 1) return 10;
    if (count_symbol == 2 && count_blank == 2) return 3;
    if (count_opponent == 3 && count_blank == 1) return -12;
    if (count_opponent == 2 && count_blank == 2) return -4;

    return 0;
}

int FourInARowBoard::evaluate_position(char symbol) const {
    char opponent = (symbol == 'X') ? 'O' : 'X';
    int score = 0;

    for (int row = 0; row < rows; ++row) {
        if (board[row][3] == symbol) score += 4;
    }

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            int row_steps[4] = { 0, 1, 1, 1 };
            int column_steps[4] = { 1, 0, 1, -1 };

            for (int direction = 0; direction < 4; ++direction) {
                int end_row = row + 3 * row_steps[direction];
                int end_column = column + 3 * column_steps[direction];

                if (!in_bounds(end_row, end_column)) continue;

                int count_symbol = 0;
                int count_opponent = 0;
                int count_blank = 0;

                for (int i = 0; i < 4; ++i) {
                    int r = row + i * row_steps[direction];
                    int c = column + i * column_steps[direction];

                    if (board[r][c] == symbol) ++count_symbol;
                    else if (board[r][c] == opponent) ++count_opponent;
                    else ++count_blank;
                }

                score += evaluate_window(count_symbol, count_opponent, count_blank);
            }
        }
    }

    return score;
}

// ==================== FourInARowMinimaxPlayer ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth,
    int alpha,
    int beta,
    bool is_maximizing
) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100000;
    if (sim_board.is_draw(self_probe)) return 0;

    auto* board = dynamic_cast<FourInARowBoard*>(&sim_board);
    if (depth == 4) {
        return board ? board->evaluate_position(this->symbol) : 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        auto moves = sim_board.get_valid_moves(this->symbol);

        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);

            if (beta <= alpha) break;
        }

        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    auto moves = sim_board.get_valid_moves(opponent_symbol());

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, alpha, beta, true);
        sim_board.undo_move(move);

        best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);

        if (beta <= alpha) break;
    }

    return best_score;
}

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }

        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(2) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), choose a column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Choose a column between 0 and 6: ";
    }

    const auto* board =
        dynamic_cast<const FourInARowBoard*>(player.get_board_ptr());

    if (!board) return std::nullopt;

    int row = board->get_lowest_empty_row(column);
    if (row == -1) return std::nullopt;

    return bgf::Move<char>(row, column, player.get_symbol());
}
