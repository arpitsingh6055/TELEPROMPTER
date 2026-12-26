// The panels for the scripts that are kept, for how the last run went, and for the shortcuts. The data is in library.h and rehearsal.h.
#pragma once
static std::wstring clock(double s);

static float keyCap(const std::wstring& t, float x, float cy, float strength, bool taken = false) {      // one key of the keyboard. taken: another app has it
    const float kw = std::max(20.f, wideOf(t, fSmall.Get()) + 12); auto r = D2D1::RectF(x, cy - 10, x + kw, cy + 10); dc->FillRoundedRectangle(round(D2D1::RectF(r.left, r.top + 1.5f, r.right, r.bottom + 1.5f), 5), fg(.10f * strength)); dc->FillRoundedRectangle(round(r, 5), fg(.14f * strength)); if (taken) dc->DrawRoundedRectangle(round(r, 5), ink(warn()), 1.4f);
    fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); label(t, fSmall.Get(), r, taken ? ink(warn()) : fg(strength)); fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); return r.right;
}

// ---------- my scripts ----------
static const float LIB_HEAD = 40, LIB_ROW = 32;
static int libraryFit(float bottom) { return std::clamp((int)((bottom - panelTop() - LIB_HEAD - 10) / LIB_ROW), 1, std::max(1, std::min((int)library::all.size(), SCRIPT31 - SCRIPT0 + 1))); }
static float libraryEnd(float bottom) { return panelTop() + LIB_HEAD + LIB_ROW * libraryFit(bottom) + 10; }
static void drawLibrary(float w, float bottom) {
    const float hy = panelTop() + LIB_HEAD / 2; const int n = (int)library::all.size(), fit = libraryFit(bottom); library::top = std::clamp(library::top, 0, std::max(0, n - fit));
    { Rise a(0); const float pw = 100, x = w - PAD + 4 - pw; pill(LIBNEW, L"New script", x, hy, pw); label(!library::ready && !n ? L"Looking for your scripts" : !n ? L"Nothing here yet. What you write or paste is kept here by itself" : std::to_wstring(n) + (n == 1 ? L" script" : L" scripts") + L", kept on this PC only. Press one to open it", fUi.Get(), D2D1::RectF(PAD, hy - 14, x - 10, hy + 14), fg(.86f)); }
    float y = panelTop() + LIB_HEAD; const ULONGLONG now = GetTickCount64();
    for (int i = library::top; i < std::min(n, library::top + fit); i++, y += LIB_ROW) {
        Rise a(1 + i - library::top); auto& s = library::all[i]; const int row = i - library::top; const float cy = y + LIB_ROW / 2; const bool on = isOpen(s), ask = library::armed == i && now - library::armedAt < 5000;
        const float right = w - PAD + 4, side = on ? 0.f : ask ? 172.f : 30.f, end = right - side - (on || ask ? 0 : 4), column = right - 34; auto r = D2D1::RectF(PAD - 8, y + 1, end, y + LIB_ROW - 1); if (!on) listRow((Id)(SCRIPT0 + row), r); else dc->FillRoundedRectangle(round(D2D1::RectF(r.left, r.top, right, r.bottom), 9), fg(.07f));
        { auto q = D2D1::RectF(PAD, cy - 9, PAD + 15, cy + 9); dc->FillRoundedRectangle(round(q, 4), on ? fill(q) : ink(mix(VIOLET[0], VIOLET[1], .55f))); for (int k = 0; k < 3; k++) dc->FillRectangle(D2D1::RectF(q.left + 3.5f, q.top + 5 + k * 3.5f, q.right - (k == 2 ? 6.5f : 3.5f), q.top + 6.3f + k * 3.5f), on ? ink(T.onFill) : ink(1, 1, 1, .95f)); }
        const std::wstring size = s.points ? std::to_wstring(s.points) + (s.points == 1 ? L" point" : L" points") : std::to_wstring(s.words) + (s.words == 1 ? L" word, " : L" words, ") + clock(s.words / A.wpm * 60); const float dateW = 104, sizeW = 128, d = (ask ? end : column) - 8 - (ask ? 0 : dateW), z = d - (ask ? 0 : sizeW);
        label(s.title, fUi.Get(), D2D1::RectF(PAD + 26, y, z - 10, y + LIB_ROW), fg(on ? 1.f : .95f)); if (!ask) { label(size, fSmall.Get(), D2D1::RectF(z, y, d - 6, y + LIB_ROW), fg(.80f)); trailing(on ? L"Open now" : library::dayOf(s.when), D2D1::RectF(d, y, on ? right - 10 : end - 8, y + LIB_ROW), on ? ink(good()) : fg(.80f)); }
        if (ask) { const Id id = (Id)(DROP0 + row); auto q = D2D1::RectF(right - 168, y + 3, right, y + LIB_ROW - 3); A.hits.push_back({id, q}); Place p(scaled(1 - .06f * pressed(id), mid(q))); dc->FillRoundedRectangle(round(q, 13), ink(.80f, .14f, .13f)); label(L"Press again to delete", fUiBold.Get(), q, ink(1, 1, 1)); }
        else if (!on) iconButton((Id)(DROP0 + row), L"\uE74D", right - 30, cy, 30, false, .74f);
    }
    if (fit < n) { const float h = fit * LIB_ROW, k = h / n; dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(w - 18, y - h + k * library::top, w - 15, y - h + k * (library::top + fit)), 1.5f, 1.5f), fg(.40f)); }
}

