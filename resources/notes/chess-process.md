# Chess Process

## Board structure
* The chess board is arranged as:
* ranks 8-1 from top-down, and
* files a-h from left-right.


## The board as bits
Each **bitboard** will have 64 bits, where each bit represents a valid location that a given piece can move, given its current location.

Each **piece** will have 64 bitboards, one for each position that piece could be in.

## Bit Manipulation (on board)
To flip true bits that represent 21, do: 
```c++
// let board represent 8 unsigned bits ->
// uint8_t board
board = 0;
board = board ^ 21; // binary -> 0b 0001 0101
```

To move a bitboard's bits to the left by 3 spaces:
```c++
board = 6;
// 0b 0000 0110

board = board << 3; // left shift
// 0b 0011 0000

board = board >> 4; // and right shift
// 0b 0000 0011
```

### Bit shifting:

### Bit sliding:

