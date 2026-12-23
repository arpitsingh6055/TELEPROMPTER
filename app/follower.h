// Finds the place in the script from the words that were heard. No Windows in here, so that it can be tested anywhere.
//
// People do not read a script word for word. They add a remark, leave a word out, or go straight to another paragraph they can
// see. So the last words heard are laid along the visible words with room for a wrong, missing or added word, and rare words
// count for more than "the" or "and". Going on from here takes little evidence. Another visible place takes much more, and it
// must also be clearly better than going on. When nothing fits, the speaker is off the script, and the place stays.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace voice {
struct Heard { std::vector<std::wstring> words; bool final = false, free = false; float confidence = 0; };      // free: heard as ordinary talk and not as a stretch of the script

inline float alike(const std::wstring& a, const std::wstring& b) {      // 1: the same word. "parcel" and "parcels" are nearly the same
    if (a == b) return 1;
    size_t n = a.size(), m = b.size(), big = std::max(n, m); if (std::min(n, m) < 4 || big > 24 || big - std::min(n, m) > 3) return 0;
    int row[25]; for (size_t j = 0; j <= m; j++) row[j] = (int)j;
    for (size_t i = 1; i <= n; i++) { int corner = row[0]; row[0] = (int)i; for (size_t j = 1; j <= m; j++) { int up = row[j]; row[j] = std::min({up + 1, row[j - 1] + 1, corner + (a[i - 1] != b[j - 1])}); corner = up; } }
    float s = 1 - (float)row[m] / big; return s >= .7f ? s : 0;
}

class Follower {
    std::vector<float> worth; int leap = -1, leaps = 0;
    struct Fit { float score = 0; int end = -1, matched = 0, begin = -1; };
    // The best way to lay the last words heard along the words from..to, ending at each of them.
    std::vector<Fit> lay(const std::vector<std::wstring>& h, int from, int to) const {
        int n = to - from, m = (int)h.size(); std::vector<Fit> before(n + 1), now(n + 1), best(n + 1);
        for (int i = 0; i < m; i++) {
            now[0] = {};
            for (int j = 1; j <= n; j++) {
                float a = alike(h[i], words[from + j - 1]), w = worth[from + j - 1]; Fit f;      // starting afresh costs nothing
                if (a > 0) { f = before[j - 1]; f.score += w * a; f.matched++; f.end = from + j; if (f.begin < 0) f.begin = from + j - 1; } else { f = before[j - 1]; f.score -= .55f; }      // another word was heard here
                if (before[j].score - .4f > f.score) { f = before[j]; f.score -= .4f; }      // a word that is not in the script
                if (now[j - 1].score - .4f > f.score) { f = now[j - 1]; f.score -= .4f; }      // a word that was left out
                if (f.score <= 0) f = {};
                now[j] = f;
            }
            std::swap(before, now);
        }
        return before;
    }
public:
    std::vector<std::wstring> words; int at = 0, hits = 0, first = 0;      // at: the next word to be said; first: where the words that were just matched begin
    float nearBy = 1.3f, away = 2.2f, lead = .8f; int tail = 9;
    void reset(std::vector<std::wstring> w) {
        words = std::move(w); at = hits = 0; leap = -1; std::map<std::wstring, int> seen; for (auto& x : words) seen[x]++; worth.clear();
        for (auto& x : words) { float often = (float)seen[x] / std::max<size_t>(words.size(), 60); worth.push_back(std::clamp(1.15f - 11 * often - (x.size() < 4 ? .35f : 0), .25f, 1.f)); }
    }
    void moveTo(int place) { at = place; leap = -1; }
    // Looks only at the words from..to: the ones that can be seen.
    bool hear(const Heard& h, int from, int to) {
        from = std::max(from, 0); to = std::min(to, (int)words.size()); if (h.words.empty() || from >= to) return false;
        std::vector<std::wstring> last(h.words.end() - std::min<size_t>(tail, h.words.size()), h.words.end());
        auto fits = lay(last, from, to); Fit on, other; float onRank = -1e9f;
        for (auto& f : fits) {
            if (f.end < 0) continue;
            int d = f.end - at;
            if (d >= -1 && d <= 10) { float rank = f.score - .06f * std::abs(d - 1); if (rank > onRank) { onRank = rank; on = f; } }
            else if (f.score > other.score) other = f;
        }
        float doubt = h.free ? 1 : h.confidence >= .8f ? 1 : h.confidence >= .5f ? 1.25f : 1.7f;      // a stretch of the script is always an answer, so it is worth less when the recognizer is unsure
        bool stay = on.matched >= 2 && on.score >= nearBy * doubt;
        bool go = other.matched >= (h.free ? 3 : 4) && other.score >= away * doubt * (h.free ? 1 : 1.4f) && other.score >= (stay ? on.score : 0) + lead;
        if (go) {
            bool again = leap >= 0 && other.end >= leap && other.end <= leap + 8; leaps = again ? leaps + 1 : 1; leap = other.end;
            if (leaps < 2 && !h.final && !h.free) return false;      // free talk that fits this well is not a guess
            at = other.end; first = other.begin; leap = -1; hits++; return true;
        }
        if (!stay) return false;
        leap = -1; if (on.end < at) return false; first = std::min(at, on.begin); at = on.end; hits++; return true;
    }
};
}
