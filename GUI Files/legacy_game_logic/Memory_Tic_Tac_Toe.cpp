#include "Memory_Tic_Tac_Toe.h"
using namespace bgf;


// ==================== Memory Board ====================

MemoryBoard::MemoryBoard() : Board<char>(3, 3, BLANK) {}

bool MemoryBoard::update_board(const Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char s = move.get_symbol();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;
    if (s != 'X' && s != 'O') return false;
    board[x][y] = s;
    ++n_moves;
    return true;
}

bool MemoryBoard::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    return false;
}

bool MemoryBoard::is_win(const Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool MemoryBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

bool MemoryBoard::undo_move(const Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    bool over = has_line('X') || has_line('O') || n_moves == 9;
    if (over) return board; // reveal everything at the end

    auto shown = board;
    for (auto& row : shown)
        for (auto& c : row)
            if (c != BLANK) c = HIDDEN;
    return shown;
}


// ==================== Memory AI Player ====================

std::optional<Move<char>> MemoryAIPlayer::choose_move() {
    const Board<char>* b = get_board_ptr();
    if (!b) return std::nullopt;

    const auto& m = b->get_board_matrix();
    const char me = symbol;
    const char opp = (me == 'X') ? 'O' : 'X';

    auto completes = [&](int x, int y, char s) {
        auto t = m;
        t[x][y] = s;
        for (int i = 0; i < 3; ++i) {
            if (t[i][0] == s && t[i][1] == s && t[i][2] == s) return true;
            if (t[0][i] == s && t[1][i] == s && t[2][i] == s) return true;
        }
        if (t[0][0] == s && t[1][1] == s && t[2][2] == s) return true;
        if (t[0][2] == s && t[1][1] == s && t[2][0] == s) return true;
        return false;
    };

    // 1) win  2) block
    for (char s : { me, opp })
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                if (m[i][j] == MemoryBoard::BLANK && completes(i, j, s))
                    return Move<char>(i, j, me);

    // 3) center, 4) corners, 5) edges
    const int order[9][2] = { {1,1},{0,0},{0,2},{2,0},{2,2},{0,1},{1,0},{1,2},{2,1} };
    for (auto& p : order)
        if (m[p[0]][p[1]] == MemoryBoard::BLANK)
            return Move<char>(p[0], p[1], me);

    return std::nullopt;
}


// ==================== Memory ConsoleUI ====================

std::array<std::shared_ptr<Player<char>>, 2> MemoryConsoleUI::setup_players() {
    std::array<std::shared_ptr<Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            players[i] = std::make_shared<RandomPlayer<char>>(name, symbols[i]);
            break;
        case PlayerType::AI:
            players[i] = std::make_shared<MemoryAIPlayer>(name, symbols[i]);
            break;
        default:
            players[i] = std::make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
            break;
        }
    }
    return players;
}

std::optional<Move<char>> MemoryConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}
