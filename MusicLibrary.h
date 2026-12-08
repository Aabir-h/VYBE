#ifndef MUSICLIBRARY_H
#define MUSICLIBRARY_H

#include "DynArray.h"
#include "HashTable.h"
#include "MinHeap.h"
#include "PlayQueue.h"
#include "PlayStack.h"
#include "Playlist.h"
#include "SkipList.h"
#include "Song.h"
#include <string>

// Owns the song records and connects the six structures:
// hash table (ID), skip list (title), circular playlists,
// play-next queue, recently-played stack, and min-heap.
class MusicLibrary {
    struct SongNode {
        Song* song;
        SongNode* next;
    };

    struct PlLink {
        Playlist* playlist;
        PlLink* next;
    };

    SongNode* songHead;
    int songs;
    int nextId;
    long long seq;
    HashTable byId;
    SkipList byTitle;
    PlayQueue playNext;
    PlayStack recent;
    PlLink* plHead;
    int playlists;
    Song* nowPlaying;
    Playlist* active;
    bool shuffleOn;
    DynArray<Song*> shuffleOrder;
    int shufflePos;
    mutable std::string lastError;

    void startSong(Song* song);
    void freePlaylists();
    void freeSongs();
    void removeFromShuffle(Song* song);
    int countAdjacent(const DynArray<Song*>& order) const;
    // Fills shuffleOrder. Returns back-to-back artist clashes, or -1 if the playlist is empty.
    int buildShuffleOrder(Playlist* pl);

public:
    MusicLibrary();
    ~MusicLibrary();

    MusicLibrary(const MusicLibrary&) = delete;
    MusicLibrary& operator=(const MusicLibrary&) = delete;

    const std::string& error() const { return lastError; }

    int songCount() const { return songs; }
    int playlistCount() const { return playlists; }
    int hashCount() const { return byId.size(); }
    int skipCount() const { return byTitle.size(); }
    int hashBuckets() const { return byId.bucketCount(); }
    int hashMaxChain() const { return byId.maxChain(); }
    long long totalDuration() const;
    Song* current() const { return nowPlaying; }
    Playlist* activePlaylist() const { return active; }
    bool shuffleActive() const { return shuffleOn; }
    int shufflePosition() const { return shufflePos; }
    int shuffleLength() const { return shuffleOrder.size(); }

    void clearAll();
    bool addSong(Song* song);
    bool removeSong(int id);
    Song* findById(int id) const { return byId.find(id); }

    void searchTitle(const std::string& title, DynArray<Song*>& out) const;
    void searchPrefix(const std::string& prefix, DynArray<Song*>& out) const;
    void searchArtist(const std::string& artist, DynArray<Song*>& out) const;
    void allByTitle(DynArray<Song*>& out) const;
    void allInOrder(DynArray<Song*>& out) const;

    int generate(int n, unsigned seed);
    bool save(const std::string& path) const;
    bool load(const std::string& path);

    bool createPlaylist(const std::string& name);
    bool deletePlaylist(const std::string& name);
    Playlist* findPlaylist(const std::string& name) const;
    void listPlaylists(DynArray<Playlist*>& out) const;
    bool addToPlaylist(const std::string& name, int songId);
    bool addRangeToPlaylist(const std::string& name, int fromId, int toId, int& added);
    bool removeFromPlaylist(const std::string& name, int songId);
    bool sortPlaylist(const std::string& name);
    bool mergePlaylists(const std::string& a, const std::string& b, const std::string& outName);

    bool playSong(int id);
    bool playPlaylist(const std::string& name);
    bool nextTrack();
    bool prevTrack();
    bool toggleRepeat();
    bool repeating() const;
    bool enqueueNext(int id);
    bool historyBack();
    void history(DynArray<Song*>& out) const { recent.collect(out); }
    void upcoming(DynArray<Song*>& out) const { playNext.collect(out); }
    int historySize() const { return recent.size(); }
    int queueSize() const { return playNext.size(); }

    bool smartShuffle(const std::string& playlistName);
    void topPlayed(DynArray<Song*>& out, int k);
};

#endif
