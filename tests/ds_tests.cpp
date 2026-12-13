// Console tests for every data structure of U&U Arcade (no Qt needed).
//
// Build and run from the project folder:
//     g++ -std=c++17 -Idatastructures tests/ds_tests.cpp -o ds_tests
//     ./ds_tests            (on Windows:  ds_tests.exe)

#include <iostream>
#include "PlayerList.h"
#include "TurnList.h"
#include "GameCarousel.h"
#include "TubeStack.h"
#include "MoveStack.h"
#include "MoveQueue.h"
#include "CircularQueue.h"
#include "Deque.h"
using namespace std;

int passed = 0, failed = 0;

void check(bool condition, string name) {
    if (condition) {
        passed++;
        cout << "  PASS  " << name << endl;
    } else {
        failed++;
        cout << "  FAIL  " << name << endl;
    }
}

void testPlayerList() {
    cout << "\nSingly linked list (PlayerList)" << endl;
    PlayerList list;
    check(list.isEmpty() && list.countNodes() == 0, "new list is empty");
    check(list.searchById(1) == NULL, "search in an empty list returns NULL");
    check(!list.deleteById(1), "delete from an empty list is refused");

    check(list.insertAtEnd(1, "Ayesha", "pw1"), "insert into empty list (becomes head)");
    check(list.insertAtEnd(2, "Hamza", "pw2"), "insert at end");
    check(list.insertAtEnd(3, "Fatima", "pw3"), "insert a third node");
    check(!list.insertAtEnd(2, "Other", "x"), "duplicate ID is rejected");
    check(list.countNodes() == 3, "count is 3 after one rejected duplicate");

    PlayerNode *found = list.searchById(3);
    check(found != NULL && found->name == "Fatima", "search by ID finds the last node");
    check(list.searchById(99) == NULL, "search for a missing ID returns NULL");

    PlayerNode *results[10];
    check(list.searchByName("AY", results, 10) == 1, "search by name ignores case, partial text");
    check(list.searchByName("zzz", results, 10) == 0, "search by name with no match returns 0");

    check(list.login(1, "pw1") != NULL, "login with the right password");
    check(list.login(1, "bad") == NULL, "login with a wrong password fails");
    check(list.login(77, "pw1") == NULL, "login with an unknown ID fails");

    check(list.update(2, "Hamza Ali", "") && list.searchById(2)->password == "pw2",
          "update changes the name and keeps the old password");
    check(list.update(2, "Hamza Ali", "newpw") && list.searchById(2)->password == "newpw",
          "update can change the password too");
    check(!list.update(99, "Nobody", "x"), "update of a missing ID is refused");

    check(list.deleteById(2) && list.countNodes() == 2, "delete a middle node");
    check(list.deleteById(1) && list.getHead()->id == 3, "delete the head, head moves on");
    check(list.deleteById(3) && list.isEmpty(), "delete the last remaining node");
    check(!list.deleteById(3), "delete of a missing ID is refused");

    list.insertAtEnd(10, "A", "p");
    list.insertAtEnd(11, "B", "p");
    list.clearAll();
    check(list.isEmpty(), "clearAll removes every node");
}

void testTurnList() {
    cout << "\nCircular linked list (TurnList)" << endl;
    TurnList turns;
    check(turns.isEmpty() && turns.countNodes() == 0, "new ring is empty");
    check(turns.addPlayer('X', "Ubaid", 1), "add X (node points to itself)");
    check(turns.addPlayer('O', "Umair", 2), "add O (O->next = X)");
    check(!turns.addPlayer('X', "Dup", 3), "duplicate symbol is rejected");
    check(turns.countNodes() == 2, "ring has 2 nodes");
    check(turns.getCurrent()->symbol == 'X', "X starts");
    turns.nextTurn();
    check(turns.getCurrent()->symbol == 'O', "next turn is O");
    turns.nextTurn();
    check(turns.getCurrent()->symbol == 'X', "after O the ring wraps back to X");
    turns.previousTurn();
    check(turns.getCurrent()->symbol == 'O', "previous turn goes back to O");
    turns.rotateStart();
    check(turns.getHead()->symbol == 'O' && turns.getCurrent()->symbol == 'O', "rotateStart makes O the first player");
    check(turns.updatePlayer('O', "Computer", 0) && turns.searchBySymbol('O')->playerName == "Computer",
          "update a player");
    check(turns.searchBySymbol('Z') == NULL, "search for a missing symbol returns NULL");
    check(turns.removePlayer('O') && turns.countNodes() == 1, "remove one node from the ring");
    check(turns.removePlayer('X') && turns.isEmpty(), "remove the only node");
    check(!turns.removePlayer('X'), "remove from an empty ring is refused");
}

void testCarousel() {
    cout << "\nCircular linked list (GameCarousel)" << endl;
    GameCarousel c;
    c.addGame("Ball Sort", "", "", 1);
    c.addGame("Tic-Tac-Toe", "", "", 2);
    c.addGame("Neon Snake", "", "", 3);
    check(c.countNodes() == 3 && c.currentPosition() == 1, "3 games, starts at position 1");
    c.next(); c.next(); c.next();
    check(c.getCurrent()->title == "Ball Sort", "three next() calls wrap to the first game");
    c.previous();
    check(c.getCurrent()->title == "Neon Snake", "previous() from the first goes to the last");
}

