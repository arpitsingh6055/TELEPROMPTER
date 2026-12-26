// Puts one long text on the slides it belongs to. People write a talk in one piece, in Word or with an assistant, and then have to carry it
// to the slides one by one. No Windows in here, so that it can be tested anywhere.
//
// The ways, from certain to a guess: "Slide 3" in the text; the names of the slides; lines like ---; as many headings, numbers or paragraphs
// as there are slides; and at last what each paragraph and each slide are about, in order, with an even spread where nothing matches.
#pragma once
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace split {
struct Slide { std::wstring name, text; };      // text: the words on the slide
struct Part { int slide; std::wstring text; };      // slide: from 0
struct Result { std::vector<Part> parts; bool sure = false; };
enum { MOST = 400 };

inline bool blank(const std::wstring& t) { return t.find_first_not_of(L" \t\r\n\x00a0") == std::wstring::npos; }
inline std::wstring trim(const std::wstring& t, const wchar_t* what = L" \t\r\n\x00a0") { size_t a = t.find_first_not_of(what); return a == std::wstring::npos ? L"" : t.substr(a, t.find_last_not_of(what) + 1 - a); }
inline std::vector<std::wstring> lines(const std::wstring& t) {
    std::vector<std::wstring> v; std::wstring l; for (size_t i = 0; i < t.size(); i++) if (t[i] == L'\n' || t[i] == L'\r' || t[i] == L'\v') { if (t[i] == L'\r' && i + 1 < t.size() && t[i + 1] == L'\n') i++; v.push_back(l); l.clear(); } else l += t[i];
    v.push_back(l); return v;
}
inline wchar_t lowered(wchar_t c) { return c < 128 ? (c >= L'A' && c <= L'Z' ? c + 32 : c) : (wchar_t)std::towlower(c); }
inline bool letter(wchar_t c) { return c > 127 ? c != 0xa0 && !(c >= 0x2000 && c <= 0x206f) : (c >= L'0' && c <= L'9') || (lowered(c) >= L'a' && lowered(c) <= L'z'); }
inline std::vector<std::wstring> words(const std::wstring& t) { std::vector<std::wstring> v; std::wstring w; for (wchar_t c : t + L" ") if (letter(c)) w += lowered(c); else if (c != L'\'' && c != 0x2019 && !w.empty()) { v.push_back(w); w.clear(); } return v; }
inline std::wstring key(const std::wstring& t) { std::wstring k; for (auto& w : words(t)) k += w + L" "; return k; }
// The signs that assistants and Markdown put around words. They would be read aloud.
inline std::wstring plain(std::wstring l) {
    for (size_t p; (p = l.find(L"**")) != std::wstring::npos;) l.erase(p, 2); for (size_t p; (p = l.find(L"__")) != std::wstring::npos;) l.erase(p, 2);
    size_t a = l.find_first_not_of(L" \t"); if (a != std::wstring::npos && l[a] == L'>') l.erase(0, a + 1); a = l.find_first_not_of(L" \t"); if (a != std::wstring::npos && l[a] == L'*' && a + 1 < l.size() && l[a + 1] == L' ') l[a] = L'-'; return l;
}
inline bool rule(const std::wstring& l) { std::wstring t = trim(l); return t.size() >= 3 && t.find_first_not_of(t[0]) == std::wstring::npos && std::wstring(L"-_=*\x2014\x2013").find(t[0]) != std::wstring::npos; }
inline std::wstring bare(const std::wstring& l) { return trim(plain(l), L" \t#*_-:\x2013\x2014\x2022\x00a0"); }
// "Slide 3", "## Slide 3: Results", "[Slide 3]", "Slide #3 - Results". Not "Slide 3 shows the results", which is speech.
inline int marker(const std::wstring& line, std::wstring& rest) {
    std::wstring l = trim(plain(line), L" \t#*_[(\x00a0"); size_t a = 0; for (const wchar_t* w : {L"slides", L"slide", L"pages", L"page", L"\x092a\x0947\x091c", L"\x0938\x094d\x0932\x093e\x0907\x0921", L"folie", L"diapositiva", L"diapositive"}) { size_t n = std::wstring(w).size(); bool same = l.size() > n; for (size_t i = 0; same && i < n; i++) same = lowered(l[i]) == w[i]; if (same) { a = n; break; } }
    if (!a) return 0; bool spaced = false; while (a < l.size() && (l[a] == L' ' || l[a] == L'#' || l[a] == 0xa0)) { a++; spaced = true; } (void)spaced; int n = 0, digits = 0; while (a < l.size() && l[a] >= L'0' && l[a] <= L'9' && digits < 4) { n = n * 10 + l[a++] - L'0'; digits++; } if (!digits) return 0;
    auto dash = [](wchar_t c) { return c == L'-' || c == 0x2013 || c == 0x2014; }; size_t c = a; auto skip = [&] { while (c < l.size() && (l[c] == L' ' || l[c] == 0xa0)) c++; }; skip(); if (c < l.size() && dash(l[c])) { c++; skip(); const size_t d = c; while (c < l.size() && l[c] >= L'0' && l[c] <= L'9') c++; if (c > d && (c == l.size() || std::wcschr(L":.)]|", l[c]))) a = c; }      // Slides 3-4: they belong to the first of them. But "Slide 3 - 5 reasons" is speech after the dash
    size_t b = a; while (b < l.size() && (l[b] == L' ' || l[b] == 0xa0)) b++; if (b < l.size() && !dash(l[b]) && !std::wcschr(L":.)]|(", l[b])) return 0; while (b < l.size() && (l[b] == L' ' || l[b] == 0xa0 || dash(l[b]) || std::wcschr(L":.)]|", l[b]))) b++; rest = trim(l.substr(b), L" \t\x00a0"); return n;
}
inline bool title(const std::wstring& t, const std::wstring& name) {      // the rest of a "Slide 3: ..." line is the name of the slide, or already the first thing to say
    if (t.empty() || (!name.empty() && key(t) == key(name))) return true; wchar_t e = t.back(); return words(t).size() <= 9 && e != L'.' && e != L'!' && e != L'?' && e != L',' && e != 0x964;
}
inline std::wstring tidy(const std::vector<std::wstring>& v, size_t a, size_t b) {      // the lines a..b, without labels such as "Speaker notes:"
    std::wstring t; int gap = 0; for (size_t i = a; i < b; i++) {
        if (rule(v[i])) continue; std::wstring l = plain(v[i]); if (rule(l)) continue; std::wstring k = bare(l); size_t c = k.find(L':'); std::wstring head = key(k.substr(0, c)); if (head == L"speaker notes " || head == L"notes " || head == L"speaker note " || head == L"script " || head == L"talking points " || head == L"what to say ") { if (c == std::wstring::npos || blank(k.substr(c + 1))) { if (words(k).size() <= 3) continue; } else l = trim(k.substr(c + 1)); }
        size_t h = l.find_first_not_of(L" \t"); if (h != std::wstring::npos && l[h] == L'#') l = trim(l, L" \t#"); if (blank(l)) { gap++; continue; } if (!t.empty()) t += gap ? L"\n\n" : L"\n"; gap = 0; size_t e = l.find_last_not_of(L" \t"); t += l.substr(0, e + 1);
    } return t;
}
inline Result keep(std::vector<Part> v, bool sure) { Result r; r.sure = sure; for (auto& p : v) if (!blank(p.text)) { auto had = std::find_if(r.parts.begin(), r.parts.end(), [&](const Part& q) { return q.slide == p.slide; }); if (had != r.parts.end()) had->text += L"\n\n" + p.text; else r.parts.push_back(std::move(p)); } std::stable_sort(r.parts.begin(), r.parts.end(), [](const Part& a, const Part& b) { return a.slide < b.slide; }); if (r.parts.size() < 2) r.parts.clear(); return r; }

inline Result byMeaning(const std::vector<std::wstring>& v, const std::vector<Slide>& slides) {
    std::vector<std::wstring> par; std::wstring now; for (auto& l : v) if (blank(l)) { if (!now.empty()) par.push_back(now); now.clear(); } else now += (now.empty() ? L"" : L"\n") + plain(l); if (!now.empty()) par.push_back(now);
    const int n = (int)slides.size(); std::vector<bool> joined; if ((int)par.size() < n) {      // too few paragraphs: go by lines, and then by sentences
        std::vector<std::wstring> w; for (auto& p : par) for (auto& l : lines(p)) w.push_back(l); if ((int)w.size() >= n) par = w; else { par.clear(); for (auto& p : w) { std::wstring s; for (size_t i = 0; i < p.size(); i++) { s += p[i]; if ((std::wcschr(L".!?", p[i]) || p[i] == 0x964) && (i + 1 == p.size() || p[i + 1] == L' ')) { par.push_back(trim(s)); s.clear(); } } if (!blank(s)) par.push_back(trim(s)); } }
    }
    const int m = (int)par.size(); if (m < 2 || n < 2 || m > 3000) return {}; auto stem = [](std::wstring w) { if (w.size() > 6) w.resize(6); return w; };
    std::vector<std::set<std::wstring>> on(n); std::map<std::wstring, int> seen; for (int s = 0; s < n; s++) { for (auto& w : words(slides[s].name + L" " + slides[s].text)) if (w.size() > 3 || (w[0] >= L'0' && w[0] <= L'9')) on[s].insert(stem(w)); for (auto& w : on[s]) seen[w]++; }
    std::vector<double> best(n, 0), next(n); std::vector<std::vector<int>> from(m, std::vector<int>(n)); std::vector<double> len(m); double all = 0, at = 0; for (int i = 0; i < m; i++) all += len[i] = (double)words(par[i]).size() + 1;
    for (int i = 0; i < m; i++) {
        std::set<std::wstring> mine; for (auto& w : words(par[i])) mine.insert(stem(w)); const double mid = (at + len[i] / 2) / all; at += len[i]; double top = -1e9; int who = 0;
        for (int s = 0; s < n; s++) { double fit = 0; for (auto& w : mine) if (on[s].count(w)) fit += std::log((n + 1.) / seen[w]); fit = std::min(fit, 6.) - 2.2 * std::fabs(mid - (s + .5) / n) * std::min(n, 8) / 2; if (i == 0) { next[s] = fit; from[i][s] = s; continue; } double b = best[s] + (s ? 0 : 0); if (b > top) { top = b; who = s; } next[s] = top + fit; from[i][s] = who; }
        best = next;
    }
    int s = (int)(std::max_element(best.begin(), best.end()) - best.begin()); std::vector<Part> r(m); for (int i = m; i--;) { r[i] = {s, par[i]}; s = from[i][s]; } return keep(r, false);
}

// One text for many slides: which part goes where. Empty when the text is for one slide. here: the slide that is open, from 0.
inline Result talk(const std::wstring& text, const std::vector<Slide>& slides, int here = 0, bool guess = false) {
    const int n = (int)slides.size(); if (n < 2 || n > MOST) return {}; auto v = lines(text); std::vector<Part> r; std::wstring rest;
    struct Cut { size_t line; int slide; std::wstring first; }; std::vector<Cut> cuts;
    auto take = [&](bool sure) { std::vector<Part> p; for (size_t i = 0; i < cuts.size(); i++) { std::wstring t = tidy(v, cuts[i].line + 1, i + 1 < cuts.size() ? cuts[i + 1].line : v.size()); p.push_back({cuts[i].slide, cuts[i].first.empty() ? t : cuts[i].first + (t.empty() ? L"" : L"\n" + t)}); }
        std::wstring lead = tidy(v, 0, cuts[0].line); size_t many = words(lead).size(); if (many > 25 || (many && lead.back() != L':' && (many > 3 || std::wcschr(L".!?", lead.back())))) p.insert(p.begin(), {0, lead}); return keep(p, sure); };      // "Here are your notes:" is not speech, but nothing longer is lost
    for (size_t i = 0; i < v.size(); i++) if (int k = marker(v[i], rest)) if (k <= n) cuts.push_back({i, k - 1, title(rest, slides[k - 1].name) ? L"" : rest});
    if (cuts.size() > 1) return take(true); cuts.clear();
    { int from = 0; for (size_t i = 0; i < v.size(); i++) { std::wstring k = key(bare(v[i])); if (k.empty()) continue; std::wstring u = k; size_t d = u.find_first_not_of(L"0123456789"); if (d && d != std::wstring::npos && u[d] == L' ') u = u.substr(d + 1); for (int s = from; s < n; s++) { std::wstring t = key(slides[s].name); if (!t.empty() && (t == k || t == u)) { cuts.push_back({i, s, L""}); from = s + 1; break; } } } }      // the names of the slides, in their order
    if (cuts.size() > 1 && (int)cuts.size() * 2 >= n) return take(true); cuts.clear();
    { std::vector<Part> p; size_t a = 0; int cut = 0; for (size_t i = 0; i <= v.size(); i++) if (i == v.size() || rule(v[i])) { if (i < v.size()) cut++; std::wstring t = tidy(v, a, i); if (!t.empty()) p.push_back({0, t}); a = i + 1; } if (p.size() > 2 && p[0].text.back() == L':' && words(p[0].text).size() <= 25) p.erase(p.begin()); if (cut && p.size() > 1) { int from = (int)p.size() == n || here + (int)p.size() > n ? 0 : here; if (from + (int)p.size() <= n) { for (auto& q : p) q.slide = from++; return keep(p, true); } } }
    for (int way = 0; way < 2; way++) {      // as many headings, or numbers, as there are slides
        for (size_t i = 0; i < v.size(); i++) { std::wstring l = trim(plain(v[i])); if (way == 0 && !l.empty() && l[0] == L'#' && l.find_first_not_of(L'#') != std::wstring::npos && l[l.find_first_not_of(L'#')] == L' ') cuts.push_back({i, (int)cuts.size(), L""}); if (way == 1) { size_t d = l.find_first_not_of(L"0123456789"); if (d && d != std::wstring::npos && d < 4 && (l[d] == L'.' || l[d] == L')') && !(d + 1 < l.size() && l[d + 1] >= L'0' && l[d + 1] <= L'9') && std::stoi(l.substr(0, d)) == (int)cuts.size() + 1) { std::wstring q = trim(l.substr(d + 1)); cuts.push_back({i, (int)cuts.size(), q}); } } }
        if ((int)cuts.size() == n) return take(true); cuts.clear();
    }
    { std::vector<Part> p; size_t a = 0; for (size_t i = 0; i <= v.size(); i++) if (i == v.size() || blank(v[i])) { std::wstring t = tidy(v, a, i); if (!t.empty()) p.push_back({(int)p.size(), t}); a = i + 1; } if ((int)p.size() == n && words(text).size() > (size_t)n * 6) return keep(p, false); }
    return guess && words(text).size() > 40 ? byMeaning(v, slides) : Result{};
}

// A first draft from the words on the slide: the largest lines, in the order they are read. size: of the letters.
struct Words { std::wstring text; float size, top, left; };
inline std::wstring nameOf(const std::vector<Words>& v) {      // a slide without a title is known by its largest words
    const Words* b = nullptr; for (auto& w : v) { size_t n = words(w.text).size(); if (!n || (n == 1 && w.text.size() < 3)) continue; if (!b || w.size > b->size + .5f || (std::fabs(w.size - b->size) <= .5f && w.top < b->top)) b = &w; }
    if (!b) return L""; std::wstring t; for (auto& l : lines(b->text)) if (!blank(l)) t += (t.empty() ? L"" : L" ") + trim(l); if (t.size() > 60) { size_t c = t.rfind(L' ', 57); t = t.substr(0, c == std::wstring::npos ? 57 : c) + L"\x2026"; } return t;
}
inline std::wstring draft(const std::vector<Words>& from, const std::wstring& name, size_t most = 8) {
    struct L { std::wstring t; float size, top, left; int i; }; std::vector<L> v; std::set<std::wstring> had = {key(name)}; int i = 0;
    for (auto& w : from) for (auto& l : lines(w.text)) { std::wstring t = trim(l, L" \t\x00a0\x2022-\x2013"); auto k = key(t); if (words(t).size() < 2 || !had.insert(k).second) continue; if (t.size() > 180) { size_t c = t.rfind(L' ', 177); t = t.substr(0, c == std::wstring::npos ? 177 : c) + L"\x2026"; } v.push_back({t, w.size, w.top, w.left, i++}); }
    if (v.size() > most) { std::stable_sort(v.begin(), v.end(), [](const L& a, const L& b) { return a.size > b.size; }); v.resize(most); }
    std::stable_sort(v.begin(), v.end(), [](const L& a, const L& b) { return std::fabs(a.top - b.top) > 12 ? a.top < b.top : a.left != b.left ? a.left < b.left : a.i < b.i; });
    std::wstring t; for (auto& l : v) t += (t.empty() ? L"- " : L"\n- ") + l.t; return t;
}
}
