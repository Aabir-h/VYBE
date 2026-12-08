#include "MusicLibrary.h"
#include "StringUtil.h"
#include <cstdlib>
#include <fstream>

namespace {

struct ArtistBucket {
    std::string artist;
    Song** songs;
    int n;
    int cap;
    ArtistBucket() : songs(0), n(0), cap(0) {}
    ~ArtistBucket() { delete[] songs; }
    void add(Song* song) {
        if (n >= cap) {
            int nc = (cap == 0) ? 4 : cap * 2;
            Song** fresh = new Song*[nc];
            for (int i = 0; i < n; i++) fresh[i] = songs[i];
            delete[] songs;
            songs = fresh;
            cap = nc;
        }
        songs[n++] = song;
    }
};

void splitPipe(const std::string& line, DynArray<std::string>& parts) {
    parts.clear();
    std::string cur;
    for (std::size_t i = 0; i < line.size(); i++) {
        if (line[i] == '|') {
            parts.push(cur);
            cur = "";
        } else {
            cur += line[i];
        }
    }
    parts.push(cur);
}

void ensureDataFolder() {
#if defined(_WIN32)
    std::system("mkdir data >nul 2>nul");
#else
    std::system("mkdir -p data");
#endif
}

const char* ARTISTS[] = {
    "Aabir and the North", "Noor Echo", "Lahore Lights", "Indus Valley",
    "Maya Rehman", "The Blue Minar", "Sarmad Saeed", "Hania Waves",
    "Karachi Night Bus", "Folk of Margalla", "Zephyr Khan", "Amber Jazz Trio",
    "Ravi Street Band", "Meher Latif", "Atlas Qawwal", "Neon Lahore",
    "Desert Radio", "Pearl and Pine", "Omar Farid", "Sitar Circuit",
    "Yellow Cab Poets", "Mina Dar", "Copper Lions", "Highrise Hymns"
};

const char* ADJ[] = {
    "Midnight", "Golden", "Quiet", "River", "Paper", "Silver", "Lost", "Open",
    "Winter", "Neon", "Slow", "Bright", "Hidden", "Last", "Soft", "Wild",
    "Northern", "Empty", "Crimson", "Little", "Blue", "Distant", "Warm", "Fading"
};

const char* NOUN[] = {
    "Highway", "Letter", "Garden", "Station", "Window", "Monsoon", "Lantern",
    "Market", "Echo", "Boulevard", "Prayer", "Cassette", "Skyline", "Harbor",
    "Courtyard", "Radio", "Mirror", "Temple", "Dream", "Avenue", "Rain", "Room"
};

const char* GENRES[] = {
    "Pop", "Rock", "Jazz", "Classical", "Lo-fi", "Hip-Hop", "Folk",
    "Electronic", "Qawwali", "Ghazal", "Punjabi Pop", "Indie"
};

const int ARTIST_N = 24;
const int ADJ_N = 24;
const int NOUN_N = 22;
const int GENRE_N = 12;

}  // namespace

MusicLibrary::MusicLibrary()
    : songHead(0), songs(0), nextId(1), seq(0), plHead(0), playlists(0),
      nowPlaying(0), active(0), shuffleOn(false), shufflePos(0) {}

MusicLibrary::~MusicLibrary() { clearAll(); }

void MusicLibrary::freePlaylists() {
    while (plHead) {
        PlLink* nxt = plHead->next;
        delete plHead->playlist;
        delete plHead;
        plHead = nxt;
    }
    playlists = 0;
    active = 0;
}

void MusicLibrary::freeSongs() {
    while (songHead) {
        SongNode* nxt = songHead->next;
        delete songHead->song;
        delete songHead;
        songHead = nxt;
    }
    songs = 0;
}

void MusicLibrary::clearAll() {
    freePlaylists();
    playNext.clear();
    recent.clear();
    shuffleOrder.clear();
    shuffleOn = false;
    shufflePos = 0;
    nowPlaying = 0;
    byId.clear();
    byTitle.clear();
    freeSongs();
    nextId = 1;
    seq = 0;
    lastError = "";
}

