# Networked Battleship

A two-player Battleship game you play over a network. Each player has their own window, and the two computers talk to each other over TCP.

## How it works

There is one program, `battleship`. When you open it, you pick **HOST** or **JOIN**.

- **HOST** starts a game on your computer and waits for someone to join.
- **JOIN** connects to a computer that is hosting.

The host's program also runs the game server in the background. The server knows where both players' ships are, checks every move and decides every hit and miss. Each player's window only shows their own ships, plus the hits and misses on the enemy.

## Building

### 1. Install the tools

You need Git, Python 3 and a C++17 compiler:

- **Windows:** MinGW-w64 (g++), on your PATH
- **Mac:** run `xcode-select --install`
- **Linux:** run `sudo apt install g++`, plus the libraries raylib needs for the window:

```
sudo apt install libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

Python is only used to install CMake and Ninja, so you don't have to install them yourself.

### 2. Get the code

```
git clone https://github.com/AaditAggarwal/NetworkedGames
cd NetworkedGames
```

### 3. Install CMake and Ninja

Mac/Linux:

```
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

Windows:

```
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
```

### 4. Build

```
cmake -S . -B build -G Ninja -DFETCH_RAYLIB=ON
cmake --build build
```

The first time, CMake downloads raylib 5.5 (the window library) into `build/`, so this needs internet and takes a minute or two. After that, only `cmake --build build` is needed.

This gives you, in `build/` (with `.exe` on Windows):

| Program | What it does |
|---|---|
| `battleship` | The game |
| `battleship_server` | A server with no window, if you want one computer to only run the game. Usage: `battleship_server [port] [turn_timeout_seconds]`. It prints a timestamped log of everything that happens |
| `test_board`, `test_game`, `test_net` | Tests |

### 5. Run the tests

```
build/test_board    # placing ships, firing, hit/miss/sunk
build/test_game     # turns, rules, wrong moves, disconnects, timeouts
build/test_net      # real connections on this computer, including a full game through the server
```

Each one prints `PASS` or `FAIL` for every test and a total at the end. `ctest --test-dir build` runs all three.

**No CMake?** `make test` builds and runs the tests with just a compiler. The game itself still needs raylib, so use CMake for that.

### 6. Start the game

```
build/battleship          # Windows: build\battleship.exe
```

The default port is 5000, and every example below uses it.

**Mac: use 5001.** macOS's AirPlay Receiver already listens on port 5000, so the game connects to AirPlay instead and waits forever. Wherever this README says 5000, use 5001 on a Mac (both players), or turn off AirPlay Receiver in System Settings → General → AirDrop & Handoff.

## Playing a game

1. Both players connect to the same network. A phone hotspot works best, because school Wi-Fi often blocks computers from talking to each other.
2. **Host:** open `battleship`, type your name and click **HOST**. The window shows your address, like `192.168.1.23:5000`. Send that to the other player. If Windows asks about the firewall, click **Allow**.
3. **Other player:** open `battleship`, type the host's IP (like `192.168.1.23`), port `5000` and your name, then click **JOIN**.
4. Both windows switch to the game screen. Place your ships on **YOUR FLEET** (left grid):
   - move the mouse over the grid to see where the ship will go
   - press **R** or right-click to turn it
   - left-click to place it
   - ships are placed one at a time: Carrier (5), Battleship (4), Cruiser (3), Submarine (3), Destroyer (2)
5. When both players are done, the battle starts. The host shoots first.
6. On your turn, click a square on **ENEMY WATERS** (right grid). You see if it was a hit or a miss, and you get told when you sink a ship. Turns switch after every shot.
7. Sink all five enemy ships to win. Press **N** to go back to the start screen or **Esc** to quit.

If the other player closes their window, you see **OPPONENT LEFT**.

**Playing alone to test:** open `battleship` twice on one computer. In the first window, type a name and click HOST. In the second, type `127.0.0.1`, the same port and a name, and click JOIN. Then place ships and play both sides, switching windows each turn.

**From a terminal** instead of the buttons:

```
build/battleship host 5000 Alice
build/battleship join 127.0.0.1 5000 Bob
```

**With the standalone server:** run `build/battleship_server 5000` on one computer, then both players click JOIN with that computer's IP and port 5000. The server prints every message and both boards as the game goes.

### Controls