void testTubeStack() {
    cout << "\nArray stack (TubeStack)" << endl;
    TubeStack tube(4);
    check(tube.isEmpty() && tube.peek() == -1, "new tube is empty");
    check(tube.pop() == -1, "pop on an empty tube is an underflow");
    tube.push(2); tube.push(2); tube.push(2);
    check(tube.size() == 3 && tube.peek() == 2, "three pushes, peek shows the top");
    check(!tube.isSolved(), "a part-filled tube is not solved");
    check(tube.push(2) && tube.isFull() && tube.isSolved(), "full tube of one colour is solved");
    check(!tube.push(5), "push on a full tube is an overflow");
    check(tube.pop() == 2 && tube.size() == 3, "pop returns the top and shrinks the tube");
    tube.clear();
    tube.push(1); tube.push(2); tube.push(1); tube.push(1);
    check(tube.isFull() && !tube.isSolved(), "full tube with mixed colours is not solved");
}

void testMoveStack() {
    cout << "\nLinked-list stack (MoveStack)" << endl;
    MoveStack s;
    int a = 0, b = 0;
    check(!s.pop(a, b), "pop on an empty stack is an underflow");
    s.push(1, 2);
    s.push(3, 4);
    check(s.size() == 2, "two moves pushed");
    check(s.pop(a, b) && a == 3 && b == 4, "last move comes out first (LIFO)");
    check(s.pop(a, b) && a == 1 && b == 2 && s.isEmpty(), "then the earlier move");
}

void testMoveQueue() {
    cout << "\nLinked-list queue (MoveQueue)" << endl;
    MoveQueue q;
    check(q.dequeue() == -1 && q.peekFront() == -1, "dequeue and peek on an empty queue");
    for (int i = 1; i <= 4; i++) q.enqueue(i * 10);
    check(q.size() == 4 && q.peekFront() == 10, "four values enqueued, front is the first one");
    check(q.dequeue() == 10 && q.dequeue() == 20, "values come out in the order they went in (FIFO)");
    check(q.removeLast() == 40 && q.size() == 1, "removeLast takes the newest value");
    check(q.dequeue() == 30 && q.isEmpty(), "the queue can be emptied completely");
    q.enqueue(5);
    check(q.removeLast() == 5 && q.isEmpty(), "removeLast on a one-item queue");
}

void testCircularQueue() {
    cout << "\nCircular queue (CircularQueue, size 4)" << endl;
    CircularQueue q(4);
    check(q.IsEmpty() && q.Dequeue() == -1, "new queue is empty, dequeue is an underflow");
    q.Enqueue(1); q.Enqueue(2); q.Enqueue(3); q.Enqueue(4);
    check(q.IsFull() && q.count() == 4, "four items fill the queue");
    check(!q.Enqueue(5), "fifth item is refused");
    check(q.Dequeue() == 1 && q.Dequeue() == 2, "FIFO order");
    check(q.Enqueue(6) && q.Enqueue(7), "space is reused after dequeue");
    check(q.getRear() == 1 && q.count() == 4, "rear wrapped around to index 1");
    check(q.Dequeue() == 3 && q.Dequeue() == 4 && q.Dequeue() == 6 && q.Dequeue() == 7 && q.IsEmpty(),
          "items come out in order across the wrap");
}

void testDeque() {
    cout << "\nDoubly linked list (Deque)" << endl;
    Deque d;
    check(d.isEmpty() && !d.deleteFront() && !d.deleteRear(), "delete from an empty deque is refused");
    d.insertFront(0, 1);                       // (0,1)
    d.insertFront(0, 2);                       // (0,2) (0,1)
    d.insertRear(0, 0);                        // (0,2) (0,1) (0,0)
    check(d.size() == 3 && d.getFront()->col == 2 && d.getRear()->col == 0, "front and rear are right");
    check(d.getFront()->next->prev == d.getFront(), "prev and next point at each other");
    check(d.contains(0, 1) && !d.contains(5, 5), "contains finds a cell");
    check(d.deleteRear() && d.getRear()->col == 1 && d.size() == 2, "delete rear (the tail)");
    check(d.deleteFront() && d.getFront()->col == 1 && d.size() == 1, "delete front");
    check(d.deleteRear() && d.isEmpty() && d.getFront() == NULL && d.getRear() == NULL,
          "deleting the last node empties both ends");
}

int main() {
    cout << "U&U Arcade - data structure tests" << endl;
    testPlayerList();
    testTurnList();
    testCarousel();
    testTubeStack();
    testMoveStack();
    testMoveQueue();
    testCircularQueue();
    testDeque();
    cout << "\n" << passed << " passed, " << failed << " failed" << endl;
    return failed == 0 ? 0 : 1;
}
