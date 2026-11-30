//server game flow (role 2): state machine, turn order, move validation, message handling
//
//Game owns both boards and enforces every rule, the clients only ever learn hit / miss / sunk
//results, never where the opponent's ships are (fog of war is enforced here, on the server)
//
//there are no sockets in this file. the server loop (server/game_server.cpp) feeds in
//connects, lines and disconnects, then drains three queues after every call:
//  takeOutgoing()  protocol lines to send to each player
//  takeKicks()     players whose socket should be closed, after their lines are sent
//  takeLog()       human-readable events for the server log
//keeping the network out makes every rule unit-testable without a real connection (tests/test_game.cpp)
//
//players are slots 0 and 1 here, the protocol calls them player 1 and player 2
//states: WAITING_FOR_PLAYERS -> PLACING -> PLAYING -> GAME_OVER -> back to WAITING_FOR_PLAYERS
#pragma once

#include <string>
#include <vector>

#include "board.h"

//the four server states from the project plan, in the order a game goes through them
enum class Phase {
    WaitingForPlayers,   //fewer than two players have said HELLO, early placing is allowed
    Placing,             //both players joined, fleets are being placed
    Playing,             //both fleets placed, players take turns firing
    GameOver             //someone won or left, only lasts until reset() wipes the game
};

//"WAITING_FOR_PLAYERS" etc, the spelling the plan uses, for the log
const char* phaseName(Phase p);

//one protocol line queued for one player
struct OutMsg {
    int player;         //0 or 1
    std::string text;   //one protocol line without the trailing \n
};

class Game {
public:
    //turnTimeoutSec > 0 makes a player who stalls that long on their turn lose, 0 turns it off
    explicit Game(double turnTimeoutSec = 0);

    //---- called by the server loop ----

    //a TCP connection was accepted on this slot, addr is "ip:port", for the log
    void onConnect(int player, const std::string& addr);
    //one complete line (no \n) arrived from that player's socket
    void onLine(int player, const std::string& line);
    //recv() returned 0 (clean close, FIN) or failed on that player's socket
    void onDisconnect(int player);
    //call every loop pass with seconds from any steady clock, drives the turn timeout
    void tick(double now);

    //---- drained by the server loop after every call above ----
    //send everything in takeOutgoing() first, then close the sockets in takeKicks(), so
    //GAME_OVER and OPP_LEFT reach the client before the FIN.
    //a kicked player is already forgotten, so don't call onDisconnect() for them

    //lines to send since the last call, in the order they were queued
    std::vector<OutMsg> takeOutgoing();
    //slots whose socket should be closed since the last call
    std::vector<int> takeKicks();
    //log events since the last call, some span several lines (board pictures)
    std::vector<std::string> takeLog();

    //---- inspection, for the server and the tests ----

    //current state of the state machine
    Phase phase() const { return phase_; }
    //slot whose turn it is, -1 outside PLAYING
    int turn() const { return turn_; }
    //first slot nobody is connected on, -1 if both are taken (the server rejects a 3rd client)
    int freeSlot() const;
    //a socket is open on this slot
    bool connected(int player) const { return valid(player) && p_[player].connected; }
    //this player has sent HELLO and got WELCOME
    bool joined(int player) const { return valid(player) && p_[player].joined; }
    //name from HELLO, empty before that. a bad slot number falls back to slot 0
    const std::string& name(int player) const { return p_[valid(player) ? player : 0].name; }
    //that player's own board (ships and shots fired at it). a bad slot number falls back to slot 0
    const Board& board(int player) const { return p_[valid(player) ? player : 0].board; }

    //longer HELLO names are cut to this, the client's name box allows 16 characters too
    static constexpr size_t MAX_NAME = 16;

private:
    //everything the server knows about one slot
    struct Player {
        bool connected = false;   //socket open
        bool joined = false;      //sent HELLO
        std::string addr;         //"ip:port" of the client, for the log
        std::string name;         //from HELLO, one token, at most MAX_NAME characters
        Board board;              //this player's fleet and the opponent's shots at it
    };

    //true for slot 0 or 1, guards the public inspection functions
    static bool valid(int player) { return player == 0 || player == 1; }
    //"P1 Ann (1.2.3.4:5555)", how a player is named in the log
    std::string who(int player) const;

    //queue one protocol line for a player, dropped if they are not connected
    void send(int player, const std::string& text);
    //queue "ERR <reason>", the reply to any bad, early or out-of-turn message
    void err(int player, const std::string& reason);
    //queue one log event
    void log(const std::string& text);
    //change state and log the transition, does nothing if already in that state
    void setPhase(Phase next);

    //one handler per client command, w is the line split into words, w[0] is the command
    void handleHello(int player, const std::vector<std::string>& w);
    void handlePlace(int player, const std::vector<std::string>& w);
    void handleFire(int player, const std::vector<std::string>& w);

    //move to PLAYING once both players joined and placed all five ships
    void maybeStart();
    //tell both players whose turn it is and restart the turn timer
    void sendTurns();
    //put both boards in the log, the server sees everything while clients see fog
    void logBoards(const char* when);
    //send GAME_OVER WIN / LOSE, close both players and start over
    void endGame(int winner, const std::string& why);
    //forget both players and go back to WAITING_FOR_PLAYERS
    void reset();

    Player p_[2];                                //slot 0 = player 1, slot 1 = player 2
    Phase phase_ = Phase::WaitingForPlayers;     //current state
    int turn_ = -1;                              //slot allowed to FIRE, -1 outside PLAYING
    double timeout_;                             //seconds per turn, 0 = no timeout
    double now_ = 0;                             //last time passed to tick()
    double turnStart_ = 0;                       //now_ when the current turn began
    std::vector<OutMsg> out_;                    //lines waiting for takeOutgoing()
    std::vector<int> kicks_;                     //slots waiting for takeKicks()
    std::vector<std::string> log_;               //events waiting for takeLog()
};
