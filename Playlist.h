#ifndef PLAYLIST_H
#define PLAYLIST_H

#include "DynArray.h"
#include "Song.h"
#include "StringUtil.h"

// Circular doubly linked list. next and previous both wrap around.
// Repeat decides whether playback stops at the ends or wraps.
class Playlist {
    struct Node {
        Song* song;
        Node* next;
        Node* prev;
    };

    std::string name;
    Node* head;
    Node* current;
    int count;
    bool repeat;

    void mergeSort(Song** a, int left, int right, Song** tmp) {
        if (right - left <= 1) return;
        int mid = left + (right - left) / 2;
        mergeSort(a, left, mid, tmp);
        mergeSort(a, mid, right, tmp);
        int i = left;
        int j = mid;
        int k = left;
        while (i < mid && j < right) {
            if (cmpSong(a[i], a[j]) <= 0) tmp[k++] = a[i++];
            else tmp[k++] = a[j++];
        }
        while (i < mid) tmp[k++] = a[i++];
        while (j < right) tmp[k++] = a[j++];
        for (int t = left; t < right; t++) a[t] = tmp[t];
    }

public:
    explicit Playlist(const std::string& playlistName)
        : name(playlistName), head(0), current(0), count(0), repeat(true) {}

    ~Playlist() { clear(); }

    Playlist(const Playlist&) = delete;
    Playlist& operator=(const Playlist&) = delete;

    const std::string& getName() const { return name; }

    int size() const { return count; }

    bool getRepeat() const { return repeat; }

    void setRepeat(bool value) { repeat = value; }

    Song* currentSong() const { return current ? current->song : 0; }

    void clear() {
        if (!head) {
            count = 0;
            current = 0;
            return;
        }
        head->prev->next = 0;
        while (head) {
            Node* nxt = head->next;
            delete head;
            head = nxt;
        }
        count = 0;
        current = 0;
    }

    bool contains(int songId) const {
        if (!head) return false;
        Node* p = head;
        do {
            if (p->song->id == songId) return true;
            p = p->next;
        } while (p != head);
        return false;
    }

    bool containsSong(const Song* song) const {
        return song && contains(song->id);
    }

    void addEnd(Song* song) {
        Node* node = new Node;
        node->song = song;
        if (!head) {
            head = node;
            node->next = node;
            node->prev = node;
            current = node;
        } else {
            Node* tail = head->prev;
            tail->next = node;
            node->prev = tail;
            node->next = head;
            head->prev = node;
        }
        count++;
    }

    bool removeId(int songId) {
        if (!head) return false;
        Node* p = head;
        do {
            if (p->song->id == songId) {
                if (count == 1) {
                    delete p;
                    head = 0;
                    current = 0;
                    count = 0;
                    return true;
                }
                p->prev->next = p->next;
                p->next->prev = p->prev;
                if (head == p) head = p->next;
                if (current == p) current = p->next;
                delete p;
                count--;
                return true;
            }
            p = p->next;
        } while (p != head);
        return false;
    }

    bool setCurrentById(int songId) {
        if (!head) return false;
        Node* p = head;
        do {
            if (p->song->id == songId) {
                current = p;
                return true;
            }
            p = p->next;
        } while (p != head);
        return false;
    }

    bool atHead() const { return current && current == head; }

    bool atTail() const { return current && current->next == head; }

    // Move to the next node. Returns null when repeat is off and this is the tail.
    Song* advance(bool repeatOn) {
        if (!current) return 0;
        if (!repeatOn && current->next == head) return 0;
        current = current->next;
        return current->song;
    }

    Song* retreat(bool repeatOn) {
        if (!current) return 0;
        if (!repeatOn && current == head) return 0;
        current = current->prev;
        return current->song;
    }

    void collect(DynArray<Song*>& out) const {
        if (!head) return;
        Node* p = head;
        do {
            out.push(p->song);
            p = p->next;
        } while (p != head);
    }

    void collectIds(DynArray<int>& out) const {
        if (!head) return;
        Node* p = head;
        do {
            out.push(p->song->id);
            p = p->next;
        } while (p != head);
    }

    bool isSorted() const {
        if (!head || head->next == head) return true;
        Node* p = head;
        do {
            Node* nxt = p->next;
            if (nxt == head) break;
            if (cmpSong(p->song, nxt->song) > 0) return false;
            p = nxt;
        } while (p != head);
        return true;
    }

    // Merge sort on the song pointers, then relink. O(n log n).
    void sortByTitle() {
        if (count <= 1) return;
        int n = count;
        Song** a = new Song*[n];
        Song** tmp = new Song*[n];
        int filled = 0;
        Node* p = head;
        do {
            a[filled++] = p->song;
            p = p->next;
        } while (p != head);
        mergeSort(a, 0, n, tmp);
        clear();
        for (int i = 0; i < n; i++) addEnd(a[i]);
        delete[] a;
        delete[] tmp;
    }

    bool linksOk() const {
        if (!head) return count == 0 && current == 0;
        int seen = 0;
        Node* p = head;
        do {
            if (!p->next || !p->prev) return false;
            if (p->next->prev != p || p->prev->next != p) return false;
            seen++;
            if (seen > count) return false;
            p = p->next;
        } while (p != head);
        return seen == count;
    }
};

#endif
