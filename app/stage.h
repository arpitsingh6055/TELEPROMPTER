// The stage: the coloured part at the left of a large window. It shows which section of the talk this is, with a title, a colour and an
// object of its own, and plays the change from one section to the next. Nothing on it moves at any other time, and nothing on it ever
// covers the script. Part of teleprompter.cpp, which includes it after the drawing helpers. Coordinates: 0 is where the script starts, so the stage is at the left of 0.
#pragma once

enum Art { MIC_ART, STACK_ART, BUBBLE_ART, COIL_ART, FLAG_ART, PENCIL_ART, PAGE_ART, CLIP_ART, DECK_ART, ARTS };      // resources: 200 + n is the large picture, 220 + n the small one
static ComPtr<ID2D1Bitmap1> artBig[ARTS], artSmall[ARTS]; static bool artTried[2][ARTS];
static ID2D1Bitmap1* art(int n, bool big) {
    if (n < 0) return nullptr; auto& b = (big ? artBig : artSmall)[n]; bool& tried = artTried[big][n]; if (b || tried) return b.Get(); tried = true;
    HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW((big ? 200 : 220) + n), RT_RCDATA); if (!found) return nullptr;      // without the pictures everything still works
    HGLOBAL loaded = LoadResource(nullptr, found); void* data = loaded ? LockResource(loaded) : nullptr; if (!data) return nullptr;
    static const GUID factory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}}, premultiplied = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};
    ComPtr<IWICImagingFactory> f; ComPtr<IWICStream> s; ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> c;
    if (FAILED(CoCreateInstance(factory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) || FAILED(f->CreateStream(&s)) || FAILED(s->InitializeFromMemory((BYTE*)data, SizeofResource(nullptr, found)))
        || FAILED(f->CreateDecoderFromStream(s.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &frame)) || FAILED(f->CreateFormatConverter(&c))
        || FAILED(c->Initialize(frame.Get(), premultiplied, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return nullptr;
    dc->CreateBitmapFromWicBitmap(c.Get(), nullptr, &b); return b.Get();
}
static ComPtr<ID2D1RadialGradientBrush> spill;      // the light beside the block
static void dropArt() { spill.Reset(); for (auto& p : D.pics) p.second.b.Reset(); for (auto& b : artBig) b.Reset(); for (auto& b : artSmall) b.Reset(); memset(artTried, 0, sizeof artTried); }
static int deckSlide();
static ID2D1Bitmap1* slidePicture(int slide) {      // the slide as PowerPoint draws it
    if (slide < 1 || slide > (int)D.cards.size()) return nullptr; auto f = D.pics.find(D.cards[slide - 1].id); if (f == D.pics.end()) return nullptr; auto& p = f->second;
    if (!p.b && !p.px.empty()) dc->CreateBitmap(D2D1::SizeU(p.w, p.h), p.px.data(), p.w * 4, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), &p.b); return p.b.Get();
}
static void drawSlidePicture(ID2D1Bitmap1* b, D2D1_RECT_F r, float k) {      // the whole slide, inside r, with round corners
    auto z = b->GetSize(); const float f = std::min((r.right - r.left) / z.width, (r.bottom - r.top) / z.height), w = z.width * f / 2, h = z.height * f / 2; auto c = mid(r); r = D2D1::RectF(c.x - w, c.y - h, c.x + w, c.y + h);
    ComPtr<ID2D1BitmapBrush1> q; if (FAILED(dc->CreateBitmapBrush(b, D2D1::BitmapBrushProperties1(D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_CLAMP, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC), D2D1::BrushProperties(ga, D2D1::Matrix3x2F::Scale(f, f) * D2D1::Matrix3x2F::Translation(r.left, r.top)), &q))) return; dc->FillRoundedRectangle(round(r, k), q.Get());
}
static void drawArt(int n, bool big, D2D1_POINT_2F c, float size, float strength = 1) {
    auto r = D2D1::RectF(c.x - size / 2, c.y - size / 2, c.x + size / 2, c.y + size / 2); if (auto b = art(n, big)) dc->DrawBitmap(b, &r, ga * strength, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
}

struct Palette { Rgb from, to, on, accLight, accDark; };      // the block from corner to corner, the text on it, and the accent in the script on light and on dark
static const Palette PALETTES[5] = {
    {{1, .843f, .369f, 1}, {.976f, .698f, .200f, 1}, {.165f, .110f, .020f, 1}, {.460f, .245f, 0, 1}, {1, .784f, .380f, 1}},
    {{1, .616f, .541f, 1}, {.957f, .388f, .310f, 1}, {.200f, .030f, .024f, 1}, {.600f, .110f, .066f, 1}, {1, .670f, .610f, 1}},
    {{.498f, .890f, .816f, 1}, {.130f, .722f, .643f, 1}, {.012f, .160f, .143f, 1}, {0, .360f, .305f, 1}, {.498f, .890f, .816f, 1}},
    {{.780f, .725f, 1, 1}, {.580f, .490f, .965f, 1}, {.080f, .040f, .240f, 1}, {.290f, .196f, .780f, 1}, {.780f, .735f, 1, 1}},
    {{1, .710f, .820f, 1}, {.945f, .460f, .640f, 1}, {.220f, .024f, .110f, 1}, {.600f, .070f, .335f, 1}, {1, .665f, .780f, 1}}};

struct Scene { int key = -1, art = 0, palette = 0; std::wstring number, name; bool operator==(const Scene& o) const { return key == o.key && name == o.name; } };
static int artOf(const Scene& s) { return s.key > 2000 && slidePicture(s.key - 2000) ? -1 : s.art; }      // the picture of the slide takes the place of the drawing
static int sectionNow() { readChapters(); int n = 0; for (size_t i = 0; i < chapters.size(); i++) if (chapters[i].first * A.layoutH <= A.target + A.size) n = (int)i; return n; }
static Scene sceneNow() {
    Scene s; if (concealed()) { s.key = 1001; s.art = MIC_ART; s.palette = 4; s.name = L"Not shown here"; return s; }
    if (A.writing && E_deck() && deckSlide()) { s.key = 2000 + deckSlide(); s.art = PENCIL_ART; s.palette = 3; wchar_t b[32]; swprintf(b, 32, L"%02d / %02d", deckSlide(), (int)D.cards.size()); s.number = b; s.name = nameOf(D.cards[deckSlide() - 1]); if (s.name.empty()) s.name = unitNo(deckSlide()); return s; }
    if (A.panel == WAITING) { s.key = 1002; s.art = STACK_ART; s.palette = 3; s.name = L"Opening your file"; return s; }
    if (A.writing) { s.key = 1000; s.art = PENCIL_ART; s.palette = 3; s.name = E_deck() ? L"Your points" : L"Write your script"; return s; }
    int i = sectionNow(); s.key = i; s.art = i % 5; s.palette = i % 5; if (chapters.empty()) { s.name = L"Your script"; return s; }
    wchar_t b[32]; swprintf(b, 32, L"%02d / %02d", i + 1, (int)chapters.size()); s.number = b; s.name = A.sections[chapters[i].second].name; if (A.slides) if (size_t k = s.name.find(L"   "); k < 5) s.name.erase(0, k + 3);      // the number is above it already
    if (s.name.empty()) s.name = A.slides ? unitNo(i + 1) : L"Your script"; return s;
}
struct Title { std::wstring of; float wide = 0; ComPtr<IDWriteTextLayout> thin, heavy; float thinH = 0, heavyH = 0, w = 0; };
static void setTitle(Title& t, const std::wstring& name, float wide) {      // the last word heavy, the ones before it thin
    if (t.of == name && t.wide == wide && t.heavy) return; t = {}; t.of = name; t.wide = wide; size_t cut = name.find_last_of(L' '); if (cut != std::wstring::npos && (name.size() - cut > 18 || cut + 1 == name.size())) cut = std::wstring::npos;
    auto make = [&](const std::wstring& s, DWRITE_FONT_WEIGHT weight, std::initializer_list<float> sizes, UINT32 lines, ComPtr<IDWriteTextLayout>& l, float& h) {
        for (float z : sizes) {
            ComPtr<IDWriteTextFormat> f; if (FAILED(dw->CreateTextFormat(uiFont.c_str(), brand.Get(), weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, z, L"", &f))) return;
            f->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, z * 1.12f, z * .92f); f->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP); l.Reset(); if (FAILED(dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), f.Get(), wide, z * 1.12f * lines + 1, &l))) return;
            ComPtr<IDWriteTextLayout1> one; if (SUCCEEDED(l.As(&one))) one->SetCharacterSpacing(0, -z * .025f, 0, {0, (UINT32)s.size()}); ComPtr<IDWriteInlineObject> dots; DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_WORD, 0, 0}; dw->CreateEllipsisTrimmingSign(f.Get(), &dots); l->SetTrimming(&trim, dots.Get());
            DWRITE_TEXT_METRICS m{}; l->GetMetrics(&m); FLOAT word = 0; l->DetermineMinWidth(&word); h = z * 1.12f * std::min(lines, m.lineCount); t.w = std::max(t.w, m.width); if (m.lineCount <= (z > 30 ? 1u : lines) && word <= wide) return;
        }
    };
    if (cut != std::wstring::npos) make(name.substr(0, cut), DWRITE_FONT_WEIGHT_EXTRA_LIGHT, {40, 34, 28, 23}, 3, t.thin, t.thinH);
    make(cut == std::wstring::npos ? name : name.substr(cut + 1), DWRITE_FONT_WEIGHT_EXTRA_BOLD, {50, 42, 34, 28, 22}, cut == std::wstring::npos ? 3 : 1, t.heavy, t.heavyH);
}

