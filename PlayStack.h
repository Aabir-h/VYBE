#ifndef PLAYSTACK_H
#define PLAYSTACK_H

#include "DynArray.h"
#include "Song.h"

// Linked LIFO stack of recently played songs. Capacity is 50.
// The oldest entry (the bottom) is dropped when the limit is passed.
// Push and pop are O(1) except the rare O(50) trim.
class PlayStack {
    struct Node {
        Song* song;
        Node* next;
    };

    Node* head;
    int count;
    static const int LIMIT = 50;

    void dropBottom() {
        if (!head || !head->next) return;
        Node* p = head;
        while (p->next->next) p = p->next;
        delete p->next;
        p->next = 0;
        count--;
    }

public:
    PlayStack() : head(0), count(0) {}

    ~PlayStack() { clear(); }

    PlayStack(const PlayStack&) = delete;
    PlayStack& operator=(const PlayStack&) = delete;

    void clear() {
        while (head) {
            Node* nxt = head->next;
            delete head;
            head = nxt;
        }
        count = 0;
    }

    bool empty() const { return head == 0; }

    int size() const { return count; }

    void push(Song* song) {
        if (!song) return;
        Node* node = new Node;
        node->song = song;
        node->next = head;
        head = node;
        count++;
        if (count > LIMIT) dropBottom();
    }

    Song* pop() {
        if (!head) return 0;
        Node* node = head;
        Song* song = node->song;
        head = head->next;
        delete node;
        count--;
        return song;
    }

    Song* top() const { return head ? head->song : 0; }

    void removeSong(Song* song) {
        Node* p = head;
        Node* prev = 0;
        while (p) {
            if (p->song == song) {
                Node* dead = p;
                p = p->next;
                if (prev) prev->next = p;
                else head = p;
                delete dead;
                count--;
            } else {
                prev = p;
                p = p->next;
            }
        }
    }

    // Top of the stack is written first.
    void collect(DynArray<Song*>& out) const {
        for (Node* p = head; p; p = p->next) out.push(p->song);
    }
};

#endif