void MusicLibrary::startSong(Song* song) {
    if (!song) return;
    if (nowPlaying && nowPlaying != song) recent.push(nowPlaying);
    nowPlaying = song;
    song->playCount++;
    seq++;
    song->lastPlayedSeq = seq;
}

void MusicLibrary::removeFromShuffle(Song* song) {
    int i = 0;
    while (i < shuffleOrder.size()) {
        if (shuffleOrder[i] == song) {
            bool atHead = (i == shufflePos);
            shuffleOrder.removeAt(i);
            if (i < shufflePos) shufflePos--;
            else if (atHead) shufflePos = i - 1;
        } else {
            i++;
        }
    }
    if (shuffleOrder.size() == 0) {
        shuffleOn = false;
        shufflePos = 0;
    } else if (shufflePos >= shuffleOrder.size()) {
        shufflePos = shuffleOrder.size() - 1;
    }
}

long long MusicLibrary::totalDuration() const {
    long long total = 0;
    for (SongNode* p = songHead; p; p = p->next) total += p->song->durationSec;
    return total;
}

bool MusicLibrary::addSong(Song* song) {
    lastError = "";
    if (!song) {
        lastError = "Missing song.";
        return false;
    }
    cleanField(song->title);
    cleanField(song->artist);
    cleanField(song->album);
    cleanField(song->genre);
    if (song->title.empty() || song->artist.empty()) {
        lastError = "Title and artist are required.";
        return false;
    }
    if (song->durationSec <= 0) {
        lastError = "Duration must be a positive number of seconds.";
        return false;
    }
    if (song->year < 1900 || song->year > 2100) {
        lastError = "Year must be between 1900 and 2100.";
        return false;
    }
    if (song->rating < 0 || song->rating > 5) {
        lastError = "Rating must be from 0 to 5.";
        return false;
    }
    if (song->id == 0) song->id = nextId;
    if (song->id < 0) {
        lastError = "Song ID cannot be negative.";
        return false;
    }
    if (byId.find(song->id)) {
        lastError = "That song ID already exists.";
        return false;
    }
    if (!byId.insert(song->id, song) || !byTitle.insert(song)) {
        byId.remove(song->id);
        lastError = "Could not index the song.";
        return false;
    }
    SongNode* node = new SongNode;
    node->song = song;
    node->next = 0;
    if (!songHead) songHead = node;
    else {
        SongNode* tail = songHead;
        while (tail->next) tail = tail->next;
        tail->next = node;
    }
    songs++;
    if (song->id >= nextId) nextId = song->id + 1;
    return true;
}

bool MusicLibrary::removeSong(int id) {
    lastError = "";
    Song* song = byId.find(id);
    if (!song) {
        lastError = "Song ID not found.";
        return false;
    }
    for (PlLink* p = plHead; p; p = p->next) p->playlist->removeId(id);
    playNext.removeSong(song);
    recent.removeSong(song);
    removeFromShuffle(song);
    if (nowPlaying == song) nowPlaying = 0;
    byId.remove(id);
    byTitle.remove(song->title, song->id);

    SongNode* p = songHead;
    SongNode* prev = 0;
    while (p) {
        if (p->song == song) {
            if (prev) prev->next = p->next;
            else songHead = p->next;
            delete p;
            break;
        }
        prev = p;
        p = p->next;
    }
    delete song;
    songs--;
    return true;
}

void MusicLibrary::searchTitle(const std::string& title, DynArray<Song*>& out) const {
    out.clear();
    byTitle.searchExact(title, out);
}

void MusicLibrary::searchPrefix(const std::string& prefix, DynArray<Song*>& out) const {
    out.clear();
    byTitle.searchPrefix(prefix, out);
}

void MusicLibrary::searchArtist(const std::string& artist, DynArray<Song*>& out) const {
    out.clear();
    for (SongNode* p = songHead; p; p = p->next) {
        if (eqStr(p->song->artist, artist)) out.push(p->song);
    }
}

