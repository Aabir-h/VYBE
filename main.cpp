#include "MusicLibrary.h"
#include "StringUtil.h"
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>

namespace {

MusicLibrary lib;

void line() {
    std::cout << "------------------------------------------------------------\n";
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string text;
    if (!std::getline(std::cin, text)) return "";
    trim(text);
    return text;
}

bool readInt(const std::string& prompt, int& out) {
    std::string text = readLine(prompt);
    if (!parseInt(text, out)) {
        std::cout << "Enter a whole number.\n";
        return false;
    }
    return true;
}

void showSong(const Song* song) {
    if (!song) {
        std::cout << "(none)\n";
        return;
    }
    std::cout << song->id << "  " << song->title << "  |  " << song->artist
              << "  |  " << song->album << "  |  " << song->genre
              << "  |  " << song->year << "  |  " << formatTime(song->durationSec)
              << "  |  plays " << song->playCount << "  |  rating " << song->rating
              << "\n";
}

void showList(DynArray<Song*>& songs, int from, int count) {
    if (songs.size() == 0) {
        std::cout << "No songs.\n";
        return;
    }
    if (from < 0) from = 0;
    int end = from + count;
    if (end > songs.size()) end = songs.size();
    for (int i = from; i < end; i++) {
        std::cout << (i + 1) << ". ";
        showSong(songs[i]);
    }
    std::cout << "Showing " << (from + 1) << "-" << end << " of " << songs.size() << "\n";
}

void printNow() {
    std::cout << "Songs: " << lib.songCount()
              << "   Playlists: " << lib.playlistCount()
              << "   Hash chains max: " << lib.hashMaxChain() << "\n";
    std::cout << "Now playing: ";
    if (!lib.current()) std::cout << "stopped\n";
    else showSong(lib.current());
    if (lib.activePlaylist()) {
        std::cout << "Playlist: " << lib.activePlaylist()->getName()
                  << (lib.activePlaylist()->getRepeat() ? "   repeat on" : "   repeat off");
        if (lib.shuffleActive())
            std::cout << "   smart shuffle " << (lib.shufflePosition() + 1)
                      << "/" << lib.shuffleLength();
        std::cout << "\n";
    }
    std::cout << "Play next queue: " << lib.queueSize()
              << "   Recently played: " << lib.historySize() << "\n";
}

void addSongMenu() {
    Song* song = new Song;
    song->title = readLine("Title: ");
    song->artist = readLine("Artist: ");
    song->album = readLine("Album: ");
    song->genre = readLine("Genre: ");
    if (!readInt("Year: ", song->year)) {
        delete song;
        return;
    }
    if (!readInt("Duration in seconds: ", song->durationSec)) {
        delete song;
        return;
    }
    if (!readInt("Rating 0-5: ", song->rating)) {
        delete song;
        return;
    }
    std::string idText = readLine("ID (leave empty for automatic): ");
    if (!idText.empty() && !parseInt(idText, song->id)) {
        std::cout << "ID was not a number.\n";
        delete song;
        return;
    }
    if (!lib.addSong(song)) {
        std::cout << lib.error() << "\n";
        delete song;
        return;
    }
    std::cout << "Added song " << song->id << ".\n";
}

void showHits(DynArray<Song*>& hits) {
    int shown = hits.size() < 30 ? hits.size() : 30;
    showList(hits, 0, shown);
    if (hits.size() > 30) std::cout << "(first 30 shown)\n";
}

void showHistory() {
    DynArray<Song*> h;
    lib.history(h);
    if (!lib.current() && h.size() == 0) {
        std::cout << "No songs have been played yet.\n";
        return;
    }
    if (lib.current()) {
        std::cout << "Now playing: ";
        showSong(lib.current());
    }
    if (h.size() == 0) {
        std::cout << "No earlier songs in recently played.\n";
        return;
    }
    std::cout << "Recently played (newest first):\n";
    for (int i = 0; i < h.size(); i++) {
        std::cout << (i + 1) << ". ";
        showSong(h[i]);
    }
}

void showQueue() {
    DynArray<Song*> q;
    lib.upcoming(q);
    if (q.size() == 0) {
        std::cout << "Play-next queue is empty.\n";
        return;
    }
    std::cout << "Play-next queue (first song plays next):\n";
    for (int i = 0; i < q.size(); i++) {
        std::cout << (i + 1) << ". ";
        showSong(q[i]);
    }
}

void browseLibrary() {
    DynArray<Song*> all;
    lib.allByTitle(all);
    int page = 0;
    while (true) {
        line();
        std::cout << "Library in title order (skip list)\n";
        showList(all, page * 15, 15);
        if (all.size() <= 15) return;
        std::string cmd = readLine("[n]ext [p]revious [q]uit: ");
        if (cmd == "n" || cmd == "N") {
            if ((page + 1) * 15 < all.size()) page++;
        } else if (cmd == "p" || cmd == "P") {
            if (page > 0) page--;
        } else return;
    }
}

void printPlaylistNames() {
    DynArray<Playlist*> lists;
    lib.listPlaylists(lists);
    if (lists.size() == 0) {
        std::cout << "No playlists yet.\n";
        return;
    }
    std::cout << "Playlists:";
    for (int i = 0; i < lists.size(); i++) {
        std::cout << "  " << lists[i]->getName() << " (" << lists[i]->size() << ")";
    }
    std::cout << "\n";
}

void viewPlaylist() {
    printPlaylistNames();
    std::string name = readLine("Playlist name: ");
    Playlist* pl = lib.findPlaylist(name);
    if (!pl) {
        std::cout << "Playlist not found.\n";
        return;
    }
    DynArray<Song*> tracks;
    pl->collect(tracks);
    std::cout << pl->getName() << "  " << pl->size() << " songs"
              << (pl->getRepeat() ? "  repeat on" : "  repeat off")
              << (pl->isSorted() ? "  sorted by title" : "") << "\n";
    Song* cur = pl->currentSong();
    for (int i = 0; i < tracks.size(); i++) {
        if (cur && tracks[i]->id == cur->id) std::cout << "> ";
        else std::cout << "  ";
        showSong(tracks[i]);
    }
    if (tracks.size() == 0) std::cout << "(empty)\n";
}

void reportPlay(bool ok) {
    if (!ok) {
        std::cout << lib.error() << "\n";
        return;
    }
    std::cout << "Now playing: ";
    showSong(lib.current());
}

void topMenu() {
    DynArray<Song*> top;
    lib.topPlayed(top, 10);
    std::cout << "Top played (min-heap of size 10)\n";
    for (int i = 0; i < top.size(); i++) {
        std::cout << (i + 1) << ". ";
        showSong(top[i]);
    }
}

int failures = 0;

void expect(bool ok, const char* name) {
    if (ok) std::cout << "PASS  " << name << "\n";
    else {
        std::cout << "FAIL  " << name << "\n";
        failures++;
    }
}

int adjacentArtists(DynArray<Song*>& order) {
    int bad = 0;
    for (int i = 1; i < order.size(); i++) {
        if (eqStr(order[i]->artist, order[i - 1]->artist)) bad++;
    }
    return bad;
}

int selfTest() {
    failures = 0;
    std::cout << "Self-test\n";
    int made = lib.generate(1200, 20261021u);
    expect(made == 1200, "generate 1200 songs");
    expect(lib.hashCount() == 1200 && lib.skipCount() == 1200, "hash and skip list indexed");

    bool allFound = true;
    for (int id = 1; id <= 1200; id++) {
        if (!lib.findById(id)) allFound = false;
    }
    expect(allFound, "hash lookup of every ID");

    DynArray<Song*> prefixed;
    lib.searchPrefix("Love Song", prefixed);
    expect(prefixed.size() > 10, "skip list prefix search");

    DynArray<Song*> exact;
    lib.searchTitle("Love Song 1", exact);
    expect(exact.size() == 1 && exact[0]->id == 1, "skip list exact title");

    expect(lib.createPlaylist("Road"), "create playlist");
    expect(lib.addToPlaylist("Road", 1), "add first song");
    expect(lib.addToPlaylist("Road", 2), "add second song");
    expect(lib.addToPlaylist("Road", 3), "add third song");
    expect(!lib.addToPlaylist("Road", 3), "reject duplicate in playlist");
    expect(!lib.addToPlaylist("Road", 99999), "reject missing song");
    Playlist* road = lib.findPlaylist("Road");
    expect(road && road->linksOk() && road->size() == 3, "circular links of 3");

    expect(lib.playPlaylist("Road"), "play playlist");
    expect(lib.current() && lib.current()->id == 1, "starts at first song");
    road->setRepeat(false);
    expect(lib.nextTrack() && lib.current()->id == 2, "next moves forward");
    expect(lib.nextTrack() && lib.current()->id == 3, "next reaches tail");
    expect(!lib.nextTrack(), "next stops at tail when repeat is off");
    road->setRepeat(true);
    expect(lib.nextTrack() && lib.current()->id == 1, "repeat wraps to head");
    expect(lib.prevTrack() && lib.current()->id == 3, "previous wraps to tail");

    expect(lib.enqueueNext(10), "enqueue play next");
    expect(lib.enqueueNext(11), "enqueue second");
    expect(lib.nextTrack() && lib.current()->id == 10, "queue plays before playlist");
    expect(lib.nextTrack() && lib.current()->id == 11, "queue is FIFO");

    int playsBefore = lib.findById(4)->playCount;
    expect(lib.playSong(4), "play by ID");
    expect(lib.findById(4)->playCount == playsBefore + 1, "play count increases");
    expect(lib.historySize() >= 1, "recent stack received a song");
    expect(lib.historyBack(), "history pop plays previous");

    for (int i = 0; i < 60; i++) lib.playSong((i % 20) + 1);
    expect(lib.historySize() == 50, "recent stack caps at 50");

    expect(lib.removeSong(2), "delete song");
    expect(lib.findById(2) == 0, "deleted ID is gone from hash");
    expect(lib.skipCount() == 1199 && lib.songCount() == 1199, "delete updates skip list");
    expect(!road->contains(2), "delete removes the song from playlists");

    Song* manual = new Song;
    manual->title = "Alpha";
    manual->artist = "Tester";
    manual->album = "Lab";
    manual->genre = "Pop";
    manual->year = 2020;
    manual->durationSec = 180;
    manual->rating = 4;
    manual->id = 1;
    expect(!lib.addSong(manual), "reject duplicate ID");
    delete manual;

    manual = new Song;
    manual->title = "";
    manual->artist = "Tester";
    manual->year = 2020;
    manual->durationSec = 180;
    expect(!lib.addSong(manual), "reject empty title");
    delete manual;

    expect(lib.createPlaylist("Letters"), "second playlist");
    int idsA[3] = {5, 7, 9};
    int idsB[3] = {6, 8, 10};
    for (int i = 0; i < 3; i++) lib.addToPlaylist("Road", idsA[i]);
    // Road may already contain 1 and 3. Rebuild two clean sorted lists.
    lib.deletePlaylist("Road");
    lib.deletePlaylist("Letters");
    lib.createPlaylist("A");
    lib.createPlaylist("B");
    lib.addToPlaylist("A", 9);
    lib.addToPlaylist("A", 3);
    lib.addToPlaylist("A", 6);
    lib.addToPlaylist("B", 4);
    lib.addToPlaylist("B", 8);
    lib.addToPlaylist("B", 1);
    expect(!lib.mergePlaylists("A", "B", "C"), "merge refuses unsorted lists");
    lib.sortPlaylist("A");
    lib.sortPlaylist("B");
    expect(lib.findPlaylist("A")->isSorted() && lib.findPlaylist("B")->isSorted(), "sort by title");
    expect(lib.mergePlaylists("A", "B", "C"), "merge sorted playlists");
    Playlist* merged = lib.findPlaylist("C");
    expect(merged && merged->isSorted() && merged->size() == 6, "merged list is sorted and complete");

    lib.createPlaylist("Mix");
    for (int id = 1; id <= 120; id++) {
        if (id == 2) continue;
        lib.addToPlaylist("Mix", id);
    }
    expect(lib.smartShuffle("Mix"), "smart shuffle");
    // Rebuild the order by walking next and also trust internal play start.
    // Check the public behaviour: 30 next calls never repeat the artist.
    bool spread = true;
    std::string prevArtist = lib.current()->artist;
    for (int i = 0; i < 40; i++) {
        if (!lib.nextTrack()) {
            spread = false;
            break;
        }
        if (eqStr(lib.current()->artist, prevArtist)) spread = false;
        prevArtist = lib.current()->artist;
    }
    expect(spread, "shuffle does not repeat an artist back to back");

    lib.createPlaylist("OneArtist");
    for (int id = 1; id <= 48; id += 24) lib.addToPlaylist("OneArtist", id);
    expect(lib.smartShuffle("OneArtist"), "shuffle still runs for one artist");

    expect(lib.createPlaylist("Range"), "create range playlist");
    int added = 0;
    expect(lib.addRangeToPlaylist("Range", 20, 24, added) && added == 5, "add ID range");
    expect(lib.findPlaylist("Range") && lib.findPlaylist("Range")->size() == 5, "range playlist size");
    added = 0;
    expect(lib.addRangeToPlaylist("Range", 22, 26, added) && added == 2, "range skips songs already present");
    expect(!lib.addRangeToPlaylist("Missing", 1, 3, added), "range rejects a missing playlist");

    DynArray<Song*> top;
    lib.topPlayed(top, 10);
    expect(top.size() == 10, "top 10 heap");
    bool ordered = true;
    for (int i = 1; i < top.size(); i++) {
        if (top[i]->playCount > top[i - 1]->playCount) ordered = false;
    }
    expect(ordered, "top 10 is descending");

    int playsSnapshot = lib.findById(1) ? lib.findById(1)->playCount : -1;
    expect(lib.save("data/library.txt") || lib.save("library.txt"), "save library");
    int before = lib.songCount();
    expect(lib.load("data/library.txt") || lib.load("library.txt"), "load library");
    expect(lib.songCount() == before, "load keeps every song");
    expect(lib.findById(1) && lib.findById(1)->playCount == playsSnapshot, "load does not change play counts");
    expect(lib.findById(1) != 0 && lib.findPlaylist("C") != 0, "load restores songs and playlists");
    expect(!lib.load("missing_file_zz.txt"), "missing file does not crash");

    std::cout << (failures == 0 ? "All tests passed.\n" : "Some tests failed.\n");
    return failures == 0 ? 0 : 1;
}

void menu() {
    while (true) {
        line();
        std::cout << "===== MUSIC LIBRARY & PLAYLIST MANAGER =====\n";
        printNow();
        std::cout << "PLAY\n";
        std::cout << "1. Play a song by ID                 2. Play next\n";
        std::cout << "3. Play previous                     4. Toggle repeat\n";
        std::cout << "5. Recently played                   6. Add song to play-next queue\n";
        std::cout << "7. View play-next queue\n";
        std::cout << "SEARCH\n";
        std::cout << "8. Lookup song by ID (hash table)\n";
        std::cout << "9. Search by exact title (skip list)\n";
        std::cout << "10. Search by title prefix (skip list)\n";
        std::cout << "11. Show songs from library\n";
        std::cout << "PLAYLISTS\n";
        std::cout << "12. Create playlist                  13. Add song to playlist (by ID)\n";
        std::cout << "14. Add range of songs (IDs a to b) to playlist\n";
        std::cout << "15. View playlist                    16. Sort playlist by title\n";
        std::cout << "17. Merge two sorted playlists (O(n))\n";
        std::cout << "18. Shuffle (no same artist back to back)\n";
        std::cout << "0. Save and exit\n";
        std::cout << "LIBRARY\n";
        std::cout << "19. Add a song                       20. Generate 1200 songs\n";
        std::cout << "21. Delete a song                    22. Load a file\n";
        std::cout << "23. Top 10 most played               24. Save a copy\n";
        int choice = 0;
        if (!readInt("Choice: ", choice)) continue;

        if (choice == 0) {
            if (!lib.save("library.txt")) {
                std::cout << lib.error() << "\n";
                std::cout << "Library was not saved, so it is still open.\n";
                continue;
            }
            std::cout << "Saved to library.txt. Goodbye.\n";
            return;
        } else if (choice == 1) {
            int id = 0;
            if (!readInt("Song ID: ", id)) continue;
            reportPlay(lib.playSong(id));
        } else if (choice == 2) {
            reportPlay(lib.nextTrack());
        } else if (choice == 3) {
            reportPlay(lib.prevTrack());
        } else if (choice == 4) {
            if (!lib.toggleRepeat()) std::cout << lib.error() << "\n";
            else std::cout << (lib.repeating() ? "Repeat on.\n" : "Repeat off.\n");
        } else if (choice == 5) {
            showHistory();
        } else if (choice == 6) {
            int id = 0;
            if (!readInt("Song ID to play next: ", id)) continue;
            if (!lib.enqueueNext(id)) std::cout << lib.error() << "\n";
            else std::cout << "Queued. It plays before the playlist continues.\n";
        } else if (choice == 7) {
            showQueue();
        } else if (choice == 8) {
            int id = 0;
            if (!readInt("Song ID: ", id)) continue;
            Song* song = lib.findById(id);
            if (!song) std::cout << "No song with that ID.\n";
            else showSong(song);
        } else if (choice == 9) {
            std::string text = readLine("Exact title: ");
            DynArray<Song*> hits;
            lib.searchTitle(text, hits);
            showHits(hits);
        } else if (choice == 10) {
            std::string text = readLine("Title prefix: ");
            DynArray<Song*> hits;
            lib.searchPrefix(text, hits);
            showHits(hits);
        } else if (choice == 11) {
            browseLibrary();
        } else if (choice == 12) {
            std::string name = readLine("New playlist name: ");
            if (!lib.createPlaylist(name)) std::cout << lib.error() << "\n";
            else std::cout << "Created.\n";
        } else if (choice == 13) {
            printPlaylistNames();
            std::string name = readLine("Playlist name: ");
            int id = 0;
            if (!readInt("Song ID: ", id)) continue;
            if (!lib.addToPlaylist(name, id)) std::cout << lib.error() << "\n";
            else std::cout << "Added.\n";
        } else if (choice == 14) {
            printPlaylistNames();
            std::string name = readLine("Playlist name: ");
            int fromId = 0;
            int toId = 0;
            if (!readInt("First song ID: ", fromId)) continue;
            if (!readInt("Last song ID: ", toId)) continue;
            int added = 0;
            if (!lib.addRangeToPlaylist(name, fromId, toId, added)) std::cout << lib.error() << "\n";
            else std::cout << "Added " << added << " songs.\n";
        } else if (choice == 15) {
            viewPlaylist();
        } else if (choice == 16) {
            printPlaylistNames();
            std::string name = readLine("Playlist name: ");
            if (!lib.sortPlaylist(name)) std::cout << lib.error() << "\n";
            else std::cout << "Sorted by title.\n";
        } else if (choice == 17) {
            printPlaylistNames();
            std::cout << "Both playlists must already be sorted by title.\n";
            std::string a = readLine("First sorted playlist: ");
            std::string b = readLine("Second sorted playlist: ");
            std::string c = readLine("Name of merged playlist: ");
            if (!lib.mergePlaylists(a, b, c)) std::cout << lib.error() << "\n";
            else std::cout << "Merged in one pass over both lists.\n";
        } else if (choice == 18) {
            printPlaylistNames();
            std::string name = readLine("Playlist to shuffle: ");
            if (!lib.smartShuffle(name)) std::cout << lib.error() << "\n";
            else {
                if (lib.error().size() > 0) std::cout << lib.error() << "\n";
                std::cout << "Shuffle is playing. The same artist is not placed back to back.\n";
                showSong(lib.current());
            }
        } else if (choice == 19) {
            addSongMenu();
        } else if (choice == 20) {
            std::string yes = readLine("This replaces the current library. Type yes: ");
            if (yes == "yes") {
                int n = lib.generate(1200, (unsigned)std::time(0));
                std::cout << "Generated " << n << " songs.\n";
            }
        } else if (choice == 21) {
            int id = 0;
            if (!readInt("Song ID: ", id)) continue;
            if (!lib.removeSong(id)) std::cout << lib.error() << "\n";
            else std::cout << "Deleted.\n";
        } else if (choice == 22) {
            std::string path = readLine("File path [library.txt]: ");
            if (path.empty()) path = "library.txt";
            if (!lib.load(path)) std::cout << lib.error() << "\n";
            else std::cout << "Loaded " << lib.songCount() << " songs.\n";
        } else if (choice == 23) {
            topMenu();
        } else if (choice == 24) {
            std::string path = readLine("File path [library.txt]: ");
            if (path.empty()) path = "library.txt";
            if (!lib.save(path)) std::cout << lib.error() << "\n";
            else std::cout << "Saved.\n";
        } else {
            std::cout << "Unknown option.\n";
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::srand((unsigned)std::time(0));
    if (argc > 1 && std::string(argv[1]) == "--selftest") return selfTest();
    if (argc > 1 && std::string(argv[1]) == "--generate") {
        int n = 1200;
        if (argc > 2) parseInt(argv[2], n);
        std::cout << "Generated " << lib.generate(n, 20261021u) << " songs.\n";
        return 0;
    }
    if (!(lib.load("library.txt") || lib.load("data/library.txt")) || lib.songCount() == 0) {
        int n = lib.generate(1200, 20261021u);
        std::cout << "No saved library found. Generated " << n << " sample songs.\n";
    } else {
        std::cout << "Loaded " << lib.songCount() << " songs from the saved library.\n";
    }
    menu();
    return 0;
}
