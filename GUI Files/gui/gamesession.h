#pragma once
// Bridge between the GUI and the game classes in legacy_game_logic.
#include <memory>
#include <string>
#include <vector>
#include <optional>
#include <utility>

struct PlayerSetup { std::string name; int type = 0; }; // 0 Human, 1 Random, 2 Smart AI

struct GuiMove { int x = -1, y = -1, value = 0; int fx = -1, fy = -1; };

class GameSession {
public:
    virtual ~GameSession() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual int cell(int r, int c) const = 0;          // what the screen may show
    virtual int current() const = 0;                   // 0 or 1
    virtual int status() const = 0;                    // 0 running, 1 win, 2 draw
    virtual int winner() const = 0;
    virtual int symbol(int player) const = 0;
    virtual std::vector<GuiMove> validMoves() const = 0;
    virtual bool play(const GuiMove &m) = 0;
    virtual std::optional<GuiMove> think() = 0;        // Random / AI choice (safe on a worker thread)
    virtual int score(int /*player*/) const { return -1; }
    virtual std::vector<int> numbers() const { return {}; }
};

// id is the game number shown in the menu. susFirst is 'S' or 'U'.
std::shared_ptr<GameSession> makeSession(int id, const PlayerSetup &p1, const PlayerSetup &p2, char susFirst);
