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

// Words that sound the same are written one way in the script, and any way by the recognizer.
inline bool sameSound(const std::wstring& a, const std::wstring& b) {
    static const std::map<std::wstring, int> sound = [] { std::map<std::wstring, int> m; int k = 0; for (const wchar_t* set : {L"knew new", L"know no", L"to too two", L"for four", L"one won", L"there their", L"hear here", L"right write", L"by buy", L"our hour", L"week weak", L"see sea", L"whole hole", L"wait weight", L"great grate", L"road rode", L"made maid", L"sale sail", L"plain plane", L"meet meat", L"peace piece", L"past passed", L"way weigh", L"wood would", L"ate eight"}) { std::wstring w; k++; for (const wchar_t* c = set;; c++) if (*c && *c != L' ') w += *c; else { m[w] = k; w.clear(); if (!*c) break; } } return m; }();
    auto x = sound.find(a); if (x == sound.end()) return false; auto y = sound.find(b); return y != sound.end() && x->second == y->second;
}
inline float alike(const std::wstring& a, const std::wstring& b) {      // 1: the same word. "parcel" and "parcels" are nearly the same
    if (a == b) return 1; if (sameSound(a, b)) return .95f;
    size_t n = a.size(), m = b.size(), big = std::max(n, m); if (std::min(n, m) < 4 || big > 24 || big - std::min(n, m) > 3) return 0;
    int row[25]; for (size_t j = 0; j <= m; j++) row[j] = (int)j;
    for (size_t i = 1; i <= n; i++) { int corner = row[0]; row[0] = (int)i; for (size_t j = 1; j <= m; j++) { int up = row[j]; row[j] = std::min({up + 1, row[j - 1] + 1, corner + (a[i - 1] != b[j - 1])}); corner = up; } }
    float s = 1 - (float)row[m] / big; return s >= .7f ? s : 0;
}

