#include "Chess.h"
#include <limits>
#include <cmath>
#include <ctype.h>
#include "GameState.h"

Chess::Chess()
{
    _grid = new Grid(8, 8);
}

Chess::~Chess()
{
    delete _grid;
}

#pragma region "Board Setup & FEN"
char Chess::pieceNotation(int x, int y) const
{
    const char *wpieces = { "0PNBRQK" };
    const char *bpieces = { "0pnbrqk" };
    Bit *bit = _grid->getSquare(x, y)->bit();
    char notation = '0';
    if (bit) {
        notation = bit->gameTag() < 128 ? wpieces[bit->gameTag()] : bpieces[bit->gameTag()-128];
    }
    return notation;
}

Bit* Chess::PieceForPlayer(const int playerNumber, ChessPiece piece)
{
    const char* pieces[] = { "pawn.png", "knight.png", "bishop.png", "rook.png", "queen.png", "king.png" };

    Bit* bit = new Bit();
    // should possibly be cached from player class?
    const char* pieceName = pieces[piece - 1];
    std::string spritePath = std::string("") + (playerNumber == 0 ? "w_" : "b_") + pieceName;
    bit->LoadTextureFromFile(spritePath.c_str());
    bit->setOwner(getPlayerAt(playerNumber));
    bit->setSize(pieceSize, pieceSize);

    return bit;
}

void Chess::setUpBoard()
{
    setNumberOfPlayers(2);
    _gameOptions.rowX = 8;
    _gameOptions.rowY = 8;

    _grid->initializeChessSquares(pieceSize, "boardsquare.png");
    FENtoBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");
    // FENtoBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    _currentPlayer = WHITE;
    _gamestate.init( stateString().c_str(), _currentPlayer);
    _moves = _gamestate.generateAllMoves();

    if (gameHasAI()) {
        setAIPlayer(AI_PLAYER);
    }

    //generateKnightBitboards();
    startGame();
    
}

ChessPiece charToPieceType(char letter){
    if(__ascii_toupper(letter) == 'P'){
        return ChessPiece::Pawn;
    }
    else if(__ascii_toupper(letter) == 'N'){
        return ChessPiece::Knight;
    }
    else if(__ascii_toupper(letter) == 'B'){
        return ChessPiece::Bishop;
    }
    else if(__ascii_toupper(letter) == 'R'){
        return ChessPiece::Rook;
    }
    else if(__ascii_toupper(letter) == 'Q'){
        return ChessPiece::Queen;
    }
    else if(__ascii_toupper(letter) == 'K'){
        return ChessPiece::King;
    }
    return ChessPiece::NoPiece;
}

void Chess::FENtoBoard(const std::string& fen) {
static ChessPiece charToPiece[128];
static bool initialized = false;
    // convert a FEN string to a board
    // FEN is a space delimited string with 6 fields
    // 1: piece placement (from white's perspective)
    // 2: active color (W or B)
    // 3: castling availability (KQkq or -)
    // 4: en passant target square (in algebraic notation, or -)
    // 5: halfmove clock (number of halfmoves since the last capture or pawn advance)

    if (!initialized) {
        charToPiece['P'] = charToPiece['p'] = Pawn;
        charToPiece['N'] = charToPiece['n'] = Knight;
        charToPiece['B'] = charToPiece['b'] = Bishop;
        charToPiece['R'] = charToPiece['r'] = Rook;
        charToPiece['Q'] = charToPiece['q'] = Queen;
        charToPiece['K'] = charToPiece['k'] = King;
        initialized = true;
    }
    // Clear the board
    _grid->forEachSquare([](ChessSquare* square, int x, int y) {
            square->setBit(nullptr);
    });

    int row = 7;
    int col = 0;
    for (char ch : fen) {
        if (ch == '/') {
            row--;
            col = 0;
        } else if (isdigit(ch)) {
            col += ch - '0'; // Skip empty squares
        } else {
            // convert ch to a piece
            ChessPiece piece = charToPiece[(unsigned char)ch];
            Bit* bit = PieceForPlayer(isupper(ch) ? 0 : 1, piece);
            ChessSquare *square = _grid->getSquare(col, row);
            bit->setPosition(square->getPosition());
            bit->setParent(square);
            bit->setGameTag(isupper(ch) ? piece : (piece + 128));
            square->setBit(bit);
            col++;
        }
    }
}

#pragma endregion

#pragma region "Bit Access Helpers"
bool Chess::actionForEmptyHolder(BitHolder &holder)
{
    return false;
}

bool Chess::canBitMoveFrom(Bit &bit, BitHolder &src)
{
    int currentPlayer = getCurrentPlayer()->playerNumber() * 128;
    int pieceColor = bit.gameTag() & 128;
    if (pieceColor != currentPlayer) return false;

    bool ret = false;
    ChessSquare* square = (ChessSquare *)&src;
    if (square) {
        int squareIndex = square->getSquareIndex();
        // set moves to the bitboard of the last highlighed piece?
        for(auto move : _moves) {
            if (move.from == squareIndex) {
                ret = true;
                auto dest = _grid->getSquareByIndex(move.to);
                dest->setHighlighted(true);
            }
        }
    }
    return ret;
}

