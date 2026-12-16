# include "word_tic_tac_toe.h"

# include <iostream>

# include <fstream>

# include <algorithm>

# include <cctype>

# include <limits>

# include <random>

using namespace std;

static mt19937& random_engine(){

    static mt19937 gen(random_device{}());

    return gen;

}

const unordered_set<string>& wordboard::dictionary(){

    
    static const unordered_set<string> words = [] {

        unordered_set<string> result;

        ifstream file("dic.txt");

        if (!file){

            cout << "Error: could not open dic.txt\n";

            return result;

        }

        string word;

        while (file >> word){

            for (char& c : word) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));

            if (word.size() == 3) result.insert(word);

        }

        return result;

    }();

    return words;

}

wordboard::wordboard():bgf::Board<char>(3,3,empty){

    for (auto& row : board){

        for (auto& cell : row) cell = empty;

    }

}

bool wordboard::update_board(const bgf::Move<char>&move){

    int x = move.get_x();

    int y = move.get_y();

    unsigned char sym = static_cast<unsigned char>(move.get_symbol());

    if (!in_bounds(x,y) || board[x][y] != empty || !isalpha(sym)){

        return false;

    }

    board[x][y] = static_cast<char>(toupper(sym));

    n_moves++;

    return true;

}

bool wordboard::undo_move(const bgf::Move<char>&move){

    int x = move.get_x();

    int y = move.get_y();

    if (!in_bounds(x,y) || board[x][y] == empty){

        return false;

    }

    board[x][y] = empty;

    n_moves--;

    return true;

}

bool wordboard::is_word(int x1, int y1, int x2, int y2, int x3, int y3) const{

    if (board[x1][y1] == empty || board[x2][y2] == empty || board[x3][y3] == empty){

        return false;

    }

    string word = {board[x1][y1], board[x2][y2], board[x3][y3]};

    return dictionary().count(word) > 0;

}

bool wordboard::has_word() const{

    for (int i = 0 ; i < 3 ; i++){

        if (is_word(i,0, i,1, i,2)) return true;

        if (is_word(0,i, 1,i, 2,i)) return true;

    }

    return is_word(0,0, 1,1, 2,2) || is_word(0,2, 1,1, 2,0);

}

bool wordboard::is_win(const bgf::Player<char>&)const{

    return has_word();

}

bool wordboard::is_draw(const bgf::Player<char>&) const{

    return n_moves == 9 && !has_word();

}

unique_ptr<bgf::Board<char>> wordboard::clone() const {

    return make_unique<wordboard>(*this);

}

vector<bgf::Move<char>> wordboard::get_valid_moves(char) const{

    vector<bgf::Move<char>> moves;

    if (n_moves >= 9 || has_word()) return moves;

    moves.reserve((9 - n_moves) * 26);

    for (int i = 0 ; i < rows ; i++) {

        for (int j = 0 ; j < columns ; j++){

            if(board[i][j] == empty){

                for (char letter = 'A' ; letter <= 'Z' ; letter++){

                    moves.emplace_back(i,j,letter);

                }

            }

        }

    }

    return moves;

}

wordplayer::wordplayer(string name , char sym):bgf::Player<char>(move(name) , sym , bgf::PlayerType::AI){

}

int wordplayer::minimax(wordboard& b, int depth, bool is_maximize, int alpha, int beta) const{

    if (b.has_word()) return is_maximize ? depth - 100 : 100 - depth;

    if (depth == 2) return 0;

    vector<bgf::Move<char>> moves = b.get_valid_moves(this->symbol);

    if (moves.empty()) return 0;

    int best_score = is_maximize ? numeric_limits<int>::min() : numeric_limits<int>::max();

    for (const auto& move : moves){

        b.update_board(move);

        int score = minimax(b, depth+1, !is_maximize, alpha, beta);

        b.undo_move(move);

        if (is_maximize){

            best_score = max(best_score, score);

            alpha = max(alpha, score);

        }

        else{

            best_score = min(best_score, score);

            beta = min(beta, score);

        }

        if (beta <= alpha) break;

    }

    return best_score;

}

optional<bgf::Move<char>> wordplayer::choose_move(){

    const bgf::Board<char>*board = this->get_board_ptr();

    if(!board) return nullopt;

    unique_ptr<bgf::Board<char>> copy = board->clone();

    wordboard* sim_board = dynamic_cast<wordboard*>(copy.get());

    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);

    if (candidates.empty()) return nullopt;


    shuffle(candidates.begin(), candidates.end(), random_engine());

    int best_score = numeric_limits<int>::min();

    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : candidates){

        sim_board->update_board(move);

        int score = minimax(*sim_board, 0, false, best_score, numeric_limits<int>::max());

        sim_board->undo_move(move);

        if (score > best_score){

            best_move = move;

            best_score = score;

        }

    }

    return best_move;

}

wordrandomplayer::wordrandomplayer(string name , char sym):bgf::Player<char>(move(name) , sym , bgf::PlayerType::RANDOM){

}

optional<bgf::Move<char>> wordrandomplayer::choose_move(){

    const bgf::Board<char>*board = this->get_board_ptr();

    if(!board) return nullopt;

    vector<bgf::Move<char>> moves = board->get_valid_moves(this->symbol);

    if (moves.empty()) return nullopt;

    uniform_int_distribution<size_t> dist(0, moves.size() - 1);

    return moves[dist(random_engine())];

}

wordui::wordui():bgf::ConsoleUI<char>(3){

}

array<shared_ptr<bgf::Player<char>>,2> wordui::setup_players(){

    auto create_player = [this] (const string& lable , char sym) -> shared_ptr<bgf::Player<char>>{

        string name = prompt_player_name(lable);

        bgf::PlayerType type = prompt_player_type(lable);

        if (type == bgf::PlayerType::RANDOM){

            return make_shared<wordrandomplayer>(name, sym);

        }

        else if (type == bgf::PlayerType::AI){

            return make_shared<wordplayer>(name, sym);

        }

        else {

            return make_shared<bgf::Player<char>>(name , sym , bgf::PlayerType::HUMAN);

        }

    };

    return {

        create_player("player 1" , 'X'),

        create_player("player 2" , 'O')

    };

}

optional<bgf::Move<char>> wordui::get_human_move(const bgf::Player<char>& player){

    int x, y;

    char letter;

    cout << "\n " << player.get_name() << " , enter x and y (0 to 2) then a letter  " ;

    while (!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !isalpha(static_cast<unsigned char>(letter))){

        if (cin.eof()) return nullopt;

        cin.clear();

        cin.ignore(numeric_limits<std::streamsize>::max(), '\n');

        cout << "Invalid input. Please enter two numbers between 0 and 2 and a letter: ";

    }

    return bgf::Move<char>(x, y, static_cast<char>(toupper(static_cast<unsigned char>(letter))));

}

int main (){
    auto ui = std::make_shared<wordui>();
    auto board = std::make_shared<wordboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}
