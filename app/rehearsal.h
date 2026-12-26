// What happened from the first press of Play to the last line: how long each section took, and how that compares with the plan and
// with the run before. It is kept in memory only, and is gone when the app closes. No windows in here, so that a test can run it.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace rehearsal {
struct Run {
    int no = 0, words = 0; bool points = false, skipped = false; double total = 0; std::vector<double> at; std::vector<std::wstring> names;      // at[0]: before the first section. skipped: somebody went to another place in the text, so its words say nothing about the pace
    double pace() const { return points || skipped || words < 20 || total < 10 ? 0 : words / total * 60; }      // words a minute that were really spoken, or 0 where that is not known
    bool like(const Run& o) const { return names == o.names && std::abs(words - o.words) * 10 <= std::max(words, o.words); }      // still the same talk, though some words may have changed
};
inline Run now, last, before; inline float expected = -1; inline int version = -1, count = 0;
inline void begin() { now = {}; expected = -1; }
inline void forget() { begin(); last = before = {}; }      // another script
// Told on every turn: where the text is before and after it moved by itself. lines: how much of the whole a few lines are.
inline void tick(double dt, int section, int sections, float from, float to, float lines, int layout) {
    if (!now.no) now.no = ++count; if (layout != version) { version = layout; expected = -1; }      // laid out anew, for example in another size: the same line is somewhere else
    if ((expected >= 0 && std::fabs(from - expected) > lines) || std::fabs(to - from) > lines) now.skipped = true; expected = to;
    now.at.resize(sections + 1); now.at[std::clamp(section + 1, 0, sections)] += dt; now.total += dt;
}
inline bool end(int words, bool points, std::vector<std::wstring> names) {      // true: there is something to show
    if (!now.no || now.total < 10) return false; now.words = words; now.points = points; now.names = std::move(names); now.at.resize(now.names.size() + 1);
    if (last.no != now.no) before = last.no && last.like(now) ? last : Run{}; last = now; return true;      // going on after the end is still the same run
}
inline double change(int i) { return before.no && before.at.size() == last.at.size() ? last.at[i] - before.at[i] : 0; }
}
