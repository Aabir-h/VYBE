#ifndef STRINGUTIL_H
#define STRINGUTIL_H

#include "Song.h"
#include <string>

inline char lowerCh(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    return c;
}

inline int cmpStr(const std::string& a, const std::string& b) {
    std::size_t n = a.size() < b.size() ? a.size() : b.size();
    for (std::size_t i = 0; i < n; i++) {
        char ca = lowerCh(a[i]);
        char cb = lowerCh(b[i]);
        if (ca < cb) return -1;
        if (ca > cb) return 1;
    }
    if (a.size() < b.size()) return -1;
    if (a.size() > b.size()) return 1;
    return 0;
}

inline bool eqStr(const std::string& a, const std::string& b) {
    return cmpStr(a, b) == 0;
}

inline bool startsWith(const std::string& text, const std::string& prefix) {
    if (prefix.size() > text.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); i++) {
        if (lowerCh(text[i]) != lowerCh(prefix[i])) return false;
    }
    return true;
}

inline bool hasPrefix(const std::string& text, const char* prefix) {
    for (int i = 0; prefix[i] != '\0'; i++) {
        if (i >= (int)text.size() || text[i] != prefix[i]) return false;
    }
    return true;
}

inline void trim(std::string& s) {
    int i = 0;
    int j = (int)s.size() - 1;
    while (i <= j && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
    while (j >= i && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r')) j--;
    if (i == 0 && j == (int)s.size() - 1) return;
    std::string t;
    for (int k = i; k <= j; k++) t += s[k];
    s = t;
}

inline void cleanField(std::string& s) {
    for (std::size_t i = 0; i < s.size(); i++) {
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') s[i] = ' ';
    }
    trim(s);
}

inline int cmpSong(const Song* a, const Song* b) {
    int c = cmpStr(a->title, b->title);
    if (c != 0) return c;
    if (a->id < b->id) return -1;
    if (a->id > b->id) return 1;
    return 0;
}

inline std::string formatTime(int sec) {
    if (sec < 0) sec = 0;
    int m = sec / 60;
    int s = sec % 60;
    std::string r = std::to_string(m);
    r += ":";
    if (s < 10) r += "0";
    r += std::to_string(s);
    return r;
}

inline bool parseInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    int i = 0;
    int sign = 1;
    if (s[0] == '-') {
        sign = -1;
        i = 1;
    }
    if (i >= (int)s.size()) return false;
    long long v = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
        if (v > 2000000000LL) return false;
    }
    out = (int)(v * sign);
    return true;
}

inline bool parseLong(const std::string& s, long long& out) {
    if (s.empty()) return false;
    int i = 0;
    int sign = 1;
    if (s[0] == '-') {
        sign = -1;
        i = 1;
    }
    if (i >= (int)s.size()) return false;
    long long v = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        if (v > 900000000000000000LL / 10) return false;
        v = v * 10 + (s[i] - '0');
    }
    out = v * sign;
    return true;
}

#endif
