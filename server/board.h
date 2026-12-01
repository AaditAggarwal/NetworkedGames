//one player's 10x10 board, their fleet and the shots fired at it
//pure game logic with no sockets, the server keeps one per player (usage in server/README.md)
//that way tests/test_board.cpp can test every rule without a network
//only the server has boards, clients never see the other player's ships
#pragma once

#include <string>

#include "../common/rules.h"

//why a PLACE was rejected
enum class PlaceError { None, UnknownShip, AlreadyPlaced, OutOfBounds, Overlap };

//result of one FIRE, the last two mean the shot was rejected
enum class Shot { Miss, Hit, Sunk, OutOfBounds, AlreadyFired };

//what the server needs to send RESULT, OPP_FIRED or ERR
struct ShotResult {
    Shot shot = Shot::Miss;
    int ship = -1;    //ship that was hit or sunk, -1 on a miss or error
    //false means the server sends ERR and the turn doesn't change
    bool ok() const { return shot == Shot::Miss || shot == Shot::Hit || shot == Shot::Sunk; }
};

class Board {
public:
    Board() { reset(); }
    //clears ships and shots so the board can be reused next game
    void reset();

    //placing
    PlaceError place(int ship, int row, int col, bool vertical);
    bool isPlaced(int ship) const;
    bool allPlaced() const;

    //playing
    //a rejected shot changes nothing so the server can send ERR and keep the same turn
    ShotResult fire(int row, int col);
    bool isSunk(int ship) const;
    bool allSunk() const;
    int shipsLeft() const;

    //inspection for the server log and tests
    int shipAt(int row, int col) const;    //ship covering the cell, or -1
    bool firedAt(int row, int col) const;
    std::string render() const;           //ascii picture of the board

private:
    //fixed size arrays since the board never changes size
    //ship index or -1, storing the index means a hit knows which ship it hit
    int cells_[GRID][GRID];
    //cells already shot at, so misses are remembered and repeats get rejected
    bool fired_[GRID][GRID];
    //which ships are placed, stops placing one twice and tells the server when to START
    bool placed_[NUM_SHIPS];
    //hits per ship, a ship is sunk when this reaches its length
    int hits_[NUM_SHIPS];
};

//protocol text helpers
const char* placeErrorText(PlaceError e);   //text after "ERR " for a bad PLACE
const char* shotErrorText(Shot s);          //text after "ERR " for a bad FIRE
std::string shotToken(const ShotResult& r); //"MISS", "HIT", or "SUNK CARRIER"
