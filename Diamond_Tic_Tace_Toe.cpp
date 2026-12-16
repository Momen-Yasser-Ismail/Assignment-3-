#include "Diamond_Tic_Tace_Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== Diamond Board ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, OUTSIDE) {
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            if (is_inside(r, c)) board[r][c] = BLANK;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == OUTSIDE) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::has_line(char s, int length, int dir) const {
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            int k = 0;
            while (k < length) {
                int nr = r + k * DIRS[dir][0];
                int nc = c + k * DIRS[dir][1];
                if (!in_bounds(nr, nc) || board[nr][nc] != s) break;
                ++k;
            }
            if (k == length) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int four = 0; four < 4; ++four) {
        if (!has_line(s, 4, four)) continue;

        for (int three = 0; three < 4; ++three) {
            if (three != four && has_line(s, 3, three)) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== Diamond MinimaxPlayer ====================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::score_for(const bgf::Board<char>& board, char s) const {
    int best3[4] = { 0 };
    int best4[4] = { 0 };
    int potential = 0;

    for (int length = 3; length <= 4; ++length) {
        for (int d = 0; d < 4; ++d) {
            for (int r = 0; r < DiamondBoard::SIZE; ++r) {
                for (int c = 0; c < DiamondBoard::SIZE; ++c) {
                    int count = 0, k = 0;
                    for (; k < length; ++k) {
                        int nr = r + k * DiamondBoard::DIRS[d][0];
                        int nc = c + k * DiamondBoard::DIRS[d][1];
                        if (!board.in_bounds(nr, nc)) break;

                        char cell = board.get_cell(nr, nc);
                        if (cell == s) ++count;
                        else if (cell != DiamondBoard::BLANK) break; 
                    }
                    if (k != length) continue;

                    potential += count * count;
                    int& best = (length == 3) ? best3[d] : best4[d];
                    best = std::max(best, count);
                }
            }
        }
    }

    int pair = 0;
    for (int four = 0; four < 4; ++four)
        for (int three = 0; three < 4; ++three)
            if (four != three) pair = std::max(pair, best4[four] + best3[three]);

    return potential + 10 * pair * pair;
}

int DiamondMinimaxPlayer::evaluate(const bgf::Board<char>& board) const {
    return score_for(board, this->symbol) - score_for(board, opponent_symbol());
}

std::vector<bgf::Move<char>> DiamondMinimaxPlayer::ordered_moves(const bgf::Board<char>& board, char s) const {
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(s);
    auto distance = [](const bgf::Move<char>& m) {
        return std::abs(m.get_x() - 3) + std::abs(m.get_y() - 3);
    };
    std::stable_sort(moves.begin(), moves.end(),
        [&](const bgf::Move<char>& a, const bgf::Move<char>& b) { return distance(a) < distance(b); });
    return moves;
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {

    char last_symbol = is_maximizing ? opponent_symbol() : this->symbol;
    bgf::Player<char> last_probe("Probe", last_symbol, bgf::PlayerType::AI);

    if (sim_board.is_win(last_probe)) {
        return is_maximizing ? depth - WIN_SCORE : WIN_SCORE - depth;
    }
    if (sim_board.is_draw(last_probe)) return 0;
    if (depth == MAX_DEPTH) return evaluate(sim_board);

    char to_move = is_maximizing ? this->symbol : opponent_symbol();
    int best_score = is_maximizing ? std::numeric_limits<int>::min()
                                   : std::numeric_limits<int>::max();

    for (const auto& move : ordered_moves(sim_board, to_move)) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, score);
        }
        else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, score);
        }
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : ordered_moves(*sim_board, this->symbol)) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, best_score, std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== Diamond ConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    const int size = DiamondBoard::SIZE;
    auto inside = [](int r, int c) {
        return r >= 0 && r < DiamondBoard::SIZE && DiamondBoard::is_inside(r, c);
    };

    auto print_border = [&](int r) {
        std::string line = "   ";
        for (int c = 0; c < size; ++c) {
            bool here = inside(r - 1, c) || inside(r, c);
            bool left = c > 0 && (inside(r - 1, c - 1) || inside(r, c - 1));
            line += (here || left) ? "+" : " ";
            line += here ? "---" : "   ";
        }
        if (inside(r - 1, size - 1) || inside(r, size - 1)) line += "+";
        std::cout << line << "\n";
    };

    std::cout << "\n   ";
    for (int c = 0; c < size; ++c) std::cout << "  " << c << " ";
    std::cout << "\n";

    for (int r = 0; r < size; ++r) {
        print_border(r);
        std::cout << " " << r << " ";
        for (int c = 0; c < size; ++c) {
            bool here = inside(r, c);
            std::cout << ((here || (c > 0 && inside(r, c - 1))) ? "|" : " ");
            if (here) std::cout << " " << matrix[r][c] << " ";
            else std::cout << "   ";
        }
        if (inside(r, size - 1)) std::cout << "|";
        std::cout << "\n";
    }
    print_border(size);
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    display_message("### Diamond Tic-Tac-Toe ###\n");

    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 6): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6
        || !DiamondBoard::is_inside(x, y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please choose a cell inside the diamond: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
