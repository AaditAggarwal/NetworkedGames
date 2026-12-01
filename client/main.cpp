// main.cpp - starts the game window and runs the main loop.
//
// Usage: battleship host <port> [name]          host a game, the other player joins you
//        battleship join <ip> <port> [name]     join a host
//        battleship [ip] [port] [name]          same as join; no args opens the connect screen
//
// Everything runs on one thread. Each frame we check the network, handle
// input, and draw. Nothing is allowed to wait, or the window would freeze.
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../server/game_server.h"
#include "conn.h"
#include "input.h"
#include "raylib.h"
#include "state.h"
#include "view.h"

// Hosting: start the server in this window, then join it like a normal
// player over 127.0.0.1. That way the host plays by the same rules as the
// other player and can't see their ships.
static void beginHost(ClientState& s, Conn& conn, GameServer& server, double now) {
    int port = std::atoi(s.port.c_str());
    if (port <= 0 || port > 65535) { s.setNotice("Enter a port between 1 and 65535", now, true); return; }
    if (!server.start((uint16_t)port)) { s.setNotice(server.error(), now, true); return; }   // e.g. port already in use

    // connect to ourselves, then put back the IP the user typed
    std::string typed = s.host;
    s.host = "127.0.0.1";
    beginConnect(s, conn, now);
    s.host = typed;
    if (s.phase != Phase::Connecting) { server.stop(); return; }

    // show our IP addresses so the other player knows where to join
    s.hosting = true;
    for (const std::string& ip : localAddresses()) s.joinAt += (s.joinAt.empty() ? "" : " or ") + ip + ":" + s.port;
    if (s.joinAt.empty()) s.joinAt = "this computer's IP, port " + s.port;
}

//reads the command line, opens the window, then runs one network + input + draw pass per frame
int main(int argc, char** argv) {
    // command-line args just fill in the connect screen
    ClientState s;
    std::string mode = argc > 1 ? argv[1] : "";
    //a = where the ip / port args start, after "join" or right away if no mode word was given
    int a = (mode == "host" || mode == "join") ? 2 : 1;
    if (mode == "host") {
        if (argc > 2) s.port = argv[2];
        if (argc > 3) s.name = argv[3];
        s.wantHost = true;
    } else {
        if (argc > a) s.host = argv[a];
        if (argc > a + 1) s.port = argv[a + 1];
        if (argc > a + 2) s.name = argv[a + 2];
    }

    //smoother edges, no tearing, and a resizable window, 60 fps is plenty for a turn-based game
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H, "Battleship - CS 4390");
    SetWindowMinSize(SCREEN_W / 2, SCREEN_H / 2);
    SetTargetFPS(60);

    Conn conn;
    GameServer server;   // only used when we host
    if (!s.wantHost && argc > a) beginConnect(s, conn, GetTime());

    bool helloSent = false;   // HELLO goes out once per connection
    while (!WindowShouldClose()) {
        double now = GetTime();

        // HOST was pressed (input.cpp can't reach the server, so it sets a flag)
        if (s.wantHost) {
            s.wantHost = false;
            beginHost(s, conn, server, now);
        }
        // back on the connect screen, so free the port
        if (s.phase == Phase::Connect && server.running()) server.stop();
        // let the server handle any waiting messages without blocking (0 ms)
        server.step(0);
        for (const std::string& l : server.takeLog()) std::printf("[server] %s\n", l.c_str());
        std::fflush(stdout);

        if (s.phase != Phase::Connect) {
            Conn::Status st = conn.poll();

            if (st == Conn::Status::Connected && !helloSent) {
                // TCP handshake is done, now our own handshake: HELLO -> WELCOME
                sendMsg(s, conn, "HELLO " + s.name);
                helloSent = true;
            }

            // TCP can split or merge messages, so only full lines (ending in \n) come out here
            std::string line;
            while (conn.nextLine(line)) s.handleLine(line, now);

            if (st == Conn::Status::Failed || st == Conn::Status::Closed) {
                if (s.phase == Phase::Connecting) {
                    // couldn't connect at all
                    s.phase = Phase::Connect;
                    s.setNotice("Could not connect: " + conn.error(), now, true);
                } else if (s.phase != Phase::GameOver) {
                    // server went away mid-game
                    s.connLost = true;
                    s.phase = Phase::GameOver;
                    s.myTurn = false;
                }
                helloSent = false;
            }
        } else {
            helloSent = false;
        }

        // F11: fullscreen without changing the monitor's resolution
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
        fitToWindow();

        handleInput(s, conn, now);
        drawFrame(s, now);
    }

    // closing sends a FIN, so the server can tell the other player OPP_LEFT
    conn.close();
    CloseWindow();
    return 0;
}
