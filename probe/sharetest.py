"""Share the screen for real and look for the teleprompter in what arrives.

browser: Chrome or Edge calls getDisplayMedia, the call Google Meet and the web versions of Zoom and Teams use, and sends the
         picture over a WebRTC connection. The page compares every frame with a baseline, both as captured and as decoded by the receiver.
obs:     OBS Studio records the display. Lossless pictures of its scene and frames decoded from the recording are compared with a baseline.

control.exe --visible, the same source built with CAPTURE_CONTROL, is the positive control. A blinking square in a corner of the test deck proves that the
stream is live; that corner is left out of the comparison.
"""
import base64, ctypes, http.server, io, json, os, pathlib, subprocess, sys, threading, time
from ctypes import wintypes

user32 = ctypes.WinDLL("user32", use_last_error=True)
user32.FindWindowW.restype = wintypes.HWND
user32.SendMessageW.argtypes = user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
user32.SendMessageW.restype = ctypes.c_ssize_t
user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
SW, SH = user32.GetSystemMetrics(0), user32.GetSystemMetrics(1)
BEAT = 64                                                    # the blinking square is inside this many pixels at the bottom left
CTRL, ALT, SPACE = 0x11, 0x12, 0x20
IDS = dict(font=2, opacity=3, speed=4, play=5)
SHOTS = pathlib.Path("shots"); SHOTS.mkdir(exist_ok=True)
os.environ["TELEPROMPTER_TEST"] = "1"; os.environ["TELEPROMPTER_NOMIC"] = "1"
fails = 0
report = open(f"share-{sys.argv[1]}-{sys.argv[2] if len(sys.argv) > 2 else 'x'}-results.md", "w", encoding="utf-8")


def out(text=""):
    print(text, flush=True); report.write(text + "\n"); report.flush()


def ok(passed):
    global fails
    fails += not passed
    return "PASS" if passed else "**FAIL**"


def keys(*codes):
    for c in codes: user32.keybd_event(c, 0, 0, 0)
    for c in reversed(codes): user32.keybd_event(c, 0, 2, 0)
    time.sleep(.2)


def clear_desk():
    """Close an open Start menu and give the deck the focus, so nothing else lies over the test area."""
    keys(0x1B); time.sleep(.5); user32.SetCursorPos(SW - 30, SH - 30); user32.mouse_event(2, 0, 0, 0, 0); user32.mouse_event(4, 0, 0, 0, 0); time.sleep(.5)


class App:
    def __init__(self, *args, exe="teleprompter.exe"):
        self.process = subprocess.Popen([exe, *args]); self.window = None
        for _ in range(100):
            self.window = user32.FindWindowW("TeleprompterHud", None)
            if self.window: break
            time.sleep(.05)
        time.sleep(2)

    def click(self, name):
        packed = user32.SendMessageW(self.window, 0x8000 + 2, IDS[name], 0); x, y = packed & 0xFFFF, packed >> 16 & 0xFFFF
        r = wintypes.RECT(); user32.GetWindowRect(self.window, ctypes.byref(r)); at = (y - r.top) << 16 | (x - r.left)
        user32.PostMessageW(self.window, 0x201, 1, at); user32.PostMessageW(self.window, 0x202, 0, at); time.sleep(.3)

    def shield(self): return user32.SendMessageW(self.window, 0x8000 + 1, 0, 0) & 15

    def close(self): user32.PostMessageW(self.window, 0x10, 0, 0); self.process.wait(5); time.sleep(.5)

    def use(self, look):
        """Walk through the states a presenter would use, calling look() in each."""
        look("shown"); self.click("play"); look("playing", 4); self.click("play")
        for panel in ("font", "opacity", "speed"): self.click(panel); look(f"{panel} panel open", .7); self.click(panel)
        keys(CTRL, ALT, ord("L")); look("locked", .7); keys(CTRL, ALT, ord("L")); keys(CTRL, ALT, ord("H")); look("hidden", .7); keys(CTRL, ALT, ord("H")); look("shown again", 1)


