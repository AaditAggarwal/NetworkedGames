//don't include winsock2.h here, it clashes with raylib
#pragma once

#include <cstdint>
#include <string>
#include <vector>

//socket handle that fits both Windows and POSIX
using sock_t = std::intptr_t;
constexpr sock_t BAD_SOCK = -1;

//start Winsock (Windows) or ignore SIGPIPE (POSIX)
bool netInit();
//release Winsock on Windows
void netShutdown();

//blocking: wait for one player to connect
sock_t hostAndWait(uint16_t port);
//blocking: connect to a host
sock_t joinPeer(const std::string& ip, uint16_t port);

enum class ConnState { Idle, Waiting, Connected, Failed };

//non-blocking host or join, checked once per frame
class Connector {
public:
    Connector() = default;
    ~Connector() { cancel(); }
    Connector(const Connector&) = delete;
    Connector& operator=(const Connector&) = delete;

    //start listening without waiting
    bool hostStart(uint16_t port);
    //start connecting, give up after timeoutSec
    bool joinStart(const std::string& ip, uint16_t port, double timeoutSec = 5.0);
    //check progress without blocking
    ConnState poll();
    //hand over the connected socket
    sock_t take();
    //close everything and go back to Idle
    void cancel();

    ConnState state() const { return state_; }
    const std::string& error() const { return err_; }
    bool hosting() const { return hosting_; }

private:
    //close sockets and remember why
    ConnState fail(const std::string& why);
    sock_t listen_ = BAD_SOCK;
    sock_t sock_ = BAD_SOCK;
    ConnState state_ = ConnState::Idle;
    bool hosting_ = false;
    double deadline_ = 0;
    std::string err_;
};

//for the game server: a non-blocking listener that accepts many clients
sock_t listenOn(uint16_t port, std::string& err);
sock_t acceptClient(sock_t listener);   //BAD_SOCK if nobody is waiting
//sleep until a socket has data or ms pass
void waitReadable(const std::vector<sock_t>& socks, int ms);

//this computer's IPv4 addresses, without 127.x
std::vector<std::string> localAddresses();

//send one message, adds the \n
bool sendLine(sock_t s, const std::string& line);
//turn off Nagle and make the socket non-blocking
bool prepareSocket(sock_t s);
//"ip:port" of the other side
std::string peerAddress(sock_t s);
//close the socket, sends FIN
void closeSock(sock_t s);

//collects bytes from TCP and splits them into lines
class LineReader {
public:
    //read what arrived, false if closed or broken
    bool pump(sock_t s);
    //pop one full line without the \n
    bool next(std::string& out);
    static constexpr size_t MAX_BUF = 64 * 1024;
private:
    std::string buf;
};