void MusicLibrary::allByTitle(DynArray<Song*>& out) const {
    out.clear();
    byTitle.collect(out);
}

void MusicLibrary::allInOrder(DynArray<Song*>& out) const {
    out.clear();
    for (SongNode* p = songHead; p; p = p->next) out.push(p->song);
}

int MusicLibrary::generate(int n, unsigned seed) {
    lastError = "";
    if (n < 1) {
        lastError = "Generate at least 1 song.";
        return 0;
    }
    if (n > 20000) {
        lastError = "Limit is 20000 songs.";
        return 0;
    }
    clearAll();
    std::srand(seed);
    for (int i = 0; i < n; i++) {
        Song* song = new Song;
        song->id = i + 1;
        if (i % 17 == 0)
            song->title = std::string("Love Song ") + std::to_string(i + 1);
        else {
            song->title = std::string(ADJ[i % ADJ_N]) + " " + NOUN[(i / ADJ_N) % NOUN_N];
            song->title += " ";
            song->title += std::to_string(i + 1);
        }
        song->artist = ARTISTS[i % ARTIST_N];
        song->album = std::string("Studio ") + std::to_string((i % 5) + 1);
        song->genre = GENRES[i % GENRE_N];
        song->year = 1980 + (i * 3) % 46;
        song->durationSec = 125 + (i * 13) % 240;
        song->playCount = (i * 17) % 350;
        song->rating = (i % 5) + 1;
        song->lastPlayedSeq = 0;
        if (!addSong(song)) {
            delete song;
            lastError = "Dataset generation stopped early.";
            return songs;
        }
    }

    ensureDataFolder();
    std::ofstream out("data/dataset.txt");
    if (!out) out.open("dataset.txt");
    if (out) {
        out << "id|title|artist|album|genre|year|duration|plays|rating\n";
        for (SongNode* p = songHead; p; p = p->next) {
            Song* s = p->song;
            out << s->id << '|' << s->title << '|' << s->artist << '|' << s->album << '|'
                << s->genre << '|' << s->year << '|' << s->durationSec << '|'
                << s->playCount << '|' << s->rating << '\n';
        }
    }
    return songs;
}

bool MusicLibrary::save(const std::string& path) const {
    lastError = "";
    ensureDataFolder();
    std::ofstream out(path.c_str());
    if (!out) {
        lastError = "Could not open the file for writing.";
        return false;
    }
    int nowId = nowPlaying ? nowPlaying->id : -1;
    std::string activeName = active ? active->getName() : "-";
    out << "MLIB1\n";
    out << "META|" << nextId << '|' << seq << '|' << nowId << '|'
        << (shuffleOn ? 1 : 0) << '|' << activeName << '\n';
    for (SongNode* p = songHead; p; p = p->next) {
        Song* s = p->song;
        out << "SONG|" << s->id << '|' << s->title << '|' << s->artist << '|'
            << s->album << '|' << s->genre << '|' << s->year << '|'
            << s->durationSec << '|' << s->playCount << '|' << s->rating << '|'
            << s->lastPlayedSeq << '\n';
    }
    for (PlLink* p = plHead; p; p = p->next) {
        Playlist* pl = p->playlist;
        int cur = pl->currentSong() ? pl->currentSong()->id : -1;
        out << "PL|" << pl->getName() << '|' << (pl->getRepeat() ? 1 : 0) << '|' << cur << '\n';
        DynArray<int> ids;
        pl->collectIds(ids);
        for (int i = 0; i < ids.size(); i++) out << "TR|" << ids[i] << '\n';
    }
    DynArray<Song*> q;
    playNext.collect(q);
    for (int i = 0; i < q.size(); i++) out << "Q|" << q[i]->id << '\n';
    DynArray<Song*> h;
    recent.collect(h);
    for (int i = 0; i < h.size(); i++) out << "H|" << h[i]->id << '\n';
    return true;
}