PAGE = """<!doctype html><title>share</title><button id=go>share</button><script>
const BEAT = %d, S = {}; window.S = S;
function watch(name, track) {
  const s = S[name] = {frames: 0, beats: 0, over: 0, worst: 0, base: null, w: 0, h: 0}; let last = -1;
  const reader = new MediaStreamTrackProcessor({track}).readable.getReader(); const c = new OffscreenCanvas(1, 1), g = c.getContext('2d', {willReadFrequently: true}); s.canvas = c;
  (async () => { for (;;) { const {value: f, done} = await reader.read(); if (done) return; const w = f.displayWidth, h = f.displayHeight; if (c.width != w || c.height != h) { c.width = s.w = w; c.height = s.h = h; s.base = null; }
    g.drawImage(f, 0, 0); f.close(); const d = g.getImageData(0, 0, w, h).data; s.frames++; const b = d[((h - 20) * w + 20) * 4] > 128 ? 1 : 0; if (b != last) { s.beats++; last = b; }
    if (s.take) { s.base = d.slice(); s.take = false; s.over = s.worst = 0; continue; } if (!s.base) continue;
    let n = 0; for (let y = 0; y < h; y++) for (let x = y > h - BEAT ? BEAT : 0; x < w; x++) { const i = (y * w + x) * 4, e = Math.max(Math.abs(d[i] - s.base[i]), Math.abs(d[i+1] - s.base[i+1]), Math.abs(d[i+2] - s.base[i+2])); if (e > s.worst) s.worst = e; if (e > s.limit) n++; } if (n > s.over) s.over = n; } })();
}
go.onclick = async () => { try {
  const stream = await navigator.mediaDevices.getDisplayMedia({video: {frameRate: 10, width: {max: 4096}, height: {max: 4096}}}), t = stream.getVideoTracks()[0]; S.info = {label: t.label, ...t.getSettings()};
  watch('captured', t.clone()); S.captured.limit = 0; const a = new RTCPeerConnection, b = new RTCPeerConnection; a.onicecandidate = e => e.candidate && b.addIceCandidate(e.candidate); b.onicecandidate = e => e.candidate && a.addIceCandidate(e.candidate);
  b.ontrack = e => { watch('received', e.track); S.received.limit = 96; }; t.contentHint = 'detail'; const sender = a.addTrack(t, stream); await a.setLocalDescription(await a.createOffer()); await b.setRemoteDescription(a.localDescription); await b.setLocalDescription(await b.createAnswer()); await a.setRemoteDescription(b.localDescription);
  const p = sender.getParameters(); p.encodings[0].maxBitrate = 3e7; p.degradationPreference = 'maintain-resolution'; await sender.setParameters(p);
} catch (e) { S.error = String(e); } };
const stats = () => Object.fromEntries(['captured', 'received'].map(k => [k, S[k] ? {frames: S[k].frames, beats: S[k].beats, over: S[k].over, worst: S[k].worst, w: S[k].w, h: S[k].h} : null]));
const clear = () => { for (const k of ['captured', 'received']) S[k].over = S[k].worst = S[k].frames = S[k].beats = 0; };
const shot = async k => { const b = await S[k].canvas.convertToBlob(); return new Promise(r => { const f = new FileReader; f.onload = () => r(f.result.split(',')[1]); f.readAsDataURL(b); }); };
</script>""" % BEAT


def browser(channel, target):
    from playwright.sync_api import sync_playwright
    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self): self.send_response(200); self.send_header("Content-Type", "text/html"); self.end_headers(); self.wfile.write(PAGE.encode())
        def log_message(self, *_): pass
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler); threading.Thread(target=server.serve_forever, daemon=True).start()
    with sync_playwright() as p:
        b = p.chromium.launch(channel=channel, headless=False, args=[f"--auto-select-desktop-capture-source={'Entire screen' if target == 'screen' else 'deck'}", "--disable-features=CalculateNativeWinOcclusion", "--disable-backgrounding-occluded-windows", "--disable-renderer-backgrounding", "--disable-background-timer-throttling"])
        page = b.new_page(); page.goto(f"http://127.0.0.1:{server.server_port}/"); page.click("#go")
        for _ in range(60):
            time.sleep(.25); s = page.evaluate("({info: S.info, error: S.error, s: stats()})")
            if s["error"] or (s["s"]["received"] and s["s"]["received"]["frames"] > 5): break
        name = {"chrome": "Chrome", "msedge": "Edge"}[channel]; info = s["info"] or {}
        out(f"\n## {name} {b.version}, sharing the {'entire screen' if target == 'screen' else 'deck window'}\n")
        if s["error"] or not s["s"]["received"]: out(f"No stream: {s}. {ok(False)}"); b.close(); return
        out(f"Shared surface: {info.get('displaySurface')}, {info.get('width')}x{info.get('height')}. Screen: {SW}x{SH}.\n")
        clear_desk(); time.sleep(5); page.evaluate("S.captured.take = S.received.take = true"); time.sleep(2.5)
        out("| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |\n| --- | --- | --- | --- | --- | --- |")

        def look(state, seconds=2.0, want="clean"):
            time.sleep(.5); page.evaluate("clear()"); time.sleep(max(seconds, 3)); s = page.evaluate("stats()"); c, r = s["captured"], s["received"]
            live = c["beats"] > 1 and r["beats"] > 1 and c["frames"] > 3 and r["frames"] > 3
            good = live and (c["over"] == 0 and r["over"] == 0 if want != "visible" else c["over"] > 50000 and r["over"] > 50000)
            out(f"| {state} | {c['over']} ({c['worst']}) | {r['over']} ({r['worst']}) | {c['frames']} / {r['frames']} | {'yes' if live else 'NO'} | {ok(good)} |")
            return good

        def picture(tag): (SHOTS / f"share_{channel}_{target}_{tag}.png").write_bytes(base64.b64decode(page.evaluate("shot('received')")))

        look("no app, noise floor", 3); app = App("--visible", exe="control.exe"); look("**positive control**, protection off" if target == "screen" else "protection off: a window share holds only that window", want="visible" if target == "screen" else "clean"); picture("control"); app.close()
        look("app closed, back to baseline"); app = App(); app.use(look); app.click("play"); time.sleep(1); picture("protected"); own = app.shield(); app.close()
        out(f"\nThe app's own check while shared: {'not in capture' if own == 1 else own}. {ok(own == 1)}"); b.close()


