#ifndef MINHEAP_H
#define MINHEAP_H

#include "Song.h"

// Binary min-heap written with a raw array.
// push and pop are O(log n). peek is O(1).
// key is the priority. tie breaks equal keys. aux carries an integer payload
// (artist-group index during smart shuffle). song may be null.
class MinHeap {
    struct Node {
        long long key;
        int tie;
        Song* song;
        int aux;
        Node() : key(0), tie(0), song(0), aux(0) {}
    };

    Node* a;
    int n;
    int cap;

    static bool before(const Node& x, const Node& y) {
        if (x.key != y.key) return x.key < y.key;
        return x.tie < y.tie;
    }

    void ensure(int need) {
        if (cap >= need) return;
        int nc = (cap == 0) ? 16 : cap;
        while (nc < need) nc *= 2;
        Node* fresh = new Node[nc];
        for (int i = 0; i < n; i++) fresh[i] = a[i];
        delete[] a;
        a = fresh;
        cap = nc;
    }

    void swapAt(int i, int j) {
        Node tmp = a[i];
        a[i] = a[j];
        a[j] = tmp;
    }

public:
    MinHeap() : a(0), n(0), cap(0) {}

    ~MinHeap() { delete[] a; }

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    void clear() { n = 0; }

    bool empty() const { return n == 0; }

    int size() const { return n; }

    void push(long long key, int tie, Song* song, int aux) {
        ensure(n + 1);
        int i = n;
        n++;
        a[i].key = key;
        a[i].tie = tie;
        a[i].song = song;
        a[i].aux = aux;
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!before(a[i], a[parent])) break;
            swapAt(i, parent);
            i = parent;
        }
    }

    bool peek(long long& key, Song*& song) const {
        if (n == 0) return false;
        key = a[0].key;
        song = a[0].song;
        return true;
    }

    bool pop(long long& key, int& tie, Song*& song, int& aux) {
        if (n == 0) return false;
        key = a[0].key;
        tie = a[0].tie;
        song = a[0].song;
        aux = a[0].aux;
        n--;
        if (n > 0) {
            a[0] = a[n];
            int i = 0;
            while (true) {
                int left = i * 2 + 1;
                int right = left + 1;
                int best = i;
                if (left < n && before(a[left], a[best])) best = left;
                if (right < n && before(a[right], a[best])) best = right;
                if (best == i) break;
                swapAt(i, best);
                i = best;
            }
        }
        return true;
    }
};

#endif
