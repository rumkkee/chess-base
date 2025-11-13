-- cloth.
It's Thursday morning, 

The current task is setting up valid moves for this odd trio: 
* Knight, Pawn, King.

I'm going to first plan the workflow of using strings vs bitboards for Knight, and then decide which strategy I want to try first.

With this comes where I'll write these functions, and how to set them up to quickly test either string or bitboard method.
* I'll write them in the Chess.cpp file under the region "FindMoves"
* I'll first try with strings to get the logic down, then do bits

precompute bitboards for the knights

pawns dont have precomputed bitboards

kings do need a prec bitboard