def obs():
    import numpy as np, imageio_ffmpeg, websocket
    from PIL import Image
    class Device(ctypes.Structure): _fields_ = [("cb", wintypes.DWORD), ("name", wintypes.WCHAR * 32), ("text", wintypes.WCHAR * 128), ("flags", wintypes.DWORD), ("id", wintypes.WCHAR * 128), ("key", wintypes.WCHAR * 128)]
    adapter, monitor = Device(), Device(); adapter.cb = monitor.cb = ctypes.sizeof(Device); i = 0
    while user32.EnumDisplayDevicesW(None, i, ctypes.byref(adapter), 0) and not adapter.flags & 4: i += 1
    user32.EnumDisplayDevicesW(adapter.name, 0, ctypes.byref(monitor), 1)
    root = pathlib.Path(os.environ["APPDATA"]) / "obs-studio"; videos = pathlib.Path("obs-video").absolute(); videos.mkdir(exist_ok=True)
    def put(path, text): path = root / path; path.parent.mkdir(parents=True, exist_ok=True); path.write_text(text, encoding="utf-8")
    first = "[General]\nFirstRun=true\nPre31Migrated=true\nEnableAutoUpdates=false\nConfirmOnExit=false\n[Basic]\nProfile=T\nProfileDir=T\nSceneCollection=T\nSceneCollectionFile=T\nConfigOnNewProfile=false\n"
    put("global.ini", first); put("user.ini", first)
    put("basic/profiles/T/basic.ini", f"[General]\nName=T\n[Output]\nMode=Simple\n[SimpleOutput]\nFilePath={videos.as_posix()}\nRecFormat2=mkv\nRecQuality=Stream\nStreamEncoder=x264\nVBitrate=20000\n[Video]\nBaseCX={SW}\nBaseCY={SH}\nOutputCX={SW}\nOutputCY={SH}\nFPSCommon=10\n")
    put("plugin_config/obs-websocket/config.json", json.dumps(dict(alerts_enabled=False, auth_required=False, first_load=False, server_enabled=True, server_password="", server_port=4455)))
    put("basic/scenes/T.json", json.dumps(dict(name="T", current_scene="Scene", current_program_scene="Scene", scene_order=[dict(name="Scene")], sources=[dict(id="scene", name="Scene", settings={})])))
    exe = pathlib.Path(os.environ["ProgramFiles"]) / "obs-studio/bin/64bit/obs64.exe"
    process = subprocess.Popen([str(exe), "--multi", "--disable-updater", "--disable-missing-files-check", "--minimize-to-tray"], cwd=exe.parent)
    ws = None
    for _ in range(40):
        try: ws = websocket.create_connection("ws://127.0.0.1:4455", timeout=20); break
        except OSError: time.sleep(1)
    if not ws:
        out(f"OBS did not start: {process.poll()}. {ok(False)}"); logs = sorted((root / "logs").glob("*.txt")); print(logs[-1].read_text(errors="replace")[-6000:] if logs else "no log"); return
    ws.recv(); ws.send(json.dumps(dict(op=1, d=dict(rpcVersion=1, eventSubscriptions=0)))); ws.recv()

    def call(kind, **data):
        for _ in range(20):
            ws.send(json.dumps(dict(op=6, d=dict(requestType=kind, requestId="1", requestData=data)))); d = json.loads(ws.recv())["d"]
            if d["requestStatus"]["code"] != 207: break                # 207: OBS is still starting
            time.sleep(1)
        if not d["requestStatus"]["result"]: raise RuntimeError(f"{kind}: {d['requestStatus']}")
        return d.get("responseData") or {}

    version = call("GetVersion")["obsVersion"]
    if call("GetVideoSettings")["baseWidth"] != SW: call("SetVideoSettings", baseWidth=SW, baseHeight=SH, outputWidth=SW, outputHeight=SH)
    def grab(): return np.asarray(Image.open(io.BytesIO(base64.b64decode(call("GetSourceScreenshot", sourceName="Scene", imageFormat="png", imageWidth=SW, imageHeight=SH)["imageData"].split(",")[1]))).convert("RGB")).copy()
    def beat(a): return int(a[SH - 20, 20, 0] > 128)
    def changed(a, b, limit=0): d = np.abs(a.astype(np.int16) - b).max(2); d[SH - BEAT:, :BEAT] = 0; return int((d > limit).sum())
    for method, label in ((1, "DXGI duplication"), (2, "Windows.Graphics.Capture")):
        out(f"\n## OBS Studio {version}, display capture by {label}\n"); item = call("CreateInput", sceneName="Scene", inputName=f"display{method}", inputKind="monitor_capture", inputSettings=dict(method=method, monitor_id=monitor.id, capture_cursor=False))
        clear_desk(); time.sleep(3); base = grab()
        if len(np.unique(base.reshape(-1, 3), axis=0)) < 5: out(f"OBS shows an empty picture with this method on this machine, so nothing was tested. {'' if method == 2 else ok(False)}"); call("RemoveInput", inputName=f"display{method}"); continue
        out("| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |\n| --- | --- | --- | --- | --- |")

        def look(state, seconds=2.0, want="clean"):
            time.sleep(.5); worst, beats, n, end = 0, set(), 0, time.time() + max(seconds, 1.2)
            while time.time() < end or (len(beats) < 2 and time.time() < end + 6): a = grab(); worst = max(worst, changed(a, base)); beats.add(beat(a)); n += 1; time.sleep(.13)
            out(f"| {state} | {worst} | {n} | {'yes' if len(beats) == 2 else 'NO'} | {ok(len(beats) == 2 and (worst == 0 if want == 'clean' else worst > 50000))} |")

        look("no app, noise floor", 3); app = App("--visible", exe="control.exe"); look("**positive control**, protection off", want="visible"); Image.fromarray(grab()).save(SHOTS / f"obs_{method}_control.png"); app.close(); look("app closed, back to baseline")
        call("StartRecord"); time.sleep(2); app = App(); app.use(look); app.click("play"); time.sleep(1); Image.fromarray(grab()).save(SHOTS / f"obs_{method}_protected.png"); app.close(); mark = time.time(); app = App("--visible", exe="control.exe"); time.sleep(2); app.close(); tail = time.time() - mark
        path = call("StopRecord")["outputPath"]; time.sleep(3); raw = subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True).stdout
        frames = np.frombuffer(raw, np.uint8).reshape(-1, SH, SW, 3); fps = 10; cut = len(frames) - int((tail + 1.5) * fps); ref = frames[5]
        during = max((changed(f, ref, 48) for f in frames[5:cut]), default=-1); after = max((changed(f, ref, 48) for f in frames[cut:]), default=-1)
        out(f"\nThe recording: {len(frames)} frames decoded. With protection on, {cut - 5} frames, at most {during} pixels off by more than 48. Protection off at the end, at most {after}. {ok(cut > 60 and during == 0 and after > 50000)}")
        call("RemoveInput", inputName=f"display{method}")
    ws.close(); process.terminate()


deck = subprocess.Popen(["apptest.exe", "--deck", "--beat"]); time.sleep(2)
pathlib.Path("share-script.md").write_text("# Opening\n" + "These words must never reach the people watching the screen share. " * 20, encoding="utf-8")
try:
    if sys.argv[1] == "obs": obs()
    else: browser(sys.argv[1], sys.argv[2])
except Exception as e:
    import traceback; traceback.print_exc(); out(f"Stopped by an error: {e!r}. {ok(False)}")
finally:
    subprocess.run(["taskkill", "/f", "/im", "teleprompter.exe", "/im", "control.exe"], capture_output=True); deck.kill()
out(f"\n{'FAILED' if fails else 'PASSED'}: {fails} failed checks.\n\nShare test finished.")
os._exit(1 if fails else 0)
