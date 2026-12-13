# U&U Arcade — Data Structures Assignment 2

**Muhammad Ubaid Ullah (251201008) · Umair Shamsher (251201041)**
Institute of Space Technology — DS-02 — Submitted to Ma'am Ifrah Mansoor

A C++ / Qt desktop arcade with **three games** (Ball Sort, Tic-Tac-Toe, Neon Snake), player records
and a simple **DS Inspector**. Every data structure is written by hand with `struct` nodes,
pointers and arrays. No STL containers or Qt lists are used for any of them.

---

## How to run (Qt Creator)

1. Open **Qt Creator** → *File → Open File or Project…* → choose **`UU_Arcade.pro`** (or `CMakeLists.txt`).
2. Pick your **Desktop MinGW** kit → *Configure Project*.
3. Press the green **Run** button (Ctrl + R).

`uu_arcade.db` is created next to the .exe on the first run and filled with sample players.

**Sample login:** ID `251201000` · password `1234` (all sample players use `1234`).

---

## Folder structure

```
UU_Arcade/
├── main.cpp                 splash screen, theme, main window
├── UU_Arcade.pro            qmake project (Qt Creator)
├── CMakeLists.txt           CMake project (Qt Creator or VS Code)
├── datastructures/          all data structures (plain C++, no Qt)
│   ├── PlayerList.h         SINGLY linked list     – player records
│   ├── TurnList.h           CIRCULAR linked list   – Tic-Tac-Toe turns
│   ├── GameCarousel.h       CIRCULAR linked list   – Home game carousel
│   ├── TubeStack.h          STACK (array)          – one Ball Sort tube
│   ├── MoveStack.h          STACK (linked list)    – Undo / Redo
│   ├── MoveQueue.h          QUEUE (linked list)    – Tic-Tac-Toe replay
│   ├── CircularQueue.h      CIRCULAR QUEUE (array) – Neon Snake key buffer
│   └── Deque.h              DEQUE (doubly linked)  – Neon Snake body
├── database/                optional SQLite load/save of the player list
├── gui/                     Qt screens (they only CALL the data structure functions)
├── tests/ds_tests.cpp       console tests for all 8 data structures (no Qt needed)
├── screenshots/             screenshots of every screen (+ screenshots/errors)
└── docs/                    the design report (Word file)
```

## Where each data structure is used

| Structure | File | Used for | Operations called from the GUI |
|---|---|---|---|
| Singly linked list | `PlayerList.h` | Player records | insertAtEnd, deleteById, update, searchById, searchByName, login, countNodes |
| Doubly linked list (deque) | `Deque.h` | Snake body | insertFront, deleteRear, insertRear, contains |
| Circular linked list | `TurnList.h` | Tic-Tac-Toe turns | addPlayer, nextTurn, previousTurn, rotateStart |
| Circular linked list | `GameCarousel.h` | Home carousel | addGame, next, previous |
| Stack (array) | `TubeStack.h` | Ball Sort tubes | push, pop, peek, isFull, isEmpty |
| Stack (linked list) | `MoveStack.h` | Undo + Redo (Ball Sort), Undo (Tic-Tac-Toe) | push, pop, clear |
| Queue (linked list) | `MoveQueue.h` | Tic-Tac-Toe replay | enqueue, dequeue, removeLast |
| Circular queue (array) | `CircularQueue.h` | Snake key buffer | Enqueue, Dequeue, IsFull, IsEmpty |

## How the GUI talks to the data structures

1. A button / click / key handler in `gui/` reads and **validates** the input.
2. It calls the data structure function (e.g. `main->players.insertAtEnd(...)`).
3. The call and its result appear in the **Live Data Structure Log** at the bottom of the window.
4. The screen is **refreshed by traversing the structure** (`temp = head; while (temp != NULL) ...`).
5. The player list is saved to SQLite by traversing it again.

The **DS Inspector** (6 tabs) draws each structure live.

## Error handling covered

Empty list, missing records, duplicate IDs, invalid input (non-digit IDs, bad names, short
passwords, password mismatch), wrong password, deleting the logged-in player, stack overflow
(full tube), stack underflow (empty tube, nothing to undo / redo), full circular queue,
taken Tic-Tac-Toe cells.

## Tests

The data structures can be tested on their own, without Qt:

```
g++ -std=c++17 -Idatastructures tests/ds_tests.cpp -o ds_tests
./ds_tests
```

It runs 73 checks (empty list, duplicates, missing IDs, overflow / underflow, wrap-around of the
circular queue, deleting the first / last node, and so on) and ends with `73 passed, 0 failed`.

## Keyboard shortcuts

| Game | Keys |
|---|---|
| Ball Sort | `1`–`9` pick a tube · `Z` undo · `Y` redo · `R` restart · `N` new puzzle · `Esc` cancel |
| Neon Snake | Arrows / `WASD` steer · `Space` / `P` pause · `Enter` start |

---

## How to run in VS Code (instead of Qt Creator)

You still need Qt installed with a **MinGW** kit (Qt's normal installer, in `C:\Qt`).
Nothing has to be typed in by hand: `CMakeLists.txt` finds Qt and MinGW inside `C:\Qt` by itself.

1. In VS Code: *File → Open Folder…* → choose the `UU_Arcade` folder → *Yes, I trust the authors*.
2. Install the two extensions VS Code suggests: **CMake Tools** and **C/C++** (Microsoft).
3. If VS Code asks *"Select a kit"*, choose **[Unspecified]**.
4. Click **Build** in the bar at the very bottom of the window. Wait until the Output panel says *Build finished*.
5. Press **Shift + F5** (or click the small **▶** next to Build). The app opens with the splash screen.

After the first build you can also double-click `build\UU_Arcade.exe` to run it.

**If it fails:** take a screenshot of the Output panel and send it.
"Bad CMake executable" means CMake is not installed with Qt: open the Qt Maintenance Tool and tick
*Developer and Designer Tools → CMake*, then try again.
