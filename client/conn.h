// conn.h - the network functions the GUI uses.
//
// The GUI never touches sockets directly. It only calls these, and
// client/conn.cpp (networking side, built on common/net.h) does the real work.
// Messages are text lines ending in '\n', since TCP doesn't keep message
// boundaries on its own. poll() runs every frame, so nothing here can block.
#pragma once

#include <string>

class Conn {
public:
    // Connecting -> Connected, then Closed (someone hung up) or Failed (error)
    enum class Status { Idle, Connecting, Connected, Failed, Closed };

    Conn();
    ~Conn();
    Conn(const Conn&) = delete;
    Conn& operator=(const Conn&) = delete;

    // Start a non-blocking connect. Returns false (and sets error()) if it
    // failed right away, e.g. the host name could not be resolved.
    bool start(const std::string& host, int port);

    // Advance the connect, flush pending writes, read whatever has arrived.
    Status poll();

    // Pop one complete server line (without the trailing \n or \r\n).
    bool nextLine(std::string& out);

    // Queue one message; "\n" is appended. Returns false if not connected.
    bool send(const std::string& line);

    // Close the socket (sends FIN). Status becomes Closed.
    void close();

    Status status() const;
    const std::string& error() const;   // reason after Failed / Closed
    const std::string& peer() const;    // "ip:port" of the server, for the status strip

private:
    struct Impl;   // socket details stay hidden in conn.cpp
    Impl* impl_;
};