class Follower {
    std::vector<float> worth; int leap = -1, leaps = 0, used = 0;      // used: how many words of this utterance have already been found in the script
    struct Fit { float score = 0; int end = -1, matched = 0, begin = -1, heard = -1; };      // heard: the last heard word that is part of it
    // The best way to lay the last words heard along the words from..to, ending at each of them.
    std::vector<Fit> lay(const std::vector<std::wstring>& h, int from, int to) const {
        int n = to - from, m = (int)h.size(); std::vector<Fit> before(n + 1), now(n + 1), best(n + 1);
        for (int i = 0; i < m; i++) {
            now[0] = {};
            for (int j = 1; j <= n; j++) {
                float a = alike(h[i], words[from + j - 1]), w = worth[from + j - 1]; Fit f;      // starting afresh costs nothing
                if (a > 0) { f = before[j - 1]; f.score += w * a; f.matched++; f.end = from + j; f.heard = i; if (f.begin < 0) f.begin = from + j - 1; } else { f = before[j - 1]; f.score -= .55f; }      // another word was heard here
                if (before[j].score - .4f > f.score) { f = before[j]; f.score -= .4f; }      // a word that is not in the script
                if (now[j - 1].score - .4f > f.score) { f = now[j - 1]; f.score -= .4f; }      // a word that was left out
                if (f.score <= 0) f = {};
                now[j] = f;
            }
            std::swap(before, now);
        }
        return before;
    }
    // A noisy room turns "drivers told us they finally" into "driver stove or see finally": hardly a word is right, but most letters are.
    // Compares the letters heard with the letters from the beginning of a visible sentence on. 1: all the same; talk about something else gets about .4.
    float letters(const std::wstring& heard, int begin, int to, int& end) const {
        std::wstring text; std::vector<int> of; const size_t n = heard.size();
        for (int i = begin; i < to && text.size() < n + n / 3; i++) for (wchar_t c : words[i]) { text += c; of.push_back(i); }
        const size_t m = text.size(); if (m < n * 2 / 3) return 0; std::vector<int> row(m + 1); for (size_t j = 0; j <= m; j++) row[j] = (int)j;
        for (size_t i = 1; i <= n; i++) { int corner = row[0]; row[0] = (int)i; for (size_t j = 1; j <= m; j++) { int up = row[j]; row[j] = std::min({up + 1, row[j - 1] + 1, corner + (heard[i - 1] != text[j - 1])}); corner = up; } }
        size_t best = 1; for (size_t j = 2; j <= m; j++) if (row[j] <= row[best]) best = j;
        end = of[best - 1] + (best == m || of[best] != of[best - 1]); return 1 - (float)row[best] / n;
    }
public:
    std::vector<std::wstring> words; int at = 0, hits = 0, first = 0;      // at: the next word to be said; first: where the words that were just matched begin
    float nearBy = 1.3f, away = 2.2f, lead = .8f; int tail = 9;
    float fresh = 2.2f, opening = 1.2f, pair = 1.9f, sound = .58f, margin = .15f; std::vector<char> opens;      // opens: the words that begin a sentence, if they are known
    void reset(std::vector<std::wstring> w) {
        words = std::move(w); at = hits = used = 0; leap = -1; opens.clear(); std::map<std::wstring, int> seen; for (auto& x : words) seen[x]++; worth.clear();
        for (auto& x : words) { float often = (float)seen[x] / std::max<size_t>(words.size(), 60); worth.push_back(std::clamp(1.15f - 11 * often - (x.size() < 4 ? .35f : 0), .25f, 1.f)); }
    }
    void moveTo(int place) { at = place; leap = -1; used = 0; }
    // Looks only at the words from..to: the ones that can be seen.
    bool hear(const Heard& h, int from, int to) {
        from = std::max(from, 0); to = std::min(to, (int)words.size()); if (h.words.empty() || from >= to) return false;
        const int all = (int)h.words.size(); if (all < used) used = 0; const int skipped = all - std::min(tail, all); struct Done { int& used; bool final; ~Done() { if (final) used = 0; } } done{used, h.final};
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
            at = other.end; first = other.begin; leap = -1; used = skipped + other.heard + 1; hits++; return true;
        }
        if (stay && on.end > at) { leap = -1; first = std::min(at, on.begin); at = on.end; used = std::max(used, skipped + on.heard + 1); hits++; return true; }
        // Nothing new here. The words that were heard since the last match may be the beginning of another place. The older ones are left
        // out: they fit where the voice was, and would hold the place there for several seconds.
        if (h.free && all - used >= 2) {
            std::vector<std::wstring> now(h.words.end() - std::min(tail, all - used), h.words.end()); const int before = all - (int)now.size();
            for (int late = 0; late < 4 && now.size() >= 2; late++, now.pop_back()) {      // the very last words may have been misheard
                Fit best; float bestNeed = 0, second = 0; auto places = lay(now, from, to);
                for (auto& f : places) {
                    if (f.end < 0) continue; const bool start = f.begin < (int)opens.size() && opens[f.begin];
                    const float need = f.matched >= 2 && start && !late ? opening : f.matched >= 3 ? fresh : f.matched == 2 && f.end - f.begin == 2 ? pair : 1e9f;
                    if (best.end < 0 || f.score - need > best.score - bestNeed) { best = f; bestNeed = need; }
                }
                if (best.end < 0 || best.score < bestNeed) continue;
                for (auto& f : places) if (f.end >= 0 && std::abs(f.begin - best.begin) > 3) second = std::max(second, f.score);
                if (best.score >= second + .5f) { at = best.end; first = best.begin; leap = -1; used = before + best.heard + 1; hits++; return true; }
            }
        }
        if (h.free && !opens.empty()) for (int cut = used; cut <= used + 2 && cut < all; cut++) {      // the first of the new words may still belong to the old place
            std::wstring heard; for (int i = cut; i < all; i++) heard += h.words[i]; if (heard.size() < 9 || heard.size() > 60) continue; const float need = heard.size() < 12 ? sound + .17f : sound;      // a few letters say little
            float best = 0, second = 0; int begin = -1, end = -1;
            for (int i = from; i < to && i < (int)opens.size(); i++) if (opens[i]) { int e = i; const float a = letters(heard, i, to, e); if (a > best) { second = best; best = a; begin = i; end = e; } else second = std::max(second, a); }
            if (best >= need && best >= second + margin && end > begin + 1) { at = end; first = begin; leap = -1; used = all; hits++; return true; }
        }
        if (stay) { leap = -1; if (on.end == at) { first = std::min(at, on.begin); hits++; return true; } }
        return false;
    }
};
}
