#include "4x4_Tic_Tac_Toe.h"
#include <cstdlib>
#include <algorithm>

// ==================== XO4 Board ====================

XO4Board::XO4Board() : bgf::Board<char>(4, 4, BLANK) {
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
    ++position_counts[position_key()];
}

bool XO4Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x(), y = move.get_y();
    int fx = *move.get_from_x(), fy = *move.get_from_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (s != 'X' && s != 'O') return false;
    if (board[fx][fy] != s || board[x][y] != BLANK) return false;
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false;

    board[fx][fy] = BLANK;
    board[x][y] = s;
    ++n_moves;
    ++position_counts[position_key()];
    return true;
}

bool XO4Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin() || n_moves == 0) return false;
    int x = move.get_x(), y = move.get_y();
    int fx = *move.get_from_x(), fy = *move.get_from_y();
    char s = move.get_symbol();
    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (s != 'X' && s != 'O') return false;
    if (board[x][y] != s || board[fx][fy] != BLANK) return false;
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false;
    board[fx][fy] = s;
    board[x][y] = BLANK;
    --n_moves;

    auto it = position_counts.find(position_key());
    if (it != position_counts.end() && it->second > 0) --it->second;

    return true;
}

bool XO4Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int d = 0; d < 4; ++d) {
                int x = i + 2 * dx[d], y = j + 2 * dy[d];
                if (in_bounds(x, y) && board[i][j] == s &&
                    board[i + dx[d]][j + dy[d]] == s && board[x][y] == s)
                    return true;
            }
        }
    }
    return false;
}

bool XO4Board::is_draw(const bgf::Player<char>& player) const {
    // Threefold repetition is a draw, and so is a blocked next player.
    auto it = position_counts.find(position_key());
    if (it != position_counts.end() && it->second >= 3) return true;

    char opponent = player.get_symbol() == 'X' ? 'O' : 'X';
    return !is_win(player) && get_valid_moves(opponent).empty();
}

std::string XO4Board::position_key() const {
    std::string key;
    key.reserve(16);
    for (const auto& row : board)
        for (char c : row) key += c;
    return key;
}

std::unique_ptr<bgf::Board<char>> XO4Board::clone() const {
    return std::make_unique<XO4Board>(*this);
}

std::vector<bgf::Move<char>> XO4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    int dx[] = {-1, 1, 0, 0};
    int dy[] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (board[i][j] != symbol || symbol == BLANK) continue;
            for (int d = 0; d < 4; ++d) {
                int x = i + dx[d], y = j + dy[d];
                if (in_bounds(x, y) && board[x][y] == BLANK)
                    moves.emplace_back(x, y, symbol, i, j);
            }
        }
    }
    return moves;
}

// ==================== XO4 MinimaxPlayer ====================

XO4MinimaxPlayer::XO4MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char XO4MinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int XO4MinimaxPlayer::evaluate(const bgf::Board<char>& board) const {
    char mine = symbol;
    char theirs = opponent_symbol();
    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};
    int score = 0;

    // Open two-in-a-rows: two of a symbol and one empty cell in a line of three.
    for (int d = 0; d < 4; ++d) {
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                int x = i + 2 * dx[d], y = j + 2 * dy[d];
                if (!board.in_bounds(x, y)) continue;

                char a = board.get_cell(i, j);
                char b = board.get_cell(i + dx[d], j + dy[d]);
                char c = board.get_cell(x, y);

                int blanks = (a == ' ') + (b == ' ') + (c == ' ');
                if (blanks != 1) continue;

                if (a == mine && b == mine) ++score;
                else if (a == mine && c == mine) ++score;
                else if (b == mine && c == mine) ++score;
                else if (a == theirs && b == theirs) --score;
                else if (a == theirs && c == theirs) --score;
                else if (b == theirs && c == theirs) --score;
            }
        }
    }
    score *= 5;

    // A small bonus for the four centre cells.
    const int centre[4][2] = { {1,1}, {1,2}, {2,1}, {2,2} };
    for (const auto& p : centre) {
        char cell = board.get_cell(p[0], p[1]);
        if (cell == mine) ++score;
        else if (cell == theirs) --score;
    }

    return score;
}

int XO4MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
                              bool is_maximizing) const {
    bgf::Player<char> self(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self)) return 100 - depth;
    if (sim_board.is_win(opponent)) return depth - 100;

    char turn = is_maximizing ? symbol : opponent_symbol();
    auto moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;

    // Stop after four moves, including the original candidate move.
    if (depth == 4) return evaluate(sim_board);

    int best_score = is_maximizing ? -1000 : 1000;
    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing)
            best_score = std::max(best_score, score);
        else
            best_score = std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> XO4MinimaxPlayer::choose_move() {
    if (!get_board_ptr()) return std::nullopt;
    auto sim_board = get_board_ptr()->clone();
    if (!sim_board) return std::nullopt;

    int best_score = -1000;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : sim_board->get_valid_moves(symbol)) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== XO4 ConsoleUI ====================

XO4ConsoleUI::XO4ConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<XO4MinimaxPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> XO4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter from_row from_col to_row to_col (0 to 3): ";
    while (!(std::cin >> fx >> fy >> x >> y) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 ||
           x < 0 || x > 3 || y < 0 || y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter four numbers between 0 and 3: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol(), fx, fy);
}
