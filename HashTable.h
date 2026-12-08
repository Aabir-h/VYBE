#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Song.h"

// Separate-chaining hash table: song ID -> Song*.
// Average search, insert and delete are O(1). Worst case is O(n).
// Songs are not owned by the table.
class HashTable {
    struct Node {
        int key;
        Song* song;
        Node* next;
    };

    Node** buckets;
    int cap;
    int count;

    int hash(int key) const {
        unsigned x = (unsigned)key;
        x = x * 2654435761u;
        return (int)(x % (unsigned)cap);
    }

    static int nextPrime(int n) {
        if (n < 3) return 3;
        if (n % 2 == 0) n++;
        while (true) {
            bool prime = true;
            for (int d = 3; d * d <= n; d += 2) {
                if (n % d == 0) {
                    prime = false;
                    break;
                }
            }
            if (prime) return n;
            n += 2;
        }
    }

    void rehash() {
        int nc = nextPrime(cap * 2 + 1);
        Node** fresh = new Node*[nc];
        for (int i = 0; i < nc; i++) fresh[i] = 0;
        for (int i = 0; i < cap; i++) {
            Node* p = buckets[i];
            while (p) {
                Node* nxt = p->next;
                int h = (int)(((unsigned)p->key * 2654435761u) % (unsigned)nc);
                p->next = fresh[h];
                fresh[h] = p;
                p = nxt;
            }
        }
        delete[] buckets;
        buckets = fresh;
        cap = nc;
    }

public:
    HashTable() {
        cap = 101;
        count = 0;
        buckets = new Node*[cap];
        for (int i = 0; i < cap; i++) buckets[i] = 0;
    }

    ~HashTable() {
        clear();
        delete[] buckets;
        buckets = 0;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void clear() {
        for (int i = 0; i < cap; i++) {
            Node* p = buckets[i];
            while (p) {
                Node* nxt = p->next;
                delete p;
                p = nxt;
            }
            buckets[i] = 0;
        }
        count = 0;
    }

    int size() const { return count; }

    int bucketCount() const { return cap; }

    int maxChain() const {
        int best = 0;
        for (int i = 0; i < cap; i++) {
            int len = 0;
            for (Node* p = buckets[i]; p; p = p->next) len++;
            if (len > best) best = len;
        }
        return best;
    }

    Song* find(int key) const {
        int h = hash(key);
        for (Node* p = buckets[h]; p; p = p->next) {
            if (p->key == key) return p->song;
        }
        return 0;
    }

    bool insert(int key, Song* song) {
        if (find(key)) return false;
        if ((count + 1) * 10 > cap * 7) rehash();
        int h = hash(key);
        Node* node = new Node;
        node->key = key;
        node->song = song;
        node->next = buckets[h];
        buckets[h] = node;
        count++;
        return true;
    }

    bool remove(int key) {
        int h = hash(key);
        Node* p = buckets[h];
        Node* prev = 0;
        while (p) {
            if (p->key == key) {
                if (prev) prev->next = p->next;
                else buckets[h] = p->next;
                delete p;
                count--;
                return true;
            }
            prev = p;
            p = p->next;
        }
        return false;
    }
};

#endif