bool MusicLibrary::load(const std::string& path) {
    lastError = "";
    std::ifstream in(path.c_str());
    if (!in) {
        lastError = "Could not open the file.";
        return false;
    }
    std::string header;
    if (!std::getline(in, header)) {
        lastError = "The file is empty.";
        return false;
    }
    trim(header);
    if (header != "MLIB1") {
        lastError = "This is not a music library file.";
        return false;
    }

    clearAll();
    int nowId = -1;
    std::string activeName = "-";
    bool wantShuffle = false;
    Playlist* building = 0;
    int buildingCurrent = -1;
    DynArray<int> historyIds;

    std::string line;
    while (std::getline(in, line)) {
        trim(line);
        if (line.empty()) continue;
        DynArray<std::string> part;
        splitPipe(line, part);
        if (part.size() == 0) continue;
        if (part[0] == "META" && part.size() >= 6) {
            int nid = 1;
            long long savedSeq = 0;
            parseInt(part[1], nid);
            parseLong(part[2], savedSeq);
            parseInt(part[3], nowId);
            int sh = 0;
            parseInt(part[4], sh);
            wantShuffle = (sh != 0);
            activeName = part[5];
            nextId = nid > 0 ? nid : 1;
            seq = savedSeq;
        } else if (part[0] == "SONG" && part.size() >= 11) {
            Song* song = new Song;
            if (!parseInt(part[1], song->id)) {
                delete song;
                continue;
            }
            song->title = part[2];
            song->artist = part[3];
            song->album = part[4];
            song->genre = part[5];
            parseInt(part[6], song->year);
            parseInt(part[7], song->durationSec);
            parseInt(part[8], song->playCount);
            parseInt(part[9], song->rating);
            parseLong(part[10], song->lastPlayedSeq);
            if (!addSong(song)) delete song;
        } else if (part[0] == "PL" && part.size() >= 4) {
            if (building && buildingCurrent > 0) building->setCurrentById(buildingCurrent);
            if (!createPlaylist(part[1])) {
                building = 0;
                continue;
            }
            building = findPlaylist(part[1]);
            int rep = 1;
            parseInt(part[2], rep);
            if (building) building->setRepeat(rep != 0);
            buildingCurrent = -1;
            parseInt(part[3], buildingCurrent);
        } else if (part[0] == "TR" && part.size() >= 2 && building) {
            int id = 0;
            if (parseInt(part[1], id)) addToPlaylist(building->getName(), id);
        } else if (part[0] == "Q" && part.size() >= 2) {
            int id = 0;
            if (parseInt(part[1], id)) {
                Song* song = findById(id);
                if (song) playNext.enqueue(song);
            }
        } else if (part[0] == "H" && part.size() >= 2) {
            int id = 0;
            if (parseInt(part[1], id)) historyIds.push(id);
        }
    }
    if (building && buildingCurrent > 0) building->setCurrentById(buildingCurrent);

    for (int i = historyIds.size() - 1; i >= 0; i--) {
        Song* song = findById(historyIds[i]);
        if (song) recent.push(song);
    }
    if (activeName != "-" && activeName.size() > 0) active = findPlaylist(activeName);
    if (nowId > 0) nowPlaying = findById(nowId);
    shuffleOn = false;
    shufflePos = 0;
    shuffleOrder.clear();
    // Rebuild the shuffle order without startSong(), so a load does not
    // increment play counts or push a fake history entry.
    if (wantShuffle && active && active->size() > 0) {
        int clashes = buildShuffleOrder(active);
        if (clashes >= 0) {
            shuffleOn = true;
            shufflePos = 0;
            if (nowPlaying) {
                for (int i = 0; i < shuffleOrder.size(); i++) {
                    if (shuffleOrder[i] == nowPlaying) {
                        shufflePos = i;
                        break;
                    }
                }
            }
        }
    }
    lastError = "";
    return true;
}

bool MusicLibrary::createPlaylist(const std::string& name) {
    lastError = "";
    std::string clean = name;
    cleanField(clean);
    if (clean.empty()) {
        lastError = "Playlist name is required.";
        return false;
    }
    if (findPlaylist(clean)) {
        lastError = "A playlist with that name already exists.";
        return false;
    }
    PlLink* link = new PlLink;
    link->playlist = new Playlist(clean);
    link->next = plHead;
    plHead = link;
    playlists++;
    return true;
}