void Chess::clearBoardHighlights() {
    _grid->forEachSquare([](ChessSquare* square, int x, int y) {
            square->setHighlighted(false);
    });
}

// integrate _currentPlayer, _gamestate, WHITE, BLACK
void Chess::bitMovedFromTo(Bit &bit, BitHolder &src, BitHolder &dst) {
    _currentPlayer = (_currentPlayer == WHITE ? BLACK : WHITE);
    _gamestate.init( stateString().c_str(), _currentPlayer);
    _moves = _gamestate.generateAllMoves();
    clearBoardHighlights();
    endTurn();
}

bool Chess::canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst)
{
    ChessSquare* srcsquare = (ChessSquare *)&src;
    ChessSquare* square = (ChessSquare *)&dst;
    if (square) {
        int squareIndex = square->getSquareIndex();
        for(auto move : _moves) {
            if (move.to == squareIndex && move.from == srcsquare->getSquareIndex()) {
                return true;
            }
        }
    }
    return false;
}


Player* Chess::ownerAt(int x, int y) const
{
    if (x < 0 || x >= 8 || y < 0 || y >= 8) {
        return nullptr;
    }

    auto square = _grid->getSquare(x, y);
    if (!square || !square->bit()) {
        return nullptr;
    }
    return square->bit()->getOwner();
}

#pragma endregion

#pragma region "Win Checks & End Game"

Player* Chess::checkForWinner()
{
    return nullptr;
}

bool Chess::checkForDraw()
{
    return false;
}

void Chess::stopGame()
{
    _grid->forEachSquare([](ChessSquare* square, int x, int y) {
        square->destroyBit();
    });
}

#pragma endregion

#pragma region "State String"

std::string Chess::initialStateString()
{
    return stateString();
}

std::string Chess::stateString()
{
    std::string s;
    s.reserve(64);
    _grid->forEachSquare([&](ChessSquare* square, int x, int y) {
            s += pieceNotation( x, y );
        }
    );
    return s;}

void Chess::setStateString(const std::string &s)
{
    _grid->forEachSquare([&](ChessSquare* square, int x, int y) {
        int index = y * 8 + x;
        char playerNumber = s[index] - '0';
        if (playerNumber) {
            square->setBit(PieceForPlayer(playerNumber - 1, Pawn));
        } else {
            square->setBit(nullptr);
        }
    });
}
#pragma endregion

static std::map<char, int> evaluateScores = {
    {'P', 100}, {'p', -100},    // Pawns
    {'N', 200}, {'n', -200},    // Knights
    {'B', 230}, {'b', -230},    // Bishops
    {'R', 400}, {'r', -400},    // Rooks
    {'Q', 900}, {'q', -900},    // Queens
    {'K', 2000}, {'k', -2000},  // Kings
    {'0', 0}                     // Empty squares
};

int Chess::evaluateBoard(const std::string& state){
    int value = 0;
    for(char ch : state) {
        value += evaluateScores[ch];
    }
    return value;
}



int Chess::negamax(std::string& state, int depth, int alpha, int beta, int playerColor)
{
    _countMoves++;

    // Base case: at leaf nodes, evaluate the position
    if (depth == 0) {
        return evaluateBoard(state) * playerColor;
    }

    ////////////
    // Generate moves for THIS board state (critical!)

    // I borrowed methods from Gamestate to help generate all moves 
    GameState tempState;
    tempState.init(state.c_str(), playerColor);
    auto newMoves = tempState.generateAllMoves();

    //////////////

    int bestVal = negInfinite; // Start with worst possible value

    for(auto move : newMoves) {
        // Save the board state
        char boardSave = state[move.to];
        char pieceMoving = state[move.from];

        // Make the move
        state[move.to] = pieceMoving;
        state[move.from] = '0';

        // Recursively evaluate (note the negation and flipped player color)
        bestVal = std::max(bestVal, -negamax(state, depth - 1, -beta, -alpha, -playerColor));

        // Undo the move
        state[move.from] = pieceMoving;
        state[move.to] = boardSave;

        // Alpha-beta pruning
        alpha = std::max(alpha, bestVal);
        if (alpha >= beta) {
            break;  // Beta cutoff
        }
    }

    return bestVal;
}

void Chess::updateAI()
{
    int bestVal = negInfinite;
    BitMove bestMove;
    std::string state = stateString();
    _countMoves = 0;

    // Search through current legal moves
    for(auto move : _moves) {
        char boardSave = state[move.to];
        char pieceMoving = state[move.from];

        // Make the move on our state copy
        state[move.to] = pieceMoving;
        state[move.from] = '0';

        // Call negamax to evaluate this move
        int moveVal = -negamax(state, 5, negInfinite, posInfinite, WHITE);

        // Undo the move
        state[move.from] = pieceMoving;
        state[move.to] = boardSave;

        // Track the best move found
        if (moveVal > bestVal) {
            bestMove = move;
            bestVal = moveVal;
        }
    }

    // Execute the best move on the actual board
    // I’m kind of amazed this code works and will be improving it
    if(bestVal != negInfinite) {
        std::cout << "Moves checked: " << _countMoves << std::endl;
        int srcSquare = bestMove.from;
        int dstSquare = bestMove.to;
        BitHolder& src = getHolderAt(srcSquare&7, srcSquare/8);
        BitHolder& dst = getHolderAt(dstSquare&7, dstSquare/8);
        Bit* bit = src.bit();
        dst.dropBitAtPoint(bit, ImVec2(0, 0));
        src.setBit(nullptr);
        bitMovedFromTo(*bit, src, dst);
    }
}


