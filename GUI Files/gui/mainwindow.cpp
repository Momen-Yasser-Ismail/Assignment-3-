// All screens are drawn on a 1270 x 952 canvas (the size of the PDF design) and scaled to the window.
#include "mainwindow.h"
#include "gamesession.h"
#include "sound.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QSettings>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QThread>
#include <QTimer>
#include <cmath>
#include <functional>

namespace {

struct Theme { QColor bg, glow, card, card2, line, text, muted, accent, onAccent, grid; };
const Theme THEMES[3] = { // candy night, daylight, lagoon
    {"#160d3a", "#3b1f78", "#261a5c", "#382880", "#5a45ab", "#fbf8ff", "#c3b6f2", "#ff5d8f", "#2a0717", "#9b87e0"},
    {"#f2f4ff", "#d5dcff", "#ffffff", "#eaedff", "#c5ccf5", "#1d1850", "#565291", "#e0356f", "#ffffff", "#8b88c4"},
    {"#04282f", "#0a5560", "#0b3b45", "#125260", "#24808c", "#effffd", "#a5dcd8", "#ffd23f", "#2b2100", "#62b7ba"}};
const QColor BLUE("#22b8f0"), ORANGE("#ff9f1c"), RED("#ff4d5e");

struct Info { int id; const char *name; const char *how; const char *win; };
const Info GAMES[11] = {
    {1, "SUS", "Take turns placing your letter (S or U) in an empty cell. Every S-U-S completed scores a point.", "Board full: most points wins."},
    {2, "Four-in-a-Row", "Pick a column; your disc drops to the lowest empty cell.", "Line up four of your discs."},
    {3, "5 x 5 Tic-Tac-Toe", "Place X or O on the 5 x 5 board until 24 moves are played.", "Most three-in-a-row lines wins."},
    {4, "Word Tic-Tac-Toe", "Pick a letter, then an empty cell.", "Complete a 3-letter word from the dictionary."},
    {5, "Misère Tic-Tac-Toe", "Normal moves, but avoid making three in a row.", "Three in a row loses."},
    {6, "Diamond Tic-Tac-Toe", "Play on the diamond-shaped board.", "Make a line of 3 and a line of 4 in two different directions."},
    {7, "4 x 4 Tic-Tac-Toe", "Click one of your marks, then an adjacent empty cell.", "Make three in a row."},
    {8, "Pyramid Tic-Tac-Toe", "Place your mark in the pyramid.", "Make three in a row."},
    {9, "Numerical Tic-Tac-Toe", "Player 1 uses odd numbers, player 2 even numbers. Pick a number, then a cell.", "Make a line that adds up to 15."},
    {11, "Infinity Tic-Tac-Toe", "Only six marks stay on the board; the oldest one disappears.", "Make three in a row."},
    {13, "Memory Tic-Tac-Toe", "Marks are hidden once placed. Remember where they are.", "Make three in a row."}};

class Canvas : public QWidget {
    enum Page { Home, Games, Setup, Play };
    Page page = Home;
    int theme = 0, game = 0, popup = -1;
    char susFirst = 'S';
    int types[2] = {0, 2};
    QLineEdit *names[2];
    std::shared_ptr<GameSession> session;
    int picked = -1;          // chosen letter / number
    QPoint from{-1, -1};      // chosen piece in 4 x 4
    bool thinking = false;
    int generation = 0;       // drops AI answers that belong to an old board
    QString note;
    bool winClosed = false;   // the end screen was clicked away
    int wins[2] = {0, 0}, draws = 0; // kept while you stay in the same game
    std::vector<QPoint> fresh;       // cells that are being animated
    QElapsedTimer animClock;
    QTimer animTimer;
    static constexpr int ANIM_MS = 320;
    QElapsedTimer life, pageClock; // drive the non-stop motion and the page fade
    QTimer frame;
    qreal now() const { return life.elapsed() / 1000.0; }
    qreal wave(qreal speed, qreal phase = 0) const { return std::sin(now() * speed + phase); }
    qreal progress() const {
        return animClock.isValid() ? qMin(1.0, animClock.elapsed() / qreal(ANIM_MS)) : 1.0;
    }
    struct Hit { QRectF r; std::function<void()> fn; };
    std::vector<Hit> hits;
    QPointF mouse{-1, -1};

