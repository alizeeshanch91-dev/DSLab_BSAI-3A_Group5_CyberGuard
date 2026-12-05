<img width="1254" height="1254" alt="CyberGuard Neon Security Dashboard" src="https://github.com/user-attachments/assets/7e2335a1-e2f7-4087-979d-51a68a68650a" />

# CyberGuard – AI-Based Cyber Threat Monitoring System

Simulated security events go into a queue, get checked by fixed rules, and the suspicious ones become alerts that an analyst reviews from most to least urgent. The C++ program does all the work. A black / green / cream retro terminal page in your browser is the screen.

Nothing to install. No STL containers (`vector`, `queue`, `stack`, `map`), no `<algorithm>`, no templates, no libraries. The web server is written with plain sockets.

## How it fits together

```
browser (index.html, style.css, app.js)
        |   asks questions, gets JSON
        v
Server.cpp  (tiny web server, plain sockets)
        v
Api.cpp     (turns each request into an action)
        v
Queue  ->  RuleEngine (Hash Table)  ->  Heap  ->  Stack
                      \
                       +--> Graph (attack map)
```

## Data structures

| Structure | Files | Used for |
|-----------|-------|----------|
| Queue (linked list) | `Queue.h/.cpp` | Incoming events, first in first out |
| Hash Table (chaining) | `HashTable.h/.cpp` | Blacklist, failed login counter per IP, name lookup in the graph |
| Heap (max-heap, array) | `Heap.h/.cpp` | Pending alerts, highest severity first |
| Stack (linked list) | `Stack.h/.cpp` | Review log and undo |
| Graph (adjacency list) | `Graph.h/.cpp` | Attack map, BFS, DFS, suspicious report |

## Rules

| Rule | Severity |
|------|----------|
| Source IP is blacklisted | 8 |
| 5 or more failed logins in a row from one IP | 7 |
| Successful login right after 5+ failed logins | 9 |
| Login between 00:00 and 05:59 | 4 |
| Port scan | 6 |
| Download of 500 MB or more | 8 |

One event can break several rules: the highest severity is used and all reasons are shown.
Labels: 9-10 CRITICAL, 7-8 HIGH, 5-6 MEDIUM, 1-4 LOW.

## Files

```
Event.h / Event.cpp       Event and Alert (shared by everyone)
Queue.h / Queue.cpp       Part 1
HashTable.h / .cpp        Part 2
RuleEngine.h / .cpp       Part 2
Heap.h / Heap.cpp         Part 3
Stack.h / Stack.cpp       Part 4
Graph.h / Graph.cpp       Part 5
Api.h / Api.cpp           Part 6  (actions the page can ask for)
Server.h / Server.cpp     Part 6  (tiny web server)
main.cpp                  Part 6
index.html style.css app.js   the screen
events.txt                simulated events
```

## Work split

| # | Part | Owner |
|---|------|-------|
| 1 | Event Queue | Ali |
| 2 | Rule Engine (Hash Table) | Ali |
| 3 | Alert Priority System (Heap) | Ali |
| 4 | Review Log / Undo (Stack) | Tayyab |
| 5 | Attack Map (Graph) | Tayyab |
| 6 | Server, API and web page | Both |
| 7 | `Event.h` |  Tayyab |


## Run it

Keep **all files in one folder**. The program looks for `events.txt`, `index.html`, `style.css` and `app.js` in the folder it is started from.

### Linux, WSL, Mac

```
g++ -o cyberguard *.cpp
./cyberguard
```

On WSL your `D:` drive is `/mnt/d`, so for example `cd /mnt/d/assignments/CyberGuard` first.

### Windows with MinGW

```
g++ -o cyberguard *.cpp -lws2_32
cyberguard
```

### Windows with Visual Studio

1. New **Empty Project** (C++).
2. Copy every file into the project folder (the one with the `.vcxproj`).
3. Add all `.h` and `.cpp` files with **Add → Existing Item**.
4. `Ctrl + F5`.

If Windows says *"An Application Control policy has blocked this file"*, that is Smart App Control blocking any program you build yourself. Run it in WSL instead (see above).

### Then

The program prints `Open this in your browser: http://localhost:8080`. Open that address. Stop the program with `Ctrl + C`.
Only your own computer can connect to it.

## Using the screen

Everything is a button, a key, or a typed command.

| Key | Command | What it does |
|-----|---------|--------------|
| 1 | `load` | Read `events.txt` into the queue |
| 2 | `process` | Check every event against the rules, print the alerts |
| 3 | `review` | Take the most urgent alert (heap pop, stack push) |
| 4 | `undo` | Put the last reviewed alert back (stack pop, heap push) |
| 5 | `report` | Suspicious activity report |
| | `trace <name>` | BFS and DFS from an IP, user or server (or click a node on the map) |
| | `blacklist <ip>` | Add an IP to the blacklist |
| | `history` | Reviewed alerts |
| | `status` | Counters |
| | `clear` / `help` | |
| / | | Jump to the prompt |

Demo order: `1` → `2` → `3` → `3` → `4` → click `172.16.0.8` on the map → `5`.

Events are loaded once per run. To load again, restart the program.

## Input file format

```
id hour ip user server type sizeMB
12 14 198.51.100.23 guest file-server PORT_SCAN 0
```

Types: `LOGIN_OK`, `LOGIN_FAIL`, `PORT_SCAN`, `FILE_ACCESS`, `DOWNLOAD`.

## Problems

| Problem | Fix |
|---------|-----|
| Page says BACKEND OFFLINE | The C++ program is not running. Start it, then reload the page. |
| `Could not open events.txt` | Start the program from the folder that contains `events.txt`. |
| `Port 8080 is already in use` | Close the other CyberGuard window, or change `8080` in `main.cpp`. |
| Page will not open from Windows while the program runs in WSL | Run `wsl --shutdown` in PowerShell, start WSL again, and retry. |
| `undefined reference to WSAStartup` | MinGW needs `-lws2_32` at the end of the g++ line. |
