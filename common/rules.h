//battleship rules shared by the server and the client
//server and client both use this file so they always agree on cells and ship names
//cells: letter is the row (a..j top to bottom), number is the column (1..10), a1 is top-left
//letter as the row matches how the client draws the grid
//PLACE cell is the ship's top-left end, H extends right and V extends down
//using one end and a direction means each placement can only be written one way
#pragma once

#include <string>

//rows and columns are 0-based in the code, the protocol uses letters and 1..10
constexpr int GRID = 10;
constexpr int NUM_SHIPS = 5;

//name is what the protocol sends, len is how many hits sink it
struct ShipType { const char* name; int len; };
//the fleet, the index is the ship id so arrays can be indexed by ship
extern const ShipType SHIPS[NUM_SHIPS];

int shipIndex(const std::string& name);    //-1 if unknown, case-insensitive

//"B7" -> row and col, false if it's not on the board so the server can send ERR
bool parseCell(const std::string& s, int& row, int& col);
//row and col -> "B7", the reverse of parseCell
std::string cellName(int row, int col);

//"H" or "V", case-insensitive, false for anything else
bool parseOrientation(const std::string& s, bool& vertical);