    const Theme &t() const { return THEMES[theme]; }
    qreal scale() const { return qMin(width() / 1270.0, height() / 952.0); }
    QPointF origin() const { return {(width() - 1270 * scale()) / 2, (height() - 952 * scale()) / 2}; }

public:
    Canvas() {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        const char *defaults[2] = {"Player 1", "Computer"};
        for (int i = 0; i < 2; ++i) {
            names[i] = new QLineEdit(defaults[i], this);
            names[i]->setMaxLength(14);
            names[i]->hide();
        }
        QSettings cfg("XOGames", "XO_Games_Qt");
        theme = qBound(0, cfg.value("theme", 0).toInt(), 2);
        for (int i = 0; i < 2; ++i)
            names[i]->setText(cfg.value(QString("name%1").arg(i), defaults[i]).toString());
        life.start();
        pageClock.start();
        connect(&frame, &QTimer::timeout, this, [this] { update(); });
        frame.start(33); // about 30 frames a second, all the time
        animTimer.setInterval(16);
        connect(&animTimer, &QTimer::timeout, this, [this] {
            if (progress() >= 1.0) animTimer.stop();
            update();
        });
    }
    ~Canvas() override { saveSettings(); }

private:
    void saveSettings() const {
        QSettings cfg("XOGames", "XO_Games_Qt");
        cfg.setValue("theme", theme);
        for (int i = 0; i < 2; ++i) cfg.setValue(QString("name%1").arg(i), names[i]->text());
    }