#pragma region "Chess Moves - String"

// provide a list of all moves in this string: from:to
// the return val should be in the form 
auto generateAllMoves(std::string& state, int playerColor){
    
}

void Chess::generateMoves(){
    
}

void Chess::generateBitboards(){
    generateKnightBitboards();
    generateKingBitboards();
}

/*
    Generates the 64 bitboards holding the base moves a Knight can make.

    Makes one bitboard for each of the 64 positions a knight can have.
*/
void Chess::generateKnightBitboards(){

    int knightMoves[8][2] = {
        {1, -2}, // top row, left
        {1, 2}, // top row, right
        {-1, -2}, // bottom row, left
        {-1, 2}, // bottom row, right

        {2, -1}, // 2nd to top row, left
        {2, 1}, // 2nd to top row, right
        {-2, -1}, // 2nd to bottom row, left
        {-2, 1}, // 2nd to bottom row, right
    };

    /* Goals:
        Set only the bits at (boardIndex + moveIndex) to 1
        Ensure that "wrap-around" moves aren't included
    */
    for(int boardIndex = 0; boardIndex < 64; boardIndex++){
        // set up empty bitboard
        BitBoard board = 0LL;

        // from boardIndex work out X & Y
        int xPos = boardIndex & 7;
        int yPos = boardIndex / 8;

        // for move in moves
        for(int moveIndex = 0; moveIndex < 8; moveIndex++){

            // find the offset from the starting square (1) that represents a valid move
            int yOffset = knightMoves[moveIndex][0] + yPos;
            int xOffset = knightMoves[moveIndex][1] + xPos;
            
            // bounds / "wrap-around" check ->
            // if each offset is within the board's bounds (0 to 7)
            if (yOffset >=0 && yOffset < 8 && xOffset >= 0 && xOffset < 8) {
                int validMovePos = (yOffset * 8) + xOffset;
                //std::cout << "\n validMovePos: " << validMovePos << std::endl;
                BitBoard validMoveBoard = 1;
                validMoveBoard = validMoveBoard << validMovePos;
                board = board | validMoveBoard;
            }
        }
        
        BitBoard bboard = board;
        
        // std::cout << "\n board: " << boardIndex + 1 << std::endl;
        bboard.printBitboard();

        // assign our bitboard to this index
        _knightBitBoards[boardIndex] = board;
    }
}

void Chess::generateKingBitboards(){
    int kingMoves[4][2] = {
        {1, 0}, // right
        {0, 1}, // up
        {-1, 0}, // left
        {0, -1} // down
        // ..hidden move to come...
    };

    for(int boardIndex = 0; boardIndex < 64; boardIndex++){
        BitBoard board = 0LL;

        // from boardIndex work out X & Y
        int xPos = boardIndex & 7;
        int yPos = boardIndex / 8;

        // for move in moves
        for(int moveIndex = 0; moveIndex < 4; moveIndex++){

            // find the offset from the starting square (1) that represents a valid move
            int yOffset = kingMoves[moveIndex][0] + yPos;
            int xOffset = kingMoves[moveIndex][1] + xPos;
            
            // bounds / "wrap-around" check ->
            // if each offset is within the board's bounds (0 to 7)
            if (yOffset >=0 && yOffset < 8 && xOffset >= 0 && xOffset < 8) {
                int validMovePos = (yOffset * 8) + xOffset;
                //std::cout << "\n validMovePos: " << validMovePos << std::endl;
                BitBoard validMoveBoard = 1;
                validMoveBoard = validMoveBoard << validMovePos;
                board = board | validMoveBoard;
            }
        }
        
        BitBoard bboard = board;
        
        std::cout << "\n board: " << boardIndex + 1 << std::endl;
        bboard.printBitboard();

        // assign our bitboard to this index
        _knightBitBoards[boardIndex] = board;
    }
}

// printStateString function for pawns

// void printStateString(std::string stateString) {
//     std::cout << "\n  a b c d e f g h\n";
//     for (int rank = 7; rank >= 0; rank--) {
//         std::cout << (rank + 1) << " ";
//         for (int file = 0; file < 8; file++) {
//             int square = rank * 8 + file;
//             if (_data & (1ULL << square)) {
//                 std::cout << "X ";
//             } else {
//                 std::cout << ". ";
//             }
//         }
//         std::cout << (rank + 1) << "\n";
//         std::cout << std::flush;
//     }
//     std::cout << "  a b c d e f g h\n";
//     std::cout << std::flush;
// }

#pragma endregion