bool MusicLibrary::deletePlaylist(const std::string& name) {
    lastError = "";
    PlLink* p = plHead;
    PlLink* prev = 0;
    while (p) {
        if (eqStr(p->playlist->getName(), name)) {
            if (active == p->playlist) {
                active = 0;
                shuffleOn = false;
                shuffleOrder.clear();
            }
            if (prev) prev->next = p->next;
            else plHead = p->next;
            delete p->playlist;
            delete p;
            playlists--;
            return true;
        }
        prev = p;
        p = p->next;
    }
    lastError = "Playlist not found.";
    return false;
}

Playlist* MusicLibrary::findPlaylist(const std::string& name) const {
    for (PlLink* p = plHead; p; p = p->next) {
        if (eqStr(p->playlist->getName(), name)) return p->playlist;
    }
    return 0;
}

void MusicLibrary::listPlaylists(DynArray<Playlist*>& out) const {
    out.clear();
    for (PlLink* p = plHead; p; p = p->next) out.push(p->playlist);
}

bool MusicLibrary::addToPlaylist(const std::string& name, int songId) {
    lastError = "";
    Playlist* pl = findPlaylist(name);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    Song* song = findById(songId);
    if (!song) {
        lastError = "Song ID not found.";
        return false;
    }
    if (pl->contains(songId)) {
        lastError = "That song is already in the playlist.";
        return false;
    }
    pl->addEnd(song);
    return true;
}

bool MusicLibrary::addRangeToPlaylist(const std::string& name, int fromId, int toId, int& added) {
    added = 0;
    lastError = "";
    Playlist* pl = findPlaylist(name);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    if (fromId > toId) {
        int tmp = fromId;
        fromId = toId;
        toId = tmp;
    }
    if (fromId < 0 || (long long)toId - fromId > 20000) {
        lastError = "That ID range is not valid.";
        return false;
    }
    for (int id = fromId; id <= toId; id++) {
        Song* song = findById(id);
        if (!song || pl->contains(id)) continue;
        pl->addEnd(song);
        added++;
    }
    if (added == 0) {
        lastError = "No new songs from that ID range were added.";
        return false;
    }
    return true;
}

bool MusicLibrary::removeFromPlaylist(const std::string& name, int songId) {
    lastError = "";
    Playlist* pl = findPlaylist(name);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    if (!pl->removeId(songId)) {
        lastError = "That song is not in the playlist.";
        return false;
    }
    return true;
}

bool MusicLibrary::sortPlaylist(const std::string& name) {
    lastError = "";
    Playlist* pl = findPlaylist(name);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    pl->sortByTitle();
    return true;
}

bool MusicLibrary::mergePlaylists(const std::string& aName, const std::string& bName,
                                  const std::string& outName) {
    lastError = "";
    Playlist* a = findPlaylist(aName);
    Playlist* b = findPlaylist(bName);
    if (!a || !b) {
        lastError = "Both playlists must exist.";
        return false;
    }
    if (!a->isSorted() || !b->isSorted()) {
        lastError = "Sort both playlists by title before merging.";
        return false;
    }
    std::string clean = outName;
    cleanField(clean);
    if (clean.empty()) {
        lastError = "The new playlist needs a name.";
        return false;
    }
    if (findPlaylist(clean)) {
        lastError = "A playlist with that name already exists.";
        return false;
    }
    if (!createPlaylist(clean)) return false;
    Playlist* out = findPlaylist(clean);

    // Two-pointer merge of title-sorted lists. Each song is visited once, so
    // this is O(n). Equal IDs are the same song stored in both playlists.
    DynArray<Song*> left;
    DynArray<Song*> right;
    a->collect(left);
    b->collect(right);
    int i = 0;
    int j = 0;
    Song* last = 0;
    while (i < left.size() || j < right.size()) {
        Song* pick = 0;
        if (j >= right.size() || (i < left.size() && cmpSong(left[i], right[j]) <= 0))
            pick = left[i++];
        else
            pick = right[j++];
        if (last && last->id == pick->id) continue;
        out->addEnd(pick);
        last = pick;
    }
    return true;
}

