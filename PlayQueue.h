#ifndef PLAYQUEUE_H
#define PLAYQUEUE_H

#include "DynArray.h"
#include "Song.h"

// Linked FIFO queue. The first song queued with "play next" is played first.
// Enqueue and dequeue are O(1). Songs are not owned here.
class PlayQueue {
    struct Node {
        Song* song;
        Node* next;
    };

    Node* front;
    Node* rear;
    int count;

public:
    PlayQueue() : front(0), rear(0), count(0) {}

    ~PlayQueue() { clear(); }

    PlayQueue(const PlayQueue&) = delete;
    PlayQueue& operator=(const PlayQueue&) = delete;

    void clear() {
        while (front) {
            Node* nxt = front->next;
            delete front;
            front = nxt;
        }
        rear = 0;
        count = 0;
    }

    bool empty() const { return front == 0; }

    int size() const { return count; }

    void enqueue(Song* song) {
        if (!song) return;
        Node* node = new Node;
        node->song = song;
        node->next = 0;
        if (!rear) front = rear = node;
        else {
            rear->next = node;
            rear = node;
        }
        count++;
    }

    Song* dequeue() {
        if (!front) return 0;
        Node* node = front;
        Song* song = node->song;
        front = front->next;
        if (!front) rear = 0;
        delete node;
        count--;
        return song;
    }

    void removeSong(Song* song) {
        Node* p = front;
        Node* prev = 0;
        while (p) {
            if (p->song == song) {
                Node* dead = p;
                p = p->next;
                if (prev) prev->next = p;
                else front = p;
                if (dead == rear) rear = prev;
                delete dead;
                count--;
            } else {
                prev = p;
                p = p->next;
            }
        }
    }

    void collect(DynArray<Song*>& out) const {
        for (Node* p = front; p; p = p->next) out.push(p->song);
    }
};

#endif
