#include "Chess.h"
#include <limits>
#include <cmath>
#include <ctype.h>
#include "GameState.h"

Chess::Chess()
{
    _grid = new Grid(8, 8);
    _gamestate.init("RNBQKBNRPPPPPPPP00000000000000000000000000000000pppppppprnbqkbnr", WHITE);
    _gamestate.generateAllMoves();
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

    ////
    // Esther helper notes:
        // The space at 0x0 is top left, and 7x7 is bottom right.
        // We move through each row left to right, and each column top to down.

        // if that coord is in piece notation,
        // use pieceForPlayer to set and load the piece for that char
        
        // if char's unicode val represents a lowecase letter, add the black piece it represents
        // if char's unicode val represents an uppercase letter, add the white piece it represents
        // if char's unicode val represents a number (can be 1 to 8) skipCount, increment i by skipCount minus 1 (because we still increment at the end of the loop)
        // if the next character is a slash "/", we can move up a column
    ////

    size_t fenLen = fen.length();
    int x = 0;
    int y = 0;
    for(int i = 0; i < fenLen; i++){
        // if the fen value is a slash, increment y and reset x to 0
        if(fen[i] == '/'){
            y += 1;
            x = 0;
            continue;
        }
        // else if the fen value is a digit, increment x by that amount;
        else if(__ascii_isdigit(fen[i])){
            //std::cout << "digit: " << fen[i] << std::endl;
            char offsetForNum = '0';
            int skipCount = fen[i] - offsetForNum;
            //std::cout << "skipCount: " << skipCount << std::endl;
            x += skipCount;
            continue;
        }
        // else if the fen value is a letter,
        // add a piece to the board, given the letter's case and alphabet letter
        else if(__ascii_isalpha(fen[i])){
            // leaving this here to show how isupper() and islower() from <ctype.h> help
            // std::cout << "alpha(betic): " << fen[i] << std::endl;
            // if(isupper(fen[i])){
            //     std::cout << "alpha(betic) upper: " << fen[i] << std::endl;
            // }
            // else if(islower(fen[i])){
            //     std::cout << "alpha(betic) lower: " << fen[i] << std::endl;
            // }
            int player = isupper(fen[i]) ? 0 : 1; // 0 for player one and white, 1 for player two and black
            ChessPiece pieceType = charToPieceType(fen[i]);
            //std::cout << pieceType << std::endl;
            Bit* bit = PieceForPlayer(player, charToPieceType(fen[i]));
            if(bit){
                // subtracting y from 7 helps us set the white pieces at the bottom instead of the top,
                // and same idea for the black pieces
                bit->setPosition(_grid->getSquare(x, 7-y)->getPosition());
                _grid->getSquare(x, 7-y)->setBit(bit);
            }
        }
        x++;
    }

    // convert a FEN string to a board
    // FEN is a space delimited string with 6 fields
    // 1: piece placement (from white's perspective)
    // NOT PART OF THIS ASSIGNMENT BUT OTHER THINGS THAT CAN BE IN A FEN STRING
    // ARE BELOW
    // 2: active color (W or B)
    // 3: castling availability (KQkq or -)
    // 4: en passant target square (in algebraic notation, or -)
    // 5: halfmove clock (number of halfmoves since the last capture or pawn advance)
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

int Chess::evaluateBoard(const std::string& state){
    int boardValues[128];
    boardValues['P'] = 10;
    boardValues['N'] = 40;
    boardValues['Q'] = 40;
    boardValues['P'] = 50;
    boardValues['P'] = 50;
    boardValues['P'] = 90;
    boardValues['P'] = 900;
    boardValues['P'] = 10;
    boardValues['P'] = 10;
    boardValues['P'] = 10;
    boardValues['P'] = 10;
    return 1;
}

#pragma region "Chess Moves - String"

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