bool MusicLibrary::playSong(int id) {
    lastError = "";
    Song* song = findById(id);
    if (!song) {
        lastError = "Song ID not found.";
        return false;
    }
    shuffleOn = false;
    startSong(song);
    if (active) active->setCurrentById(id);
    return true;
}

bool MusicLibrary::playPlaylist(const std::string& name) {
    lastError = "";
    Playlist* pl = findPlaylist(name);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    if (pl->size() == 0) {
        lastError = "The playlist is empty.";
        return false;
    }
    active = pl;
    shuffleOn = false;
    shuffleOrder.clear();
    if (!pl->currentSong()) pl->setCurrentById(0);
    if (!pl->currentSong()) {
        DynArray<Song*> items;
        pl->collect(items);
        if (items.size() > 0) pl->setCurrentById(items[0]->id);
    }
    startSong(pl->currentSong());
    return true;
}

bool MusicLibrary::nextTrack() {
    lastError = "";
    if (!playNext.empty()) {
        Song* song = playNext.dequeue();
        startSong(song);
        return true;
    }
    if (shuffleOn) {
        if (shuffleOrder.size() == 0) {
            lastError = "Shuffle list is empty.";
            return false;
        }
        int nxt = shufflePos + 1;
        if (nxt >= shuffleOrder.size()) {
            if (!repeating()) {
                lastError = "End of shuffle. Turn repeat on to wrap.";
                return false;
            }
            nxt = 0;
        }
        shufflePos = nxt;
        startSong(shuffleOrder[shufflePos]);
        if (active) active->setCurrentById(nowPlaying->id);
        return true;
    }
    if (!active) {
        lastError = "Nothing is queued and no playlist is active.";
        return false;
    }
    Song* song = active->advance(repeating());
    if (!song) {
        lastError = "End of playlist. Turn repeat on to wrap.";
        return false;
    }
    startSong(song);
    return true;
}

bool MusicLibrary::prevTrack() {
    lastError = "";
    if (shuffleOn) {
        if (shuffleOrder.size() == 0) {
            lastError = "Shuffle list is empty.";
            return false;
        }
        int prv = shufflePos - 1;
        if (prv < 0) {
            if (!repeating()) {
                lastError = "Already at the first shuffled song.";
                return false;
            }
            prv = shuffleOrder.size() - 1;
        }
        shufflePos = prv;
        startSong(shuffleOrder[shufflePos]);
        if (active) active->setCurrentById(nowPlaying->id);
        return true;
    }
    if (!active) {
        lastError = "No playlist is active.";
        return false;
    }
    Song* song = active->retreat(repeating());
    if (!song) {
        lastError = "Already at the first song.";
        return false;
    }
    startSong(song);
    return true;
}

bool MusicLibrary::toggleRepeat() {
    lastError = "";
    if (active) active->setRepeat(!active->getRepeat());
    else lastError = "Play a playlist first, then toggle repeat.";
    return active != 0;
}

bool MusicLibrary::repeating() const {
    return active && active->getRepeat();
}

bool MusicLibrary::enqueueNext(int id) {
    lastError = "";
    Song* song = findById(id);
    if (!song) {
        lastError = "Song ID not found.";
        return false;
    }
    playNext.enqueue(song);
    return true;
}

bool MusicLibrary::historyBack() {
    lastError = "";
    if (recent.empty()) {
        lastError = "Recently played is empty.";
        return false;
    }
    Song* song = recent.pop();
    if (!song) return false;
    shuffleOn = false;
    startSong(song);
    if (active) active->setCurrentById(song->id);
    return true;
}

int MusicLibrary::countAdjacent(const DynArray<Song*>& order) const {
    int bad = 0;
    for (int i = 1; i < order.size(); i++) {
        if (eqStr(order[i]->artist, order[i - 1]->artist)) bad++;
    }
    return bad;
}