| When | What to do |
|---|---|
| Start screen | Tab or arrow keys to switch boxes. **JOIN** (or Enter) to join, **HOST** (or F2) to host |
| Placing ships | Mouse over YOUR FLEET to preview, **R** or right-click to rotate, left-click to place |
| Your turn | Left-click a square in ENEMY WATERS to fire |
| Game over | **N** for a new game, **Esc** to quit |
| Any time | **F11** fullscreen. The window can also be resized or maximized |
| Any time | **F1** turns on RAW MODE, which skips the window's own checks so you can see the server reject bad moves |

The bottom of the window logs every message sent (`>`) and received (`<`).

## Sharing the game

On Windows the build makes a single file, `build\battleship.exe`. Send it to the other player and they can run it. If Windows shows "Windows protected your PC", click **More info → Run anyway**.

Mac and Linux players need to build it themselves (see [Building](#building)).

## The messages

You can play by typing into `nc <host-ip> 5000`.

What the player sends:

| Message | Example | Meaning |
|---|---|---|
| `HELLO <name>` | `HELLO Alice` | First message after connecting |
| `PLACE <ship> <square> H/V` | `PLACE CARRIER A1 H` | Place a ship going right (H) or down (V) from that square |
| `FIRE <square>` | `FIRE B7` | Shoot at a square |

What the server sends back:

| Message | Meaning |
|---|---|
| `WELCOME 1` or `WELCOME 2` | You are player 1 or 2 |
| `WAIT` | Waiting for the other player |
| `PLACE_OK <ship>` | Your ship was placed |
| `START` | Both fleets are ready, the battle begins |
| `YOUR_TURN` / `OPP_TURN` | Whose turn it is |
| `RESULT B7 HIT` | What your shot did: `MISS`, `HIT` or `SUNK <ship>` |
| `OPP_FIRED B7 MISS` | Where the other player shot at you, and what it did |
| `GAME_OVER WIN` / `GAME_OVER LOSE` | The game is over |
| `OPP_LEFT` | The other player left |
| `ERR <reason>` | That move wasn't allowed. Nothing changes and it's still your turn |

Board rules:

- Squares go from `A1` (top-left) to `J10`. The letter is the row, the number is the column.
- Ships can touch but can't overlap or go off the board.
- You can't shoot the same square twice.

## The networking

Uses the operating system's built-in sockets (Winsock on Windows, sockets on Mac/Linux).

- **Connecting:** the host listens on a port, the joiner connects, and TCP does its three-way handshake.
- **Non-blocking:** connecting, sending and receiving never block, so the window keeps drawing while it waits. Joining gives up after 5 seconds if nobody answers.
- **Splitting messages:** incoming bytes are buffered and split on the newline, so partial or combined messages are handled.
- **No delay:** `TCP_NODELAY` is set so small messages are sent immediately.
- **Leaving:** closing the window ends the connection. The other side notices and shows that the opponent left.

## Files

| Path | What's in it |
|---|---|
| `common/net.h/.cpp` | The socket code: listen, connect, send, receive, split messages, find this computer's IP |
| `common/rules.h/.cpp` | Ship sizes and names, reading squares like `B7` |
| `server/board.h/.cpp` | One player's board: placing ships, taking shots, hit/miss/sunk |
| `server/game.h/.cpp` | The game itself: turns, checking moves, which messages to send |
| `server/game_server.h/.cpp` | Connects the game to the network: accepts two players, reads their messages, sends replies |
| `server/main.cpp` | The standalone `battleship_server` program |
| `client/main.cpp` | Starts the window, handles HOST / JOIN, runs the main loop |
| `client/conn.h/.cpp` | The player's connection to the server |
| `client/state.h/.cpp` | What the player knows: their ships and what they've learned about the enemy |
| `client/view.h/.cpp` | Draws the screens, both grids and the message log |
| `client/input.h/.cpp` | Mouse and keyboard |
| `tests/` | The tests |

## Problems

| You see | Try this |
|---|---|
| "connection refused" | Nobody is hosting at that IP and port. Check both |
| "no answer from the host" | Wrong IP, a firewall, or not on the same network. Try a phone hotspot |
| "port already in use" | Something else is using that port. Use a different port, like 5001 |
| CMake fails downloading raylib | Check your internet connection and run the `cmake -S . -B build ...` line again |
| The joiner can't connect but the IP is right | Windows treats the Wi-Fi as **Public** and the firewall blocks it. Set the Wi-Fi to **Private** (Settings → Network → Wi-Fi → your network), or allow `battleship.exe` on Public networks in Windows Firewall |
| The address changed | The IP comes from whatever network you're on, so it is different at home and in class. Always use the one the host screen shows that day |
