#include "Infinity_Tic_Tac_Toe.h"
#include <algorithm>

// ==================== Infinity Board ====================

InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char s = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        (s != 'X' && s != 'O') || has_line('X') || has_line('O'))
        return false;

    board[x][y] = s;
    order.emplace_back(x, y);
    ++n_moves;

    // A winning move ends the game before the oldest mark vanishes.
    if (!has_line(s) && order.size() > 6) {
        auto oldest = order.front();
        board[oldest.first][oldest.second] = BLANK;
        order.pop_front();
    }
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    --n_moves;

    for (auto it = order.begin(); it != order.end(); ++it) {
        if (it->first == x && it->second == y) {
            order.erase(it);
            break;
        }
    }
    return true;
}

bool InfinityBoard::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
            return true;
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (has_line('X') || has_line('O')) return moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

// ==================== Infinity MinimaxPlayer ====================

InfinitySmartPlayer::InfinitySmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char InfinitySmartPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int InfinitySmartPlayer::minimax(const bgf::Board<char>& sim_board,
                                 int depth, bool is_maximizing,
                                 int alpha, int beta) const {
    bgf::Player<char> opponent("Opponent", opponent_symbol(),
                               bgf::PlayerType::HUMAN);

    if (sim_board.is_win(*this)) return 100 - depth;
    if (sim_board.is_win(opponent)) return depth - 100;
    if (depth >= 4) return 0;

    char turn = is_maximizing ? symbol : opponent_symbol();
    auto moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;

    int best = is_maximizing ? -1000 : 1000;
    for (const auto& move : moves) {
        auto next = sim_board.clone();
        next->update_board(move);
        int score = minimax(*next, depth + 1, !is_maximizing, alpha, beta);

        if (is_maximizing) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> InfinitySmartPlayer::choose_move() {
    const auto* b = get_board_ptr();
    if (!b) return std::nullopt;
    auto moves = b->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -1000;
    std::vector<bgf::Move<char>> best_moves;
    for (const auto& move : moves) {
        auto sim = b->clone();
        sim->update_board(move);
        int score = minimax(*sim, 1, false, -1000, 1000);
        if (score > best_score) {
            best_score = score;
            best_moves.clear();
        }
        if (score == best_score) best_moves.push_back(move);
    }

    // Random tie-breaking helps avoid repeating the same moves.
    static std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== Infinity ConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        auto type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<InfinitySmartPlayer>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    };
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