int MusicLibrary::buildShuffleOrder(Playlist* pl) {
    shuffleOrder.clear();
    if (!pl || pl->size() == 0) return -1;

    DynArray<Song*> songsIn;
    pl->collect(songsIn);

    ArtistBucket** buckets = new ArtistBucket*[songsIn.size()];
    int groups = 0;
    for (int i = 0; i < songsIn.size(); i++) {
        int found = -1;
        for (int g = 0; g < groups; g++) {
            if (eqStr(buckets[g]->artist, songsIn[i]->artist)) {
                found = g;
                break;
            }
        }
        if (found < 0) {
            buckets[groups] = new ArtistBucket;
            buckets[groups]->artist = songsIn[i]->artist;
            found = groups;
            groups++;
        }
        buckets[found]->add(songsIn[i]);
    }

    int* taken = new int[groups];
    for (int i = 0; i < groups; i++) taken[i] = 0;

    // Min-heap of artist groups. Key is the negative of songs still waiting,
    // so the artist with the most songs left is chosen first. If that artist
    // was just played, the next heap entry is used instead (one-turn cooldown).
    MinHeap heap;
    for (int i = 0; i < groups; i++)
        heap.push(-(long long)buckets[i]->n, i, 0, i);

    shuffleOrder.clear();
    int last = -1;
    while (!heap.empty() && shuffleOrder.size() < songsIn.size()) {
        long long key;
        int tie;
        Song* dummy;
        int group;
        heap.pop(key, tie, dummy, group);
        if (group == last && !heap.empty()) {
            long long key2;
            int tie2;
            Song* dummy2;
            int group2;
            heap.pop(key2, tie2, dummy2, group2);
            heap.push(key, tie, 0, group);
            group = group2;
        }
        ArtistBucket* bucket = buckets[group];
        shuffleOrder.push(bucket->songs[taken[group]]);
        taken[group]++;
        int left = bucket->n - taken[group];
        if (left > 0) heap.push(-(long long)left, group, 0, group);
        last = group;
    }

    delete[] taken;
    for (int i = 0; i < groups; i++) delete buckets[i];
    delete[] buckets;

    if (shuffleOrder.size() == 0) return -1;
    return countAdjacent(shuffleOrder);
}

bool MusicLibrary::smartShuffle(const std::string& playlistName) {
    lastError = "";
    Playlist* pl = findPlaylist(playlistName);
    if (!pl) {
        lastError = "Playlist not found.";
        return false;
    }
    if (pl->size() == 0) {
        lastError = "The playlist is empty.";
        return false;
    }

    int clashes = buildShuffleOrder(pl);
    if (clashes < 0 || shuffleOrder.size() == 0) {
        lastError = "Shuffle produced no songs.";
        return false;
    }
    active = pl;
    shuffleOn = true;
    shufflePos = 0;
    pl->setCurrentById(shuffleOrder[0]->id);
    startSong(shuffleOrder[0]);
    if (clashes > 0)
        lastError = "Not enough different artists to avoid every back-to-back pair.";
    return true;
}

void MusicLibrary::topPlayed(DynArray<Song*>& out, int k) {
    out.clear();
    if (k < 1) return;
    MinHeap heap;
    int tie = 0;
    for (SongNode* p = songHead; p; p = p->next) {
        long long key = p->song->playCount;
        if (heap.size() < k) heap.push(key, tie++, p->song, 0);
        else {
            long long smallest;
            Song* ignored;
            heap.peek(smallest, ignored);
            if (key > smallest) {
                long long dk;
                int dt;
                Song* ds;
                int aux;
                heap.pop(dk, dt, ds, aux);
                heap.push(key, tie++, p->song, 0);
            }
        }
    }
    DynArray<Song*> lowToHigh;
    while (!heap.empty()) {
        long long key;
        int tieOut;
        Song* song;
        int aux;
        heap.pop(key, tieOut, song, aux);
        lowToHigh.push(song);
    }
    for (int i = lowToHigh.size() - 1; i >= 0; i--) out.push(lowToHigh[i]);
}
