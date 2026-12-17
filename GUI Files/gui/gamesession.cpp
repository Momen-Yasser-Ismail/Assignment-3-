#include "gamesession.h"
#include "BoardGame_Framework.h"
#include "SUS.h"
#include "Four_in_a_Row.h"
#include "5x5_Tic_Tac_Toe.h"
#include "Word_Tic_Tac_Toe.h"
#include "Misere_Tic_Tac_Toe.h"
#include "Diamond_Tic_Tace_Toe.h"
#include "4x4_Tic_Tac_Toe.h"
#include "Pyramid_Tic_Tac_Toe.h"
#include "Numerical_Tic_Tac_Toe.h"
#include "Infinity_Tic_Tac_Toe.h"
#include "Memory_Tic_Tac_Toe.h"

namespace {

template <typename T>
class Session : public GameSession {
    std::shared_ptr<bgf::Board<T>> board;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players;
    bgf::GameEngine<T> engine;
    int turn = 0, win = -1;
public:
    Session(std::shared_ptr<bgf::Board<T>> b, std::array<std::shared_ptr<bgf::Player<T>>, 2> p)
        : board(b), players(p), engine(b, p) {}

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }
    int cell(int r, int c) const override { return board->get_display_matrix()[r][c]; }
    int current() const override { return turn; }
    int winner() const override { return win; }
    int symbol(int i) const override { return players[i]->get_symbol(); }
    int status() const override {
        auto s = engine.get_status();
        if (s == bgf::GameStatus::IN_PROGRESS) return 0;
        return s == bgf::GameStatus::DRAW ? 2 : 1;
    }
    static GuiMove toGui(const bgf::Move<T> &m) {
        GuiMove g{m.get_x(), m.get_y(), static_cast<int>(m.get_symbol())};
        if (m.has_origin()) { g.fx = *m.get_from_x(); g.fy = *m.get_from_y(); }
        return g;
    }
    std::vector<GuiMove> validMoves() const override {
        std::vector<GuiMove> out;
        if (status() != 0) return out;
        for (const auto &m : board->get_valid_moves(players[turn]->get_symbol())) out.push_back(toGui(m));
        return out;
    }
    bool play(const GuiMove &g) override {
        const T v = static_cast<T>(g.value);
        const bgf::Move<T> m = g.fx < 0 ? bgf::Move<T>(g.x, g.y, v) : bgf::Move<T>(g.x, g.y, v, g.fx, g.fy);
        if (!engine.submit_move(m)) return false;
        if (engine.get_status() == bgf::GameStatus::WIN) win = turn;
        else if (engine.get_status() == bgf::GameStatus::LOSE) win = 1 - turn;
        else if (engine.get_status() == bgf::GameStatus::IN_PROGRESS) turn = 1 - turn;
        return true;
    }
    std::optional<GuiMove> think() override {
        auto m = players[turn]->choose_move();
        if (!m) return std::nullopt;
        return toGui(*m);
    }
    int score(int i) const override {
        if (auto *sus = dynamic_cast<SUSBoard *>(board.get()))
            return sus->get_score(static_cast<char>(players[i]->get_symbol()));
        if (auto *five = dynamic_cast<fivebyfiveboard *>(board.get()))
            return five->count_three(static_cast<char>(players[i]->get_symbol()));
        return -1;
    }
    std::vector<int> numbers() const override {
        if (auto *n = dynamic_cast<NumXOBoard *>(board.get()))
            return n->get_available_numbers(turn == 0 ? 1 : 2);
        return {};
    }
};

template <typename T, typename AI, typename Rnd = bgf::RandomPlayer<T>>
std::shared_ptr<bgf::Player<T>> makePlayer(const PlayerSetup &s, T sym) {
    if (s.type == 1) return std::make_shared<Rnd>(s.name, sym);
    if (s.type == 2) return std::make_shared<AI>(s.name, sym);
    return std::make_shared<bgf::Player<T>>(s.name, sym, bgf::PlayerType::HUMAN);
}

template <typename B, typename AI, typename Rnd = bgf::RandomPlayer<char>>
std::shared_ptr<GameSession> make(const PlayerSetup &a, const PlayerSetup &b, char s1 = 'X', char s2 = 'O') {
    return std::make_shared<Session<char>>(std::make_shared<B>(),
        std::array<std::shared_ptr<bgf::Player<char>>, 2>{makePlayer<char, AI, Rnd>(a, s1),
                                                          makePlayer<char, AI, Rnd>(b, s2)});
}

} // namespace

std::shared_ptr<GameSession> makeSession(int id, const PlayerSetup &a, const PlayerSetup &b, char susFirst) {
    switch (id) {
    case 1:  return make<SUSBoard, SUSMinimaxPlayer>(a, b, susFirst, susFirst == 'S' ? 'U' : 'S');
    case 2:  return make<FourInARowBoard, FourInARowMinimaxPlayer>(a, b);
    case 3:  return make<fivebyfiveboard, fiveplayer>(a, b);
    case 4:  return make<wordboard, wordplayer, wordrandomplayer>(a, b);
    case 5:  return make<MisereBoard, MisereMinimaxPlayer>(a, b);
    case 6:  return make<DiamondBoard, DiamondMinimaxPlayer>(a, b);
    case 7:  return make<XO4Board, XO4MinimaxPlayer>(a, b);
    case 8:  return make<PyramidBoard, PyramidMinimaxPlayer>(a, b);
    case 9:
        return std::make_shared<Session<int>>(std::make_shared<NumXOBoard>(),
            std::array<std::shared_ptr<bgf::Player<int>>, 2>{makePlayer<int, NumXOMinimaxPlayer>(a, 1),
                                                             makePlayer<int, NumXOMinimaxPlayer>(b, 2)});
    case 11: return make<InfinityBoard, InfinitySmartPlayer>(a, b);
    default: return make<MemoryBoard, MemoryAIPlayer>(a, b);
    }
}
