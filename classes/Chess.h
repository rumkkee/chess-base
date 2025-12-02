#pragma once

#include "Game.h"
#include "Grid.h"
#include "Bitboard.h"

constexpr int pieceSize = 80;

class Chess : public Game
{
public:
    Chess();
    ~Chess();

    void setUpBoard() override;

    bool canBitMoveFrom(Bit &bit, BitHolder &src) override;
    bool canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;
    void clearBoardHighlights();
    void bitMovedFromTo(Bit &bit, BitHolder &src, BitHolder &dst);
    bool actionForEmptyHolder(BitHolder &holder) override;
    
    int evaluateBoard(const std::string& state);

    void stopGame() override;

    Player *checkForWinner() override;
    bool checkForDraw() override;

    std::string initialStateString() override;
    std::string stateString() override;
    void setStateString(const std::string &s) override;

    Grid* getGrid() override { return _grid; }

    struct Move {
       int from;
       int to;
    };

private:
    Bit* PieceForPlayer(const int playerNumber, ChessPiece piece);
    Player* ownerAt(int x, int y) const;
    void FENtoBoard(const std::string& fen);
    char pieceNotation(int x, int y) const;

    void generateBitboards();
    void generateKnightBitboards();
    void generateKingBitboards();

    Grid* _grid;
    std::vector<Move> _moves;

    // generateAllMoves() is ran at the start of every turn
    // does it bake what's possible given the placement of other pieces?

    // engine can honestly just be about 500 lines

    // each bitboard here represents the knight's valid moves when its at that bit / location
    Bitboard _knightBitBoards[64];
    Bitboard _kingBitboards[64];

    // BitBoard _kingBitBoards[64];
};