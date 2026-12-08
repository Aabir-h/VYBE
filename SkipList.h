#ifndef SKIPLIST_H
#define SKIPLIST_H

#include "DynArray.h"
#include "Song.h"
#include "StringUtil.h"
#include <cstdlib>

// Skip list index of songs ordered by title, then ID.
// Average search and insert are O(log n). Worst case is O(n).
// Level-0 links form a sorted list, so prefix search walks only the matches.
class SkipList {
    static const int MAXL = 16;

    struct Node {
        std::string title;
        int id;
        Song* song;
        Node* fwd[MAXL];

        Node(Song* s) {
            if (s) {
                title = s->title;
                id = s->id;
                song = s;
            } else {
                id = -1;
                song = 0;
            }
            for (int i = 0; i < MAXL; i++) fwd[i] = 0;
        }
    };

    Node* head;
    int level;
    int count;

    int randomLevel() const {
        int lvl = 1;
        while (lvl < MAXL && (std::rand() & 1) == 0) lvl++;
        return lvl;
    }

    // Negative when the node belongs before (title, id).
    int cmpNode(const Node* node, const std::string& title, int id) const {
        int c = cmpStr(node->title, title);
        if (c != 0) return c;
        if (node->id < id) return -1;
        if (node->id > id) return 1;
        return 0;
    }

public:
    SkipList() {
        head = new Node(0);
        level = 1;
        count = 0;
    }

    ~SkipList() {
        Node* p = head;
        while (p) {
            Node* nxt = p->fwd[0];
            delete p;
            p = nxt;
        }
        head = 0;
    }

    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    void clear() {
        Node* p = head ? head->fwd[0] : 0;
        while (p) {
            Node* nxt = p->fwd[0];
            delete p;
            p = nxt;
        }
        if (head) {
            for (int i = 0; i < MAXL; i++) head->fwd[i] = 0;
        }
        level = 1;
        count = 0;
    }

    int size() const { return count; }

    bool insert(Song* song) {
        if (!song) return false;
        Node* update[MAXL];
        Node* x = head;
        for (int i = level - 1; i >= 0; i--) {
            while (x->fwd[i] && cmpNode(x->fwd[i], song->title, song->id) < 0)
                x = x->fwd[i];
            update[i] = x;
        }
        Node* nxt = update[0]->fwd[0];
        if (nxt && nxt->id == song->id) return false;

        int lvl = randomLevel();
        if (lvl > level) {
            for (int i = level; i < lvl; i++) update[i] = head;
            level = lvl;
        }
        Node* node = new Node(song);
        for (int i = 0; i < lvl; i++) {
            node->fwd[i] = update[i]->fwd[i];
            update[i]->fwd[i] = node;
        }
        count++;
        return true;
    }

    bool remove(const std::string& title, int id) {
        Node* update[MAXL];
        Node* x = head;
        for (int i = level - 1; i >= 0; i--) {
            while (x->fwd[i] && cmpNode(x->fwd[i], title, id) < 0)
                x = x->fwd[i];
            update[i] = x;
        }
        x = x->fwd[0];
        if (!x || x->id != id) return false;
        for (int i = 0; i < level; i++) {
            if (update[i]->fwd[i] != x) break;
            update[i]->fwd[i] = x->fwd[i];
        }
        delete x;
        while (level > 1 && head->fwd[level - 1] == 0) level--;
        count--;
        return true;
    }

    void searchExact(const std::string& title, DynArray<Song*>& out) const {
        Node* x = head;
        for (int i = level - 1; i >= 0; i--) {
            while (x->fwd[i] && cmpStr(x->fwd[i]->title, title) < 0)
                x = x->fwd[i];
        }
        x = x->fwd[0];
        while (x && cmpStr(x->title, title) == 0) {
            out.push(x->song);
            x = x->fwd[0];
        }
    }

    void searchPrefix(const std::string& prefix, DynArray<Song*>& out) const {
        Node* x = head;
        for (int i = level - 1; i >= 0; i--) {
            while (x->fwd[i] && cmpStr(x->fwd[i]->title, prefix) < 0)
                x = x->fwd[i];
        }
        x = x->fwd[0];
        while (x && startsWith(x->title, prefix)) {
            out.push(x->song);
            x = x->fwd[0];
        }
    }

    void collect(DynArray<Song*>& out) const {
        Node* x = head->fwd[0];
        while (x) {
            out.push(x->song);
            x = x->fwd[0];
        }
    }
};

#endif