    // ---------- drawing helpers ----------
    void text(QPainter &p, QRectF r, const QString &s, int px, QColor c, bool bold = false,
              int align = Qt::AlignCenter) {
        QFont f;
        f.setFamilies({"Trebuchet MS", "Segoe UI", "DejaVu Sans", "sans-serif"});
        f.setPixelSize(px);
        f.setBold(bold);
        p.setFont(f);
        p.setPen(c);
        p.drawText(r, align | Qt::TextWordWrap, s);
    }
    void box(QPainter &p, QRectF r, QColor fill, QColor border, qreal radius = 16, qreal bw = 1.2) {
        p.setPen(border.alpha() ? QPen(border, bw) : QPen(Qt::NoPen));
        p.setBrush(fill);
        p.drawRoundedRect(r, radius, radius);
    }
    void button(QPainter &p, QRectF r, const QString &label, std::function<void()> fn,
                bool primary = false, int px = 22) {
        const bool hover = r.contains(mouse);
        QColor fill = primary ? t().accent : t().card;
        if (hover) fill = primary ? fill.lighter(110) : t().card2;
        if (primary) {
            QColor g = t().accent;
            for (int k = 3; k >= 1; --k) {
                g.setAlpha(int(22 + 14 * wave(3)));
                const qreal d = k * (3 + 1.5 * wave(3));
                box(p, r.adjusted(-d, -d, d, d), g, Qt::transparent, r.height() / 2 + d);
            }
        }
        box(p, hover ? r.adjusted(-3, -2, 3, 2) : r, fill, primary ? fill : t().line, r.height() / 2);
        text(p, r, label, px, primary ? t().onAccent : t().text, true);
        hits.push_back({r, std::move(fn)});
    }
    void mark(QPainter &p, QPointF c, qreal s, bool cross, QColor col, qreal w, qreal part = 1.0) {
        p.setPen(QPen(col, w, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        if (cross) {
            const qreal a = qMin(1.0, part * 2), b = qMax(0.0, part * 2 - 1);
            p.drawLine(c + QPointF(-s, -s), c + QPointF(-s + 2 * s * a, -s + 2 * s * a));
            if (b > 0) p.drawLine(c + QPointF(s, -s), c + QPointF(s - 2 * s * b, -s + 2 * s * b));
        } else {
            const QRectF o(c.x() - s * 1.1, c.y() - s * 1.1, s * 2.2, s * 2.2);
            p.drawArc(o, 90 * 16, int(-360 * 16 * part));
        }
    }
    // Drifting colour blobs and slowly spinning X / O behind every page.
    void backdrop(QPainter &p) {
        p.fillRect(rect(), t().bg);
        const qreal w = width(), h = height();
        const QColor blobs[3] = {t().glow, BLUE, t().accent};
        for (int i = 0; i < 3; ++i) {
            const QPointF c(w * (.5 + .42 * wave(.23 + i * .07, i * 2.1)), h * (.5 + .4 * wave(.19 + i * .05, i * 4.0)));
            QRadialGradient g(c, qMax(w, h) * .55);
            QColor col = blobs[i];
            col.setAlpha(i ? 55 : 220);
            g.setColorAt(0, col);
            col.setAlpha(0);
            g.setColorAt(1, col);
            p.fillRect(rect(), g);
        }
        for (int i = 0; i < 22; ++i) {
            const qreal size = 9 + (i * 7) % 17, speed = 14 + (i * 11) % 23;
            const qreal y = h + 40 - std::fmod(now() * speed + i * 137.0, h + 80);
            const qreal x = std::fmod(i * 211.0, w) + 22 * wave(.6, i);
            QColor col = i % 2 ? ORANGE : BLUE;
            col.setAlpha(55);
            p.save();
            p.translate(x, y);
            p.rotate(now() * (i % 3 + 1) * 14 + i * 40);
            mark(p, {0, 0}, size, i % 2 == 0, col, size * .32);
            p.restore();
        }
    }
    void header(QPainter &p, const QString &back, std::function<void()> fn) {
        button(p, {53, 35, 110, 52}, back, std::move(fn));
        text(p, {235, 30, 800, 22}, QString("Game %1").arg(GAMES[game].id), 18, t().muted);
        text(p, {235, 52, 800, 48}, GAMES[game].name, 40, t().text, true);
    }

    // ---------- pages ----------
    void drawHome(QPainter &p) {
        QColor x = BLUE, o = ORANGE;
        x.setAlpha(40); o.setAlpha(40);
        mark(p, {105, 120}, 120, true, x, 56);
        mark(p, {1165, 835}, 129, false, o, 56);
        box(p, {292, 170, 686, 612}, t().card, t().line, 36);
        p.save();
        p.translate(635, 284 + 9 * wave(1.8));
        p.rotate(7 * wave(1.1));
        p.translate(-635, -284);
        box(p, {580, 229, 110, 110}, t().card2, t().line, 28);
        p.setPen(QPen(t().grid, 4, Qt::SolidLine, Qt::RoundCap));
        for (int i : {623, 647}) p.drawLine(i, 255, i, 313);
        for (int i : {272, 296}) p.drawLine(606, i, 664, i);
        mark(p, {614, 263}, 5, true, BLUE, 3.5);
        mark(p, {635, 284}, 6, false, ORANGE, 3.5);
        p.restore();
        const qreal shine = std::fmod(now() * 260, 1100.0);
        QLinearGradient g(100 + shine, 0, 640 + shine, 0);
        g.setSpread(QGradient::ReflectSpread);
        g.setColorAt(0, BLUE);
        g.setColorAt(.5, t().accent);
        g.setColorAt(1, ORANGE);
        text(p, {292, 365, 686, 75}, "Games Menu", 60, t().text, true); // sets the font
        p.setPen(QPen(QBrush(g), 1));
        p.drawText(QRectF(292, 365, 686, 75), Qt::AlignCenter, "Games Menu");
        text(p, {365, 455, 540, 70}, "11 Tic-Tac-Toe variations. Pick a game, choose your players and play.", 21, t().muted);
        button(p, {356, 557, 558, 74}, "Start", [this] { go(Games); }, true, 25);
        button(p, {356, 650, 558, 73}, "Exit", [] { qApp->quit(); }, false, 25);
        button(p, {1100, 35, 120, 46}, "Theme", [this] { theme = (theme + 1) % 3; saveSettings(); }, false, 19);
    }

    void preview(QPainter &p, int id, QPointF c) {
        auto lines = [&](int cols, int rows, qreal s) {
            p.setPen(QPen(t().grid, 3.5, Qt::SolidLine, Qt::RoundCap));
            const qreal w = cols * s, h = rows * s, x = c.x() - w / 2, y = c.y() - h / 2;
            const int first = cols == 3 ? 1 : 0, last = cols == 3 ? 1 : 0;
            for (int i = first; i <= cols - last; ++i) p.drawLine(QPointF(x + i * s, y), QPointF(x + i * s, y + h));
            for (int i = first; i <= rows - last; ++i) p.drawLine(QPointF(x, y + i * s), QPointF(x + w, y + i * s));
        };
        auto glyph = [&](int col, int row, const QString &s, QColor colr) {
            text(p, {c.x() - 47 + col * 31.0, c.y() - 47 + row * 31.0, 32, 32}, s, 28, colr, true);
        };
        auto dot = [&](qreal dx, qreal dy, QColor colr) {
            p.setPen(Qt::NoPen); p.setBrush(colr); p.drawEllipse(c + QPointF(dx, dy), 6, 6);
        };
        switch (id) {
        case 1: lines(3, 3, 31); glyph(0, 0, "S", BLUE); glyph(1, 1, "U", ORANGE); glyph(2, 2, "S", BLUE); break;
        case 2: lines(7, 6, 14); dot(0, 21, BLUE); dot(-14, 35, BLUE); dot(0, 35, ORANGE); dot(14, 35, ORANGE); break;
        case 3: lines(5, 5, 18.6); dot(-37, -37, BLUE); dot(0, 0, ORANGE); dot(37, 37, BLUE); break;
        case 4: lines(3, 3, 31); glyph(0, 0, "C", t().text); glyph(1, 0, "A", t().text); glyph(2, 0, "T", t().text); break;
        case 5: lines(3, 3, 31); glyph(0, 0, "O", ORANGE); glyph(1, 1, "O", ORANGE); glyph(2, 2, "O", ORANGE);
            p.setPen(QPen(RED, 4, Qt::SolidLine, Qt::RoundCap)); p.drawLine(c + QPointF(-42, -42), c + QPointF(42, 42)); break;
        case 6: p.save(); p.translate(c); p.rotate(45); p.translate(-c); lines(4, 4, 16); p.restore();
            dot(0, -21, ORANGE); dot(0, 0, BLUE); break;
        case 7: lines(4, 4, 21); for (int i = 0; i < 4; ++i) { dot(-31.5 + i * 21, -31.5, i % 2 ? BLUE : ORANGE); dot(-31.5 + i * 21, 31.5, i % 2 ? ORANGE : BLUE); } break;
        case 8: p.setPen(QPen(t().grid, 3.5)); p.setBrush(Qt::NoBrush);
            for (int r = 0; r < 3; ++r) for (int i = 0; i < 2 * r + 1; ++i) p.drawRect(QRectF(c.x() - 10 + (i - r) * 20, c.y() - 30 + r * 20, 20, 20));
            dot(0, -20, ORANGE); dot(-20, 0, BLUE); dot(-40, 20, BLUE); break;
        case 9: lines(3, 3, 31); glyph(0, 0, "4", ORANGE); glyph(1, 0, "9", BLUE); glyph(2, 0, "2", ORANGE); break;
        case 11: { lines(3, 3, 31); QColor a = BLUE, b = ORANGE; a.setAlpha(90); b.setAlpha(140);
            glyph(0, 0, "X", a); glyph(1, 0, "O", b); glyph(1, 1, "X", BLUE); break; }
        default: lines(3, 3, 31); glyph(1, 0, "?", t().text); glyph(2, 1, "?", t().text); glyph(0, 2, "X", BLUE);
        }
    }

    void drawGames(QPainter &p) {
        button(p, {53, 35, 110, 52}, "‹ Menu", [this] { go(Home); });
        text(p, {235, 22, 800, 54}, "Choose a Game", 42, t().text, true);
        text(p, {235, 76, 800, 22}, "11 Tic-Tac-Toe variations", 18, t().muted);
        for (int i = 0; i < 12; ++i) {
            const QRectF r(53 + (i % 3) * 395.0, 122 + (i / 4 * 0 + i / 3) * 201.0, 373, 179);
            const bool hover = r.contains(mouse);
            if (i == 11) {
                QColor f = RED; f.setAlpha(hover ? 60 : 30);
                box(p, r, f, RED, 20);
                p.setPen(QPen(RED, 7, Qt::SolidLine, Qt::RoundCap));
                const QPointF c(r.center().x(), r.top() + 69);
                p.drawArc(QRectF(c.x() - 33, c.y() - 33, 66, 66), 125 * 16, 290 * 16);
                p.drawLine(c + QPointF(0, -40), c + QPointF(0, -8));
                text(p, {r.left(), r.top() + 135, r.width(), 40}, "Exit", 21, t().text, true);
                hits.push_back({r, [] { qApp->quit(); }});
                continue;
            }
            p.save();
            p.translate(0, hover ? -9 : 2.5 * wave(1.7, i * .8));
            box(p, r, t().card, hover ? t().accent : t().line, 24, hover ? 3.5 : 1.2);
            box(p, {r.left() + 2, r.top() + 128, r.width() - 4, 49}, t().card2, t().card2, 16);
            p.save();
            if (hover) {
                const QPointF pc(r.center().x(), r.top() + 64);
                p.translate(pc);
                p.scale(1.08 + .04 * wave(6), 1.08 + .04 * wave(6));
                p.translate(-pc);
            }
            preview(p, GAMES[i].id, {r.center().x(), r.top() + 64});
            p.restore();
            text(p, {r.left(), r.top() + 133, r.width(), 38}, GAMES[i].name, 21, t().text, true);
            box(p, {r.left() + 16, r.top() + 14, 36, 34}, t().card2, t().card2, 9);
            text(p, {r.left() + 16, r.top() + 14, 36, 34}, QString::number(GAMES[i].id), 18, t().muted, true);
            hits.push_back({r, [this, i] { game = i; wins[0] = wins[1] = draws = 0; go(Setup); }});
            const QRectF q(r.right() - 53, r.top() + 14, 36, 36);
            box(p, q, t().card2, t().line, 18);
            text(p, q, "?", 20, t().text, true);
            hits.push_back({q, [this, i] { popup = i; }});
            p.restore();
        }
        if (popup >= 0) {
            hits.clear();
            p.fillRect(QRectF(-2000, -2000, 5270, 4952), QColor(5, 7, 18, 210));
            const Info &g = GAMES[popup];
            box(p, {292, 312, 686, 328}, t().card, t().line, 28);
            text(p, {335, 355, 500, 25}, QString("Game %1").arg(g.id), 18, t().accent, true, Qt::AlignLeft);
            text(p, {335, 385, 580, 52}, g.name, 38, t().text, true, Qt::AlignLeft);
            text(p, {335, 448, 600, 70}, g.how, 21, t().muted, false, Qt::AlignLeft);
            box(p, {335, 537, 600, 70}, t().card2, t().card2, 14);
            text(p, {355, 540, 560, 64}, QString("How to win: ") + g.win, 20, t().text, false, Qt::AlignLeft | Qt::AlignVCenter);
            button(p, {914, 334, 42, 42}, "×", [this] { popup = -1; });
        }
    }

    void drawSetup(QPainter &p) {
        header(p, "‹ Back", [this] { go(Games); });
        const bool sus = GAMES[game].id == 1;
        for (int i = 0; i < 2; ++i) {
            const qreal x = i ? 652 : 53;
            const QColor col = i ? ORANGE : BLUE;
            box(p, {x, 202, 565, 500}, col, col, 28);
            box(p, {x, 208, 565, 495}, t().card, t().line, 24);
            QColor soft = col; soft.setAlpha(45);
            box(p, {x + 44, 249, 116, 116}, soft, soft, 58);
            const int id = GAMES[game].id;
            if (sus) text(p, {x + 44, 249, 116, 116}, QString(QChar(i ? (susFirst == 'S' ? 'U' : 'S') : susFirst)), 58, col, true);
            else if (id == 9) text(p, {x + 44, 249, 116, 116}, i ? "2 4" : "1 3", 36, col, true);
            else mark(p, {x + 102, 307}, 17, i == 0, col, 7);
            text(p, {x + 44, 385, 300, 45}, QString("Player %1").arg(i + 1), 36, t().text, true, Qt::AlignLeft);
            text(p, {x + 44, 448, 200, 22}, "Name", 18, t().muted, true, Qt::AlignLeft);
            box(p, {x + 44, 480, 478, 62}, t().bg, t().line, 14);
            text(p, {x + 44, 565, 200, 22}, "Type", 18, t().muted, true, Qt::AlignLeft);
            box(p, {x + 44, 597, 478, 62}, t().bg, t().line, 14);
            const char *labels[3] = {"Human", "Random", "Smart AI"};
            for (int k = 0; k < 3; ++k) {
                const QRectF r(x + 50 + k * 156, 603, 154, 50);
                if (types[i] == k) box(p, r, col, col, 10);
                text(p, r, labels[k], 20, types[i] == k ? QColor("#0b0e1f") : t().muted, true);
                hits.push_back({r, [this, i, k] { types[i] = k; }});
            }
        }
        if (sus)
            button(p, {360, 718, 550, 46}, QString("Player 1 letter: %1  (click to switch)").arg(susFirst),
                   [this] { susFirst = susFirst == 'S' ? 'U' : 'S'; }, false, 19);
        button(p, {424, 783, 423, 74}, "Start Game", [this] { startGame(); }, true, 25);
    }

    QString playerName(int i) const {
        const QString n = names[i]->text().trimmed();
        return n.isEmpty() ? QString("Player %1").arg(i + 1) : n;
    }

    // Cells of completed lines, only for the highlight after the game ends.
    std::vector<QPoint> winningCells() const {
        std::vector<QPoint> out;
        const int id = GAMES[game].id;
        if (session->status() == 0 || id == 1 || id == 3 || id == 4) return out;
        const int rows = session->rows(), cols = session->cols(), len = id == 2 ? 4 : 3;
        const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                for (auto &d : dirs) {
                    std::vector<QPoint> line;
                    int sum = 0;
                    for (int k = 0; k < len; ++k) {
                        const int y = r + d[0] * k, x = c + d[1] * k;
                        if (y < 0 || y >= rows || x < 0 || x >= cols) break;
                        const int v = session->cell(y, x);
                        const bool ok = id == 9 ? v != 0 : (v == 'X' || v == 'O') && v == session->cell(r, c);
                        if (!ok) break;
                        sum += v;
                        line.push_back({x, y});
                    }
                    if (int(line.size()) == len && (id != 9 || sum == 15)) out.insert(out.end(), line.begin(), line.end());
                }
        return out;
    }

    bool humanTurn() const { return session && session->status() == 0 && types[session->current()] == 0 && !thinking; }

    void drawPlay(QPainter &p) {
        header(p, "‹ Menu", [this] { go(Games); });
        const int id = GAMES[game].id, status = session->status(), turn = session->current();

        for (int i = 0; i < 2; ++i) {
            const QRectF r(i ? 927 : 53, 328, 290, 296);
            const QColor col = i ? ORANGE : BLUE;
            const bool active = status == 0 && turn == i;
            if (active) {
                QColor g = col;
                for (int k = 4; k >= 1; --k) {
                    g.setAlpha(int(24 + 16 * wave(4)));
                    box(p, r.adjusted(-k * 4, -k * 4, k * 4, k * 4), g, Qt::transparent, 24 + k * 4);
                }
            }
            box(p, r, t().card, active ? col : t().line, 24, active ? 3 : 1.2);
            QColor soft = col; soft.setAlpha(45);
            box(p, {r.center().x() - 45, 358, 90, 90}, soft, soft, 45);
            const int s = session->symbol(i);
            if (id == 1) text(p, {r.center().x() - 45, 358, 90, 90}, QString(QChar(s)), 42, col, true);
            else if (id == 9) text(p, {r.center().x() - 45, 358, 90, 90}, i ? "2 4" : "1 3", 28, col, true);
            else mark(p, {r.center().x(), 403}, 12, i == 0, col, 5);
            text(p, {r.left(), 456, 290, 24}, QString("Player %1").arg(i + 1), 18, t().muted, true);
            text(p, {r.left() + 8, 484, 274, 42}, playerName(i), 30, t().text, true);
            const char *labels[3] = {"Human", "Random", "Smart AI"};
            box(p, {r.center().x() - 48, 532, 96, 31}, t().card2, t().card2, 15);
            text(p, {r.center().x() - 48, 532, 96, 31}, labels[types[i]], 17, t().muted, true);
            const int score = session->score(i);
            QString line = score >= 0 ? QString("Score: %1").arg(score) : QString();
            if (active) line += (line.isEmpty() ? "" : "   ") + (types[i] ? "Thinking" + QString(int(now() * 3) % 4, '.') : QString("Your turn"));
            text(p, {r.left(), 565, 290, 26}, line, 18, col, true);
            text(p, {r.left(), 592, 290, 26}, QString("Wins: %1").arg(wins[i]), 19, t().text, true);
        }

        QString banner = status == 0 ? playerName(turn) + "’s turn"
                       : status == 2 ? QString("Draw") : playerName(session->winner()) + " Wins!";
        if (!note.isEmpty() && status == 0) banner = note;
        box(p, {450, 164, 370, 58}, t().card, t().line, 29);
        text(p, {455, 164, 360, 58}, banner, 24, t().text, true);

        text(p, {450, 222, 370, 19}, QString("Draws: %1").arg(draws), 16, t().muted, true);

        // board, centred in a 470 x 470 area
        const int rows = session->rows(), cols = session->cols();
        const qreal gap = 14, size = qMin((470 - gap * (cols - 1)) / cols, (470 - gap * (rows - 1)) / rows);
        const qreal x0 = 635 - (cols * size + (cols - 1) * gap) / 2;
        const qreal y0 = 241 + (470 - rows * size - (rows - 1) * gap) / 2;
        const auto wins = winningCells();
        const auto moves = humanTurn() ? session->validMoves() : std::vector<GuiMove>();
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c) {
                const int v = session->cell(r, c);
                if ((id == 6 && v == ' ') || (id == 8 && v == '#')) continue; // outside the board
                const QRectF q(x0 + c * (size + gap), y0 + r * (size + gap), size, size);
                const bool won = std::find(wins.begin(), wins.end(), QPoint(c, r)) != wins.end();
                const bool selected = from == QPoint(c, r);
                const bool hover = humanTurn() && q.contains(mouse);
                box(p, q, won ? QColor(0, 0, 0, 0) : (hover ? t().card2.lighter(115) : t().card2),
                    selected ? t().accent : won ? QColor(0, 0, 0, 0) : t().line, size * .14, selected ? 4 : 1.2);
                if (humanTurn()) hits.push_back({q, [this, r, c] { clickCell(r, c); }});
                const bool isNew = std::find(fresh.begin(), fresh.end(), QPoint(c, r)) != fresh.end();
                const qreal k = isNew ? progress() : 1.0, ease = 1 - (1 - k) * (1 - k);
                p.save();
                if (id == 2) { // the disc falls from the top of the board
                    p.translate(0, (y0 - q.top()) * (1 - k * k));
                } else if (k < 1.0) { // drops into place
                    p.setOpacity(0.3 + 0.7 * ease);
                    p.translate(q.center());
                    p.scale(1.6 - 0.6 * ease, 1.6 - 0.6 * ease);
                    p.translate(-q.center());
                }
                if (id == 9) {
                    if (v) text(p, q, QString::number(v), int(size * .5), v % 2 ? BLUE : ORANGE, true);
                } else if (v == 'X' || v == 'O') {
                    mark(p, q.center(), size * (v == 'X' ? .18 : .17), v == 'X', v == 'X' ? BLUE : ORANGE,
                         size * .085, id == 2 ? 1.0 : k);
                } else if (id == 13 && v == '#') {
                    text(p, q, "?", int(size * .5), t().muted, true);
                } else if (id == 1 && (v == 'S' || v == 'U')) {
                    text(p, q, QString(QChar(v)), int(size * .55), v == session->symbol(0) ? BLUE : ORANGE, true);
                } else if (id == 4 && v >= 'A' && v <= 'Z') {
                    text(p, q, QString(QChar(v)), int(size * .55), t().text, true);
                }
                p.restore();
                if (id == 7 && from.x() >= 0)
                    for (const auto &m : moves)
                        if (m.fy == from.x() && m.fx == from.y() && m.y == c && m.x == r) {
                            p.setPen(Qt::NoPen); p.setBrush(t().accent); p.drawEllipse(q.center(), 8, 8);
                        }
            }

        // letter / number picker
        if (humanTurn() && (id == 4 || id == 9)) {
            std::vector<int> options = session->numbers();
            if (id == 4) for (int l = 'A'; l <= 'Z'; ++l) options.push_back(l);
            const qreal w = id == 4 ? 38 : 52, x = 635 - options.size() * (w + 4) / 2;
            for (size_t i = 0; i < options.size(); ++i) {
                const int v = options[i];
                button(p, {x + i * (w + 4), 720, w, 46}, id == 4 ? QString(QChar(v)) : QString::number(v),
                       [this, v] { picked = v; note.clear(); }, picked == v, 20);
            }
        }
        button(p, {565, id == 4 || id == 9 ? 776.0 : 730.0, 140, 48}, "Restart", [this] { startGame(); }, false, 20);
        box(p, {53, 831, 1164, 84}, t().card, t().line, 22);
        text(p, {75, 831, 175, 84}, "How to play", 19, t().text, true, Qt::AlignLeft | Qt::AlignVCenter);
        text(p, {260, 831, 935, 84}, QString(GAMES[game].how) + " " + GAMES[game].win, 18, t().muted, false,
             Qt::AlignLeft | Qt::AlignVCenter);
        if (status != 0 && !winClosed && progress() >= 1.0) drawEnd(p);
    }

    // The computer beat a human.
    bool humanLost() const {
        if (session->status() != 1) return false;
        const int w = session->winner();
        return types[w] != 0 && types[1 - w] == 0;
    }

    // Full screen result: green = winner, red = you lose, yellow = draw.
    void drawEnd(QPainter &p) {
        const QRectF all(-2000, -2000, 5270, 4952);
        const bool draw = session->status() == 2, lost = humanLost();
        const QColor fill = draw ? QColor(240, 190, 30, 205) : lost ? QColor(200, 48, 48, 200)
                                                                    : QColor(30, 158, 85, 200);
        const QColor ink = draw ? QColor("#201800") : QColor(Qt::white);
        p.fillRect(all, fill); // last number of each colour = opacity (0-255)
        const QColor bits[4] = {BLUE, ORANGE, QColor("#ffffff"), QColor("#ff5d8f")};
        for (int i = 0; i < (lost ? 0 : 90); ++i) {
            const qreal y = std::fmod(now() * (110 + (i * 37) % 160) + i * 83.0, 1010.0) - 30;
            p.save();
            p.translate(std::fmod(i * 149.0, 1270.0) + 18 * wave(2, i), y);
            p.rotate(now() * 160 + i * 25);
            p.fillRect(QRectF(-7, -4, 14, 8), bits[i % 4]);
            p.restore();
        }
        text(p, {35, 250, 1200, 190}, draw ? "DRAW" : lost ? "YOU LOSE" : "WINNER", 160, ink, true);
        if (!draw) text(p, {35, 465, 1200, 100}, playerName(session->winner()), 68, ink, true);
        hits.clear();
        hits.push_back({all, [this] { winClosed = true; }});
        button(p, {345, 630, 270, 74}, "Play again", [this] { startGame(); }, false, 26);
        button(p, {655, 630, 270, 74}, "Menu", [this] { go(Games); }, false, 26);
    }

    // ---------- game flow ----------
    void go(Page next) {
        saveSettings();
        fresh.clear();
        animClock.invalidate();
        animTimer.stop();
        if (page != next) pageClock.restart();
        page = next;
        popup = -1;
        ++generation;
        thinking = false;
        if (next != Play) session.reset();
        for (auto *n : names) n->setVisible(next == Setup);
        layoutFields();
    }

    void startGame() {
        const PlayerSetup a{playerName(0).toStdString(), types[0]}, b{playerName(1).toStdString(), types[1]};
        go(Play);
        session = makeSession(GAMES[game].id, a, b, susFirst);
        picked = -1;
        from = {-1, -1};
        note.clear();
        winClosed = false;
        scheduleComputer();
    }

    void clickCell(int r, int c) {
        const int id = GAMES[game].id;
        const auto moves = session->validMoves();
        note.clear();
        std::optional<GuiMove> chosen;
        if (id == 7) {
            if (session->cell(r, c) == session->symbol(session->current())) { from = {c, r}; return; }
            for (const auto &m : moves)
                if (m.x == r && m.y == c && m.fx == from.y() && m.fy == from.x()) chosen = m;
            if (!chosen) note = "Pick your mark, then a next cell";
        } else if (id == 4 || id == 9) {
            if (picked < 0) { note = id == 4 ? "Pick a letter first" : "Pick a number first"; return; }
            GuiMove m{r, c, picked};
            if (session->cell(r, c) == (id == 4 ? ' ' : 0)) chosen = m;
        } else {
            for (const auto &m : moves)
                if (m.y == c && (id == 2 || m.x == r)) chosen = m; // Four-in-a-Row: click any cell of a column
        }
        if (!chosen) {
            if (note.isEmpty()) note = "That cell is taken";
            return;
        }
        apply(*chosen);
    }

    void apply(const GuiMove &m) {
        std::vector<int> before;
        for (int r = 0; r < session->rows(); ++r)
            for (int c = 0; c < session->cols(); ++c) before.push_back(session->cell(r, c));
        if (!session->play(m)) { note = "Invalid move"; return; }
        fresh.clear();
        for (int r = 0; r < session->rows(); ++r)
            for (int c = 0; c < session->cols(); ++c)
                if (session->cell(r, c) != before[r * session->cols() + c]) fresh.push_back({c, r});
        animClock.start();
        animTimer.start();
        if (session->status() == 2) { ++draws; playSound(Sfx::Draw); }
        else if (session->status() == 1) {
            ++wins[session->winner()];
            playSound(humanLost() ? Sfx::Lose : Sfx::Win);
        } else playSound(Sfx::Move);
        picked = -1;
        from = {-1, -1};
        scheduleComputer();
    }

    // Random / Smart AI turns run on a worker thread so the window never freezes.
    void scheduleComputer() {
        if (!session || session->status() != 0 || types[session->current()] == 0) return;
        thinking = true;
        const int gen = generation;
        QTimer::singleShot(450, this, [this, gen] {
            if (gen != generation || !session) return;
            auto game_ = session; // keeps the board alive if the player leaves while the AI is thinking
            auto result = std::make_shared<std::optional<GuiMove>>();
            QThread *worker = QThread::create([game_, result] { *result = game_->think(); });
            connect(worker, &QThread::finished, this, [this, gen, result] {
                if (gen != generation) return;
                thinking = false;
                if (*result) apply(**result);
                update();
            });
            connect(worker, &QThread::finished, worker, &QObject::deleteLater);
            worker->start();
        });
    }

    // ---------- events ----------
    void layoutFields() {
        const qreal s = scale();
        for (int i = 0; i < 2; ++i) {
            const QRectF r((i ? 652 : 53) + 58, 486, 450, 50);
            names[i]->setGeometry(QRectF(origin() + r.topLeft() * s, r.size() * s).toRect());
            names[i]->setStyleSheet(QString("QLineEdit{background:transparent;border:none;color:%1;"
                "font-family:'Trebuchet MS',sans-serif;font-size:%2px;}").arg(t().text.name()).arg(qMax(10, int(22 * s))));
        }
    }
    void resizeEvent(QResizeEvent *) override { layoutFields(); }
    void paintEvent(QPaintEvent *) override {
        hits.clear();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        backdrop(p);
        const qreal in = qMin(1.0, pageClock.elapsed() / 350.0);
        p.setOpacity(in);
        p.translate(0, 26 * (1 - in) * (1 - in));
        p.translate(origin());
        p.scale(scale(), scale());
        if (page == Home) drawHome(p);
        else if (page == Games) drawGames(p);
        else if (page == Setup) drawSetup(p);
        else drawPlay(p);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        mouse = (e->position() - origin()) / scale();
        bool over = false;
        for (const auto &h : hits) over |= h.r.contains(mouse);
        setCursor(over ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton) return;
        setFocus();
        mouse = (e->position() - origin()) / scale();
        for (auto it = hits.rbegin(); it != hits.rend(); ++it)
            if (it->r.contains(mouse)) {
                auto fn = it->fn; // copy: the action may rebuild the list
                fn();
                layoutFields();
                update();
                return;
            }
    }
    void keyPressEvent(QKeyEvent *e) override {
        const QString k = e->text().toUpper();
        if (page == Play && GAMES[game].id == 4 && humanTurn() && k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z') {
            picked = k[0].unicode();
            note.clear();
            update();
        }
    }
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("XO Games");
    setCentralWidget(new Canvas);
    setMinimumSize(640, 480);
    resize(1016, 762);
}
