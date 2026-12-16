# include "5x5_Tic_Tac_Toe.h"
# include <iostream>
# include <algorithm>

using namespace std;

// ==================== 5x5 Board ====================

fivebyfiveboard::fivebyfiveboard():bgf::Board<char>(5,5,empty){

};

bool fivebyfiveboard::update_board(const bgf::Move<char>&move){

    int x = move.get_x();

    int y = move.get_y();

    char sym = move.get_symbol();

    if (!in_bounds(x,y) || board[x][y] != empty){
        return false; 
    }

    board[x][y] = sym ;

    n_moves++;

    return true;
}

bool fivebyfiveboard::undo_move(const bgf::Move<char>&move){

    int x = move.get_x();

    int y = move.get_y();
    
    if (!in_bounds(x,y) || board[x][y] == empty){

        return false; 

    }

    board[x][y] = empty;

    n_moves--;

    return true;

}

int fivebyfiveboard::count_three(char sym)const {
    
    int count = 0 ; 

    for (int i = 0 ; i < 5 ; i++){

        for (int j = 0 ; j <= 2 ; j++){

            if (board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym) {

                    count++;
    
            }

        }

    }

    for (int i = 0 ; i <= 2 ; i++ ){
    
        for (int j = 0 ; j < 5 ; j++){
    
            if (board[i][j] == sym && board[i+1][j] == sym && board[i+2][j] == sym){
    
                count++; 
    
            }
    
        }
    
    }
    
    for (int i = 0 ; i <= 2 ; i++){
    
        for (int j = 0 ; j <= 2 ; j++) {
    
            if (board[i][j] == sym && board[i+1][j+1] == sym && board[i+2][j+2] == sym){
    
                count++;
    
            }
    
            if (board[i][j+2] == sym && board[i+1][j+1] == sym && board[i+2][j] == sym ){
    
                count++;
    
            }
    
        }
    
    }
    
    return count;

}

bool fivebyfiveboard::is_win(const bgf::Player<char>&player)const{

    if (n_moves < 24) return false;

    char sym = player.get_symbol();

    char opp;
    
    if (sym == 'X') opp = 'O';

    else opp = 'X'; 

   return count_three(sym) > count_three(opp);
    
}

bool fivebyfiveboard::is_lose(const bgf::Player<char>&player)const{

    if (n_moves < 24) return false;

    char sym = player.get_symbol();

    char opp;

    if (sym == 'X') opp = 'O';

    else opp = 'X';

    return count_three(sym) < count_three(opp);

}

bool fivebyfiveboard::is_draw(const bgf::Player<char>&player) const{
    
    if (n_moves<24)return false;
    
    return count_three('X') == count_three('O');

}

unique_ptr<bgf::Board<char>> fivebyfiveboard::clone() const {

    return make_unique<fivebyfiveboard>(*this);

}

vector<bgf::Move<char>> fivebyfiveboard::get_valid_moves(char sym) const{

    vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;
    
    moves.reserve(24-n_moves);

    for (int i = 0 ; i < rows ; i++) {

        for (int j = 0 ; j < columns ; j++){

            if(board[i][j] == empty){

                moves.emplace_back(i,j,sym);

            }

        }

    }

    return moves;

}

fiveplayer::fiveplayer(string name , char sym):bgf::Player<char>(move(name) , sym , bgf::PlayerType::AI){

}

char fiveplayer::opponent_symbol()const {
    
    if (this -> symbol == 'X') return 'O';
    
    else return 'X';

}

// ==================== 5x5 MinimaxPlayer ====================

int fiveplayer::minimax(bgf::Board<char>& sim_board ,int depth , bool is_maximize) const{
    
    fivebyfiveboard& b = dynamic_cast<fivebyfiveboard&>(sim_board);
    
    bgf::Player<char>self_probe(this->name , this->symbol , bgf::PlayerType::AI);

    bgf::Player<char>self_opponent("Opponent" , opponent_symbol() , bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe) ) return 100-depth;
    
    if (sim_board.is_win(self_opponent) ) return depth-100;

    if (sim_board.is_draw(self_probe)) return 0 ;

    if (depth == 3){

        return (b.count_three(self_probe.get_symbol()) - b.count_three(self_opponent.get_symbol()))*10;
    
    }

    if (is_maximize){
        
        int best_score = numeric_limits<int>::min();

        for (const auto& move : b.get_valid_moves(this->symbol)){

            b.update_board(move);
            
            best_score = max(best_score, minimax( b, depth+1 , false));

            b.undo_move(move);
        }
        
        return best_score;
    
    }

    else{
        int best_score = numeric_limits<int>::max();

        for (const auto& move : b.get_valid_moves(fiveplayer::opponent_symbol())){
            
            b.update_board(move);

            best_score = min(best_score , minimax(b , depth+1 , true)) ;
        
            b.undo_move(move);
        
        }
    
        return best_score;
    
    }
}

optional<bgf::Move<char>> fiveplayer::choose_move(){
    
    const bgf::Board<char>*board = this->get_board_ptr();

    if(!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();

    if (!sim_board) return nullopt;
    
    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);

    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : candidates){

        sim_board->update_board(move);

        int score = minimax(*sim_board,0,false);

        sim_board->undo_move(move);
        
        if (score > best_score){
            
            best_move = move;
            
            best_score = score;
        
        }
    }
    return best_move;
}

// ==================== 5x5 ConsoleUI ====================

fui::fui():bgf::ConsoleUI<char>(5){

}

array<shared_ptr<bgf::Player<char>>,2> fui::setup_players(){
   
    auto create_player = [this] (const string& lable , char sym) -> shared_ptr<bgf::Player<char>>{

        string name = prompt_player_name(lable);
        
        bgf::PlayerType type = prompt_player_type(lable);

        if (type == bgf::PlayerType::RANDOM){
    
            return make_shared<bgf::RandomPlayer<char>>(name, sym);
    
        }
    
        else if (type == bgf::PlayerType::AI){
    
            return make_shared<fiveplayer>(name, sym);
    
        }
    
        else {
    
            return make_shared<bgf::Player<char>>(name , sym , bgf::PlayerType::HUMAN);
    
        }
    
    };
    
    return {
    
        create_player("player X" , 'X'),
    
        create_player("player O" , 'O')
    
    };


}

optional<bgf::Move<char>> fui::get_human_move(const bgf::Player<char>& player){
    
    int x, y;

    cout << "\n " << player.get_name() << "(" << player.get_symbol() << ") , enter x and y (0 to 4)  " ; 

    while (!(cin >> x >> y)  || x < 0 || x > 4 || y < 0 || y > 4 ){
        
        cin.clear();
        
        cin.ignore(numeric_limits<std::streamsize>::max(), '\n');

        cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    
    }

    return bgf::Move<char>(x,y,player.get_symbol());
}