static struct { Scene now, was; Title title, old; ULONGLONG since = 0; int seen = 0; } G;
static float easeOut(float x) { x = 1 - std::clamp(x, 0.f, 1.f); return 1 - x * x * x * x; }
static float easeIn(float x) { x = std::clamp(x, 0.f, 1.f); return x * x * x; }
static float easeBoth(float x) { x = std::clamp(x, 0.f, 1.f); return x < .5f ? 4 * x * x * x : 1 - 4 * (1 - x) * (1 - x) * (1 - x); }
static float settle(float x) { return x <= 0 ? 0 : 1 - std::exp(-6.5f * x) * std::cos(7 * x); }      // arrives, goes a little too far, and comes back
static const float CHANGE = 1.5f;      // seconds until everything has come to rest
static float stageTime() { return !motion::on || !G.since ? 9.f : (GetTickCount64() - G.since) / 1000.f; }
static void stageColours() {      // before anything is drawn: the accent of the script follows the section
    if (!A.stage) { if (G.seen) { G.seen = 0; G.now = {}; G.since = 0; T.acc = aim().acc; T.fillA = aim().fillA; T.fillB = aim().fillB; T.onFill = aim().onFill; accVersion++; } return; }
    Scene s = sceneNow(); if (!(s == G.now)) { bool first = G.now.key < 0; G.was = first ? s : G.now; G.old = first ? Title{} : G.title; G.title = {}; G.now = s; G.since = first ? 0 : GetTickCount64(); } G.now.number = s.number; G.seen = 1;
    float t = stageTime(), k = easeBoth(t / .75f); if (t < CHANGE) motion::moving = true; const Palette &a = PALETTES[G.was.palette], &b = PALETTES[G.now.palette];
    Rgb want = mix(mix(a.accDark, b.accDark, k), mix(a.accLight, b.accLight, k), T.light), f0 = mix(a.from, b.from, k), f1 = mix(a.to, b.to, k);
    if (memcmp(&want, &T.acc, sizeof want) || memcmp(&f1, &T.fillB, sizeof f1)) { T.acc = want; T.fillA = f0; T.fillB = f1; T.onFill = mix(a.on, b.on, k); accVersion++; }
}
static ComPtr<ID2D1LinearGradientBrush> blockBrush(const Palette& p, float h, float x0) {
    D2D1_GRADIENT_STOP s[2] = {{0, p.from}, {1, p.to}}; ComPtr<ID2D1GradientStopCollection> c; ComPtr<ID2D1LinearGradientBrush> b; dc->CreateGradientStopCollection(s, 2, &c);
    if (c) dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(-x0, 0), D2D1::Point2F(-x0 * .25f, h)), c.Get(), &b); if (b) b->SetOpacity(ga); return b;
}
static void drawStageLight(float h, float bottom) {      // the colour of the block spills a little onto the paper beside it
    auto& b = spill; static int version = -1; Rgb c = T.fillB; const float x = STAGE * .10f, rx = 250, ry = 230, y = h - 150;
    if (!b || version != accVersion) { version = accVersion; D2D1_GRADIENT_STOP s[4]; const float at[] = {0, .35f, .7f, 1}, much[] = {1, .55f, .14f, 0}; for (int i = 0; i < 4; i++) { s[i] = {at[i], c}; s[i].color.a = much[i]; } ComPtr<ID2D1GradientStopCollection> g; dc->CreateGradientStopCollection(s, 4, &g); b.Reset(); if (g) dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(x, y), D2D1::Point2F(0, 0), rx, ry), g.Get(), &b); }
    if (!b) return; b->SetCenter(D2D1::Point2F(x, y)); b->SetOpacity(ga * mix(.26f, .40f, T.light)); dc->PushAxisAlignedClip(D2D1::RectF(-STAGE + 8, barEnd(), x + rx, h - 2), D2D1_ANTIALIAS_MODE_ALIASED); dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), rx, ry), b.Get()); dc->PopAxisAlignedClip(); (void)bottom;
}
static void drawTitle(const Scene& s, const Title& t, const Palette& p, float x, float y, float in, bool leaving) {      // each line is wiped on from the left, or away to the right
    auto line = [&](int i, float wide, float top, float tall, auto&& what) {
        float v = leaving ? easeOut(in) : easeOut(in - i * .12f); if (v <= .002f) return; auto r = leaving ? D2D1::RectF(x + wide * (1 - v), top - 4, x + wide + 4, top + tall + 8) : D2D1::RectF(x - 30, top - 4, x - 4 + (wide + 8) * v, top + tall + 8);
        dc->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); { Place q(D2D1::Matrix3x2F::Translation(leaving ? 0 : (1 - v) * -22, 0)); what(); } dc->PopAxisAlignedClip();
    };
    if (!s.number.empty()) { line(0, 90, y, 18, [&] { leading(s.number, D2D1::RectF(x, y, x + 120, y + 18), ink(p.on, .85f)); }); y += 24; }
    if (t.thin) { line(1, t.w + 6, y, t.thinH, [&] { dc->DrawTextLayout(D2D1::Point2F(x, y), t.thin.Get(), ink(p.on)); }); y += t.thinH; } if (t.heavy) line(2, t.w + 6, y, t.heavyH, [&] { dc->DrawTextLayout(D2D1::Point2F(x - 1, y), t.heavy.Get(), ink(p.on)); });
}
static void drawPath(float y, int now) {      // where this is on the way: the file, the words, play
    float x = -STAGE + 34; const wchar_t* all[] = {L"File", L"Your points", L"Play"}; fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    for (int i = 0; i < 3; i++) { auto c = D2D1::Point2F(x + 9, y); const bool done = i < now, on = i == now; dc->FillEllipse(D2D1::Ellipse(c, 9, 9), done ? ink(.18f, .72f, .42f) : on ? acc() : fg(.14f));
        if (done) { dc->DrawLine(D2D1::Point2F(c.x - 4, c.y), D2D1::Point2F(c.x - 1, c.y + 3.4f), ink(1, 1, 1), 1.7f, roundLine.Get()); dc->DrawLine(D2D1::Point2F(c.x - 1, c.y + 3.4f), D2D1::Point2F(c.x + 4.4f, c.y - 3), ink(1, 1, 1), 1.7f, roundLine.Get()); } else label(std::to_wstring(i + 1), fSmall.Get(), D2D1::RectF(c.x - 9, c.y - 10, c.x + 9, c.y + 10), on ? ink(tone({.08f, .05f, .16f, 1}, {1, 1, 1, 1})) : fg(.86f));
        const float tw = wideOf(all[i], fSmall.Get()); fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); label(all[i], fSmall.Get(), D2D1::RectF(x + 24, y - 11, x + 30 + tw, y + 11), fg(on ? 1.f : .84f)); fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); x += 24 + tw + 10; if (i < 2) { dc->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x + 16, y), done ? ink(.18f, .72f, .42f) : fg(.22f), 1.6f, roundLine.Get()); x += 26; } }
    fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
}
static void drawStage(float h) {
    const float x0 = STAGE, t = stageTime(), e = 2 - 0.f, bend = 9 * std::sin(std::clamp(t / .9f, 0.f, 1.f) * 3.1415927f); const Palette &a = PALETTES[G.was.palette], &b = PALETTES[G.now.palette];
    ComPtr<ID2D1PathGeometry> block; ComPtr<ID2D1GeometrySink> s; if (FAILED(d2f->CreatePathGeometry(&block)) || FAILED(block->Open(&s))) return; auto P = [](float x, float y) { return D2D1::Point2F(x, y); };
    s->BeginFigure(P(-x0, corner()), D2D1_FIGURE_BEGIN_FILLED); s->AddArc(D2D1::ArcSegment(P(-x0 + corner(), 0), D2D1::SizeF(corner(), corner()), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL)); s->AddLine(P(e - 62, 0));
    s->AddBezier({P(e - 22, 0), P(e + 2, 30), P(e - 1, 74)}); s->AddLine(P(e - 24 + bend, h - 158)); s->AddBezier({P(e - 28 + bend, h - 112), P(e - 54, h - 92), P(e - 96, h - 85)}); s->AddLine(P(-x0, h - 42)); s->EndFigure(D2D1_FIGURE_END_CLOSED); if (FAILED(s->Close())) return;
    bool changing = t < .9f; if (auto brush = blockBrush(changing ? a : b, h, x0)) dc->FillGeometry(block.Get(), brush.Get());
    if (changing) if (auto brush = blockBrush(b, h, x0)) {      // the new colour sweeps down from the top right
        float r = easeBoth((t - .05f) / .8f) * (h + x0); if (r > 1) { dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), block.Get()), nullptr); dc->FillEllipse(D2D1::Ellipse(P(e + 10, -20), r, r), brush.Get()); dc->PopLayer(); }
    }
    const float left = -x0 + 34, wide = x0 - 62; float size = std::clamp(h - 300, 170.f, 336.f), cx = -x0 * .47f, cy = 200 + (h - 96 - 200) / 2 + 8;
    setTitle(G.title, G.now.name, wide); if (t < .3f && G.old.heavy) drawTitle(G.was, G.old, a, left, 62, 1 - t / .28f, true); if (t > .4f) drawTitle(G.now, G.title, b, left, 62, (t - .42f) / .5f, false);
    dc->PushAxisAlignedClip(D2D1::RectF(-x0, 0, 22, h), D2D1_ANTIALIAS_MODE_ALIASED);      // never over the script
    if (t < .55f) { float q = easeIn(t / .5f); Place p(D2D1::Matrix3x2F::Rotation(-60 * q, P(cx, cy)) * D2D1::Matrix3x2F::Translation(-q * 520, q * 170)); drawArt(artOf(G.was), true, P(cx, cy), size); }
    if (t > .22f) { float q = t >= CHANGE ? 1 : settle((t - .22f) / .95f), k = mix(.82f, 1, q); Place p(D2D1::Matrix3x2F::Scale(k, k, P(cx, cy)) * D2D1::Matrix3x2F::Rotation(48 * (1 - q), P(cx, cy)) * D2D1::Matrix3x2F::Translation((1 - q) * 60, (1 - q) * -(cy + size))); drawArt(artOf(G.now), true, P(cx, cy), size); }
    if (G.now.key > 2000) if (auto b = slidePicture(G.now.key - 2000)) { const float q = easeOut((t - .15f) / .5f), wide_ = x0 - 74, tall = std::min(wide_ * .75f, h - 330); auto r = D2D1::RectF(left, cy - tall / 2, left + wide_, cy + tall / 2); Fade f(q); Place p(D2D1::Matrix3x2F::Translation(0, 14 * (1 - q)));      // the slide itself, to have it in view while writing
        auto z = b->GetSize(); const float k = std::min(wide_ / z.width, tall / z.height), hw = z.width * k / 2, hh = z.height * k / 2; auto c = mid(r); for (int i = 5; i > 0; i--) dc->FillRoundedRectangle(round(D2D1::RectF(c.x - hw - i * 1.5f, c.y - hh + 3, c.x + hw + i * 1.5f, c.y + hh + 3 + i * 2.2f), 12.f + i), ink(.06f, .03f, .20f, .05f)); drawSlidePicture(b, r, 12); }
    // the sections, to go to one of them
    const int n = (int)chapters.size(), shown = std::min(n, THUMBS); if (shown > 1 && !A.writing && A.panel != WAITING && !(sample && A.panel == SCRIPT) && !concealed()) {
        const int now = std::min(G.now.key, n - 1), first = std::clamp(now - THUMBS / 2, 0, n - shown); A.thumbTop = first; float each = 54, y = h - 42, px = motion::to(PICK, (now - first) * each, .5f, .18f); auto r = D2D1::RectF(-x0 + 20 + px, y - 25, -x0 + 20 + px + 50, y + 25);
        dc->FillRoundedRectangle(round(D2D1::RectF(r.left, r.top + 2, r.right, r.bottom + 3), 17), ink(0, 0, 0, .10f)); dc->FillRoundedRectangle(round(r, 17), ink(tone({.25f, .25f, .30f, .96f}, {1, 1, 1, .96f})));
        for (int i = 0; i < shown; i++) { Id id = (Id)(THUMB0 + i); auto c = P(-x0 + 45 + i * each, y); A.hits.push_back({id, D2D1::RectF(c.x - 27, y - 27, c.x + 27, y + 27)}); float k = motion::to(HEAT + id, first + i == now ? 1.f : A.hover == id ? .8f : 0.f, .4f, .3f); drawArt((first + i) % 5, false, c, (32 + 9 * k) * (1 - .10f * pressed(id)), .72f + .28f * std::clamp(k, 0.f, 1.f)); }
    }
    if (!concealed() && (A.panel == WAITING || (sample && A.panel == SCRIPT) || (A.writing && E_deck()))) drawPath(h - 38, A.writing ? 1 : 0);
    dc->PopAxisAlignedClip();
}