// ---------- how the last run went ----------
static const float RUN_HEAD = 58, RUN_ROW = 26;
static std::vector<int> runRows() { std::vector<int> v; auto& r = rehearsal::last; if (r.names.size() > 1 || (r.at.size() && r.names.size() && r.at[0] >= 1)) for (int i = 0; i < (int)r.at.size(); i++) if (i || r.at[i] >= 1) v.push_back(i); return v; }
static int runFit(int n, float bottom) { return std::clamp((int)((bottom - panelTop() - RUN_HEAD - 14) / RUN_ROW), n ? 1 : 0, n); }
static float runEnd(float bottom) { const int n = (int)runRows().size(); return panelTop() + RUN_HEAD + RUN_ROW * runFit(n, bottom) + (n ? 14 : 6); }
static std::vector<int> wholeSeconds(const std::vector<int>& rows) {      // whole seconds that add up to the time in the title: what is left over goes to the rows that lost most by rounding
    auto& r = rehearsal::last; std::vector<int> v; std::vector<std::pair<double, int>> lost; int left = (int)r.total; for (int i : rows) { v.push_back((int)r.at[i]); left -= v.back(); lost.push_back({r.at[i] - v.back(), (int)v.size() - 1}); }
    std::sort(lost.rbegin(), lost.rend()); for (auto& l : lost) if (left-- > 0) v[l.second]++; return v;
}
static std::wstring seconds(double s) { s = std::fabs(s); return s < 59.5 ? std::to_wstring((int)std::lround(s)) + L" s" : clock(s + .5); }
static void drawRun(float w, float bottom) {
    auto& r = rehearsal::last; const float y0 = panelTop(), cy = y0 + 28; const double pace = r.pace(); float x = w - PAD + 6;
    { Rise a(0); x -= 32; iconButton(RUN, L"\uE711", x, cy, 32, false, .80f); x -= 100; auto g = D2D1::RectF(x, cy - 15, x + 92, cy + 15); A.hits.push_back({AGAIN, g}); { Place p(scaled(1 - .06f * pressed(AGAIN), mid(g))); prominent(AGAIN, g); label(L"Go again", fUiBold.Get(), g, ink(T.onFill)); }
        if (pace >= WPM_MIN && pace <= WPM_MAX && std::fabs(pace - A.wpm) >= 5) { const std::wstring t = L"Use " + std::to_wstring((int)std::lround(pace)) + L" wpm"; const float pw = wideOf(t, fUiBold.Get()) + 26; x -= pw + 8; pill(PACE, t.c_str(), x, cy, pw); }
        const double over = r.total - A.length * 60; std::wstring head = clock(r.total) + L" in all"; if (A.length >= 1) head += std::fabs(over) < 5 ? L", right on your " + std::to_wstring((int)A.length) + L" min" : L", " + seconds(over) + (over > 0 ? L" over your " : L" under your ") + std::to_wstring((int)A.length) + L" min";
        std::wstring more; if (pace > 0) more = std::to_wstring((int)std::lround(pace)) + L" words a minute"; else if (r.points) more = L"Spoken from points"; else if (r.skipped) more = L"You moved around, so no words a minute";
        if (rehearsal::before.no) { const double d = r.total - rehearsal::before.total; more += (more.empty() ? L"" : L". ") + (std::fabs(d) < 2 ? std::wstring(L"As long as the run before") : seconds(d) + (d > 0 ? L" longer than before" : L" shorter than before")); }
        fNotice->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); fNotice->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); label(head, fNotice.Get(), D2D1::RectF(PAD, y0 + 4, x - 10, y0 + 30), A.length >= 1 && over >= 5 ? ink(warn()) : fg(1)); fNotice->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); fNotice->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        label(more, fUi.Get(), D2D1::RectF(PAD, y0 + 29, x - 10, y0 + 51), fg(.84f)); }
    const auto rows = runRows(); const auto whole = wholeSeconds(rows); const int n = (int)rows.size(), fit = runFit(n, bottom); A.runTop = std::clamp(A.runTop, 0, n - fit); double most = 1; for (int i : rows) most = std::max(most, r.at[i]);
    const bool compared = rehearsal::before.no && rehearsal::before.at.size() == r.at.size(); const float left = PAD + std::min(230.f, (w - 2 * PAD) * .34f), right = w - PAD - (compared ? 116.f : 58.f); float y = y0 + RUN_HEAD;
    for (int k = A.runTop; k < A.runTop + fit; k++, y += RUN_ROW) {
        Rise a(1 + k - A.runTop); const int i = rows[k]; const float my = y + RUN_ROW / 2; label(i ? r.names[i - 1].empty() ? L"Section " + std::to_wstring(i) : r.names[i - 1] : std::wstring(L"Before the first section"), fUi.Get(), D2D1::RectF(PAD, y, left - 12, y + RUN_ROW), fg(.94f));
        auto t = D2D1::RectF(left, my - 4, right, my + 4); dc->FillRoundedRectangle(round(t, 4), fg(.10f)); const float wide = (float)(r.at[i] / most) * (t.right - t.left) * arrives(2 + k - A.runTop); if (wide > .5f) { auto done = D2D1::RectF(t.left, t.top, t.left + std::max(8.f, wide), t.bottom); dc->FillRoundedRectangle(round(done, 4), fill(t)); }
        trailing(clock(whole[k]), D2D1::RectF(right + 6, y, right + 54, y + RUN_ROW), fg(.96f)); if (compared) { const double d = rehearsal::change(i); trailing(std::fabs(d) < 1 ? L"same" : (d > 0 ? L"+" : L"\u2212") + seconds(d), D2D1::RectF(right + 58, y, w - PAD, y + RUN_ROW), fg(.80f)); }
    }
    if (fit < n) { const float h = fit * RUN_ROW, k = h / n; dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(w - 20, y - h + k * A.runTop, w - 17, y - h + k * (A.runTop + fit)), 1.5f, 1.5f), fg(.40f)); }
}

