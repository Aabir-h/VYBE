#ifndef SONG_H
#define SONG_H

#include <string>

// One track in the library. The library owns every Song object.
class Song {
public:
    int id;
    std::string title;
    std::string artist;
    std::string album;
    std::string genre;
    int year;
    int durationSec;
    int playCount;
    int rating;
    long long lastPlayedSeq;

    Song()
        : id(0), year(0), durationSec(0), playCount(0), rating(0), lastPlayedSeq(0) {}
};

#endif