// ---------- the shortcuts ----------
static void drawKeys(float w) {
    struct Key { int id, id2; const wchar_t *k, *k2, *does; }; static const Key all[12] = {{1, 0, L"Space", nullptr, L"play or pause"}, {2, 3, L"\x2191", L"\x2193", L"line or point"}, {10, 9, L"PgUp", L"PgDn", L"section"}, {6, 0, L"R", nullptr, L"back to the start"}, {12, 0, L"V", nullptr, L"follow my voice"}, {15, 0, L"M", nullptr, L"microphone"},
        {7, 8, L"+", L"\u2212", L"text size"}, {11, 0, L"C", nullptr, L"under the camera"}, {14, 0, L"W", nullptr, L"write"}, {13, 0, L"N", nullptr, L"PowerPoint notes"}, {4, 0, L"L", nullptr, L"lock, unlock"}, {5, 0, L"H", nullptr, L"hide, show"}};
    bool taken = false; if (A.globalHotkeys) for (int i = 1; i < 16; i++) taken |= !have[i]; const float hy = panelTop() + 17, col = (w - 2 * PAD) / 3;
    { Rise a(0); iconButton(KEYS, L"\uE711", w - PAD - 26, hy, 32, false, .80f); label(!A.globalHotkeys ? L"Shortcuts are off. While the window is locked or hidden, Ctrl+Alt+L and H still bring it back" : taken ? L"Hold Ctrl and Alt, in any app. The ones with a coloured frame belong to another app on this PC" : L"Hold Ctrl and Alt and press one of these, whichever app you are in", fUi.Get(), D2D1::RectF(PAD, hy - 14, w - PAD - 32, hy + 14), taken ? ink(warn()) : fg(.86f)); }
    for (int i = 0; i < 12; i++) {
        auto& k = all[i]; Rise a(1 + i / 3); const float cy = panelTop() + 34 + 27 * (i / 3) + 13; float x = PAD + col * (i % 3); const float s = A.globalHotkeys ? 1.f : .55f;
        x = keyCap(k.k, x, cy, s, A.globalHotkeys && !have[k.id]); if (k.k2) x = keyCap(k.k2, x + 4, cy, s, A.globalHotkeys && !have[k.id2]); label(k.does, fUi.Get(), D2D1::RectF(x + 8, cy - 13, PAD + col * (i % 3 + 1) - 4, cy + 13), fg(.90f * s));
    }
}
