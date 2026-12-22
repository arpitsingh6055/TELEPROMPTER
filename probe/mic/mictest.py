"""Tests the real app on real Windows audio. A virtual cable is the microphone: what is played into one end arrives at the
other as recorded sound, so the app's answer can be compared with what was really played. Usage: mictest.py teleprompter.exe"""
import io
import subprocess
import sys
import time
import urllib.request
import numpy as np
import sounddevice as sd
import soundfile as sf
from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume
from pycaw.constants import CLSID_MMDeviceEnumerator
from comtypes import CLSCTX_ALL
from hud import *

R = 48000
fails = 0
rows = []


def check(what, good, note=""):
    global fails
    fails += not good
    print("PASS" if good else "FAIL", what, note, flush=True)
    rows.append(f"| {what} | {note} | {'PASS' if good else '**FAIL**'} |")


def note(*a):
    print("NOTE", *a, flush=True)


def microphones():
    en = AudioUtilities.GetDeviceEnumerator()
    c = en.EnumAudioEndpoints(1, 1)
    return {AudioUtilities.CreateDevice(c.Item(i)).FriendlyName: c.Item(i) for i in range(c.GetCount())}


def speech():
    x, r = sf.read(io.BytesIO(urllib.request.urlopen("https://raw.githubusercontent.com/openai/whisper/main/tests/jfk.flac", timeout=60).read()))
    x = x if x.ndim == 1 else x.mean(1)
    x = np.interp(np.arange(int(len(x) * R / r)) * r / R, np.arange(len(x)), x)
    return x / np.abs(x).max()


def active(x):
    """level of the speech itself: blocks within 25 dB of the loudest ones"""
    b = x[:len(x) // 960 * 960].reshape(-1, 960)
    p = 10 * np.log10((b ** 2).mean(1) + 1e-12)
    return 10 * np.log10((10 ** (p[p > np.percentile(p, 95) - 25] / 10)).mean())


def play(x, out):
    sd.play(np.column_stack([x, x]).astype(np.float32), R, device=out)


def watch(hud, seconds, until=None):
    seen, t0 = [], time.time()
    while time.time() - t0 < seconds:
        s = hud.says()
        seen.append((time.time() - t0, s))
        if s == until:
            break
        time.sleep(.05)
    return seen


def share(seen, what):
    return sum(s == what for _, s in seen) / max(1, len(seen))


def first(seen, what):
    return next((t for t, s in seen if s == what), None)


def cpu(p):
    t = subprocess.run(["powershell", "-NoProfile", "-Command", f"(Get-Process -Id {p}).TotalProcessorTime.TotalMilliseconds"], capture_output=True, text=True).stdout
    return float(t.replace(",", "."))


def load(hud, seconds=6):
    a, t = cpu(hud.p.pid), time.time()
    time.sleep(seconds)
    return (cpu(hud.p.pid) - a) / (time.time() - t) / 10


def privacy(value):
    """the switches in Settings, Privacy & security, Microphone"""
    key = r"\Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone"
    for k in ("HKLM" + key, "HKCU" + key, "HKCU" + key + r"\NonPackaged"):
        subprocess.run(["reg", "add", k, "/v", "Value", "/d", value, "/f"], capture_output=True)


exe = sys.argv[1]
mics = microphones()
note("microphones", list(mics))
print(sd.query_devices(), flush=True)
mme = next(i for i, a in enumerate(sd.query_hostapis()) if a["name"] == "MME")
out = next(i for i, d in enumerate(sd.query_devices()) if d["hostapi"] == mme and "CABLE Input" in d["name"] and d["max_output_channels"] > 0)
name = next(n for n in mics if "CABLE" in n)
others = [n for n in mics if n != name]
def endpoint(dev):
    return dev.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None).QueryInterface(IAudioEndpointVolume)


vol = endpoint(mics[name])      # the recording side of the cable
vol.SetMute(0, None)
vol.SetMasterVolumeLevelScalar(1, None)
render = {AudioUtilities.CreateDevice(c.Item(i)).FriendlyName: c.Item(i) for c in [AudioUtilities.GetDeviceEnumerator().EnumAudioEndpoints(0, 1)] for i in range(c.GetCount())}
play_end = next((endpoint(d) for nm, d in render.items() if "CABLE Input" in nm), None)      # the playback side
if play_end:
    play_end.SetMute(0, None)
    play_end.SetMasterVolumeLevelScalar(1, None)
x = speech()
x = x / np.sqrt(np.mean(x ** 2))      # unit RMS, so a scale is a known change in level
BASE = active(x)      # active speech level of x at scale 1.0

hud = Hud(exe)
check("off on the first run", hud.says() == "off")
quiet = load(hud, 4)
hotkey("M")
time.sleep(1)
hud.click(MIC)
k = list(mics).index(name)
n, use, call = hud.devices()
check("every microphone Windows has is in the list", n == len(mics), f"{n} of {len(mics)}")
hud.click(MIC0 + 1 + k)
time.sleep(1)
check("the picked microphone is the one in use", hud.devices()[1] == k)

fresh = hud.says()
note("Windows privacy switch on a new test machine:", subprocess.run(["reg", "query", r"HKLM\Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone", "/v", "Value"], capture_output=True, text=True).stdout.split()[-1:], "app says", fresh)
if fresh == "blocked":
    check("microphone blocked by Windows: says so", True)
    privacy("Allow")
    s = watch(hud, 8, "dead")
    s = [(t, w) for t, w in s if w != "blocked"][:1] or s[-1:]
    note("allowed in Windows, the running app says", s[0][1], f"after {s[0][0]:.1f} s")
    if s[0][1] == "blocked":
        hud.close()
        hud = Hud(exe, settings=None)
        time.sleep(2)
        check("allowed in Windows: works after the app is opened again", hud.says() != "blocked", hud.says())
        hud.click(MIC)
# The virtual cable passes sound through quieter than it is played, and never delivers true digital silence. So the test
# calibrates the loss once and then aims at the level the app receives, instead of the level that is played.
peakx = float(np.abs(x).max())
play(x / peakx, out)      # the loudest the cable will carry
time.sleep(2)
LOUD = -hud.ask(20) / 10
sd.stop()
OFFSET = LOUD - (BASE + 20 * np.log10(1 / peakx))      # dB the cable takes off the played level
note(f"the virtual cable delivers speech about {-OFFSET:.0f} dB quieter than it is played; loudest it carries is {LOUD:.0f} dBFS")
time.sleep(2)


def at_level(target, seconds):      # play speech so the app receives about `target` dBFS; return what it reported and said
    scale = min(10 ** ((target - OFFSET - BASE) / 20), 1 / peakx)
    play(x * scale, out)
    s = watch(hud, min(seconds, len(x) / R - .3))
    got = -hud.ask(20) / 10
    sd.stop()
    return got, s


s = watch(hud, 5)
check("nothing played: does not claim to hear you", share(s, "hears") == 0, f"{s[-1][1]}, loudest sample {hud.ask(23)}")
if LOUD > -40:
    play(x / peakx, out)      # the loudest this cable carries
    s = watch(hud, min(6, len(x) / R - .3))
    got = -hud.ask(20) / 10
    sd.stop()
    f = first(s, "hears")
    check("clearly audible speech is heard most of the time", share(s, "hears") >= .5 and f is not None and f < 2.5, f"first after {f if f is not None else -1:.2f} s, {share(s, 'hears'):.0%} of the time; app heard {got:.0f} dBFS")
    q = watch(hud, 4, "quiet")      # the cable drains and the heard state lasts up to a second after sound stops
    check("quiet again: no longer says it hears you", hud.says() != "hears", f"{hud.says()} after {q[-1][0]:.1f} s")
    got, s = at_level(-58, 7)
    check("very quiet speech gets the advice to move closer", share(s, "too quiet") > .4 and share(s, "hears") < .3, f"{share(s, 'too quiet'):.0%} of the time, app heard {got:.0f} dBFS")
else:
    note("the cable is too quiet on this machine to reach the heard line; look.py covers heard and too-quiet with injected levels")
# Clipping can only show if the signal reaches the top of the scale; the cable attenuates, so only test it when it does.
play(np.clip(x / peakx * 50, -1, 1), out)
s = watch(hud, 6)
peak = hud.ask(23)
sd.stop()
if peak >= 32000:
    check("speech far too loud is called distorted", share(s, "distorted") > .7, f"{share(s, 'distorted'):.0%} of the time, loudest sample {peak}")
else:
    note(f"full-scale sound arrives at only {peak} of 32767 through this cable, so it never clips here; look.py covers distorted")
rng = np.random.default_rng(1)
time.sleep(3)
play(rng.normal(0, min(1.0, 10 ** ((-20 - OFFSET) / 20)), R * 9), out)
s = watch(hud, 8)
sd.stop()
late = [w for t, w in s if t > 3]
check("steady fan noise is not taken for a voice", late.count("hears") < .1 * len(late), f"{late.count('hears') / len(late):.0%} of the time after 3 s")

play(np.tile(x / peakx, 4), out)
s = watch(hud, 3, "hears")
vol.SetMute(1, None)
s = watch(hud, 3, "muted")
check("muted in Windows while speaking", s[-1][1] == "muted", f"shown after {s[-1][0]:.2f} s")
vol.SetMute(0, None)
s = watch(hud, 4, "hears")
check("unmuted", s[-1][1] == "hears", f"heard after {s[-1][0]:.2f} s")
vol.SetMasterVolumeLevelScalar(0, None)
s = watch(hud, 3, "muted")
check("microphone volume at zero counts as muted", s[-1][1] == "muted", f"shown after {s[-1][0]:.2f} s")
vol.SetMasterVolumeLevelScalar(1, None)
watch(hud, 3, "hears")
busy = load(hud)
print(f"NOTE cpu: {quiet:.1f}% of one core with the wave off, {busy:.1f}% with wave and panel moving", flush=True)
rows.append(f"| processor use, of one core on this virtual machine | {quiet:.1f}% off, {busy:.1f}% on with the panel open | - |")
sd.stop()

rec = subprocess.Popen([sys.executable, "-c", f"import sounddevice as sd,time\nw=next(i for i,a in enumerate(sd.query_hostapis()) if 'WASAPI' in a['name'])\nd=next(i for i,d in enumerate(sd.query_devices()) if d['hostapi']==w and 'CABLE' in d['name'] and d['max_input_channels']>0)\nwith sd.InputStream(device=d,extra_settings=sd.WasapiSettings(exclusive=True)): print('open',flush=True); time.sleep(6)"], stdout=subprocess.PIPE, text=True)
opened = rec.stdout.readline().strip()
s = watch(hud, 4, "busy")
if opened: check("another app takes the microphone for itself", s[-1][1] == "busy", s[-1][1])
else: note("exclusive use could not be tested")
rec.wait()
play(np.tile(x / peakx, 2), out)
s = watch(hud, 5, "hears")
check("and gives it back", s[-1][1] == "hears", f"after {s[-1][0]:.1f} s")
sd.stop()

from playwright.sync_api import sync_playwright
hud.click(MIC0)
time.sleep(1)
note("before the call", hud.devices())
with sync_playwright() as p:
    b = p.chromium.launch(channel="chrome", headless=False, args=["--use-fake-ui-for-media-stream"])
    page = b.new_context(permissions=["microphone"]).new_page()
    page.goto("https://example.com")
    label = page.evaluate("""async (want) => { await navigator.mediaDevices.getUserMedia({audio: true}).then(s => s.getTracks().forEach(t => t.stop())); const d = (await navigator.mediaDevices.enumerateDevices()).filter(d => d.kind == 'audioinput'); const m = d.find(d => d.label.includes(want) && d.deviceId != 'default' && d.deviceId != 'communications') || d[0]; window.s = await navigator.mediaDevices.getUserMedia({audio: {deviceId: {exact: m.deviceId}}}); return m.label }""", "CABLE")
    note("Chrome records from", label)
    time.sleep(1.5)
    check("Automatic uses the microphone Chrome records from", hud.devices()[1:] == (k, k), str(hud.devices()))
    play(np.tile(x / peakx, 3), out)
    s = watch(hud, 5, "hears")
    check("heard at the same time as Chrome records", s[-1][1] == "hears")
    if others:
        i = list(mics).index(others[0])
        hud.click(MIC0 + 1 + i)
        time.sleep(1.2)
        check("picking another one than Chrome's gives the warning", hud.devices()[1:] == (i, k) and hud.other(), others[0])
        hud.click(MIC0)
    sd.stop()
    page.evaluate("s.getTracks().forEach(t => t.stop())")
    time.sleep(1.5)
    check("Chrome stopped recording", hud.devices()[2] == -1)
    b.close()

hud.click(MIC0 + 1 + k)
time.sleep(1)
dev = subprocess.run(["powershell", "-NoProfile", "-Command", "(Get-PnpDevice -Class AudioEndpoint -Status OK | Where-Object FriendlyName -like 'CABLE Output*').InstanceId"], capture_output=True, text=True).stdout.strip()
pnp = lambda verb: print("NOTE", verb, subprocess.run(["pnputil", f"/{verb}-device", dev], capture_output=True, text=True).stdout.strip()[-80:].replace("\n", " "), flush=True)
pnp("disable")
end = time.time() + 8
while time.time() < end and (hud.devices()[0] == len(mics) or len(microphones()) == len(mics)):
    time.sleep(.2)
gone = len(microphones()) < len(mics)      # whether Windows itself has dropped the endpoint yet
note(f"after disable, Windows lists {list(microphones())}; the app sees {hud.devices()[0]}")
if gone:
    time.sleep(.5)
    n, use, _ = hud.devices()
    s = hud.says()
    check("microphone unplugged: moves to another, or says there is none", n == len(mics) - 1 and (s == "no microphone" if n == 0 else use >= 0), f"{n} left, {s}")
    pnp("enable")
    play(np.tile(x / peakx, 3), out)
    s = watch(hud, 12, "hears")
    check("plugged in again: picked up by itself", s[-1][1] == "hears" and hud.devices()[1] == list(microphones()).index(name), f"after {s[-1][0]:.1f} s")
else:
    note("disabling the PnP endpoint did not remove it from Windows' active list on this runner, so unplugging is not testable here; look.py covers it with the microphone list")
    pnp("enable")
sd.stop()

hud.click(OFF)
hud.click(SPEED)
hud.click(VOICE)
play(np.tile(x / peakx, 3), out)
s = watch(hud, 5, "hears")
check("Follow my voice uses the same microphone and shows the wave", s[-1][1] == "hears" and hud.devices()[1] == k)
sd.stop()
hud.click(VOICE)
check("turned off together with it", hud.says() == "off")

# Windows checks the privacy switch when an app opens the microphone, not continuously. So the honest test turns it off
# and opens the app again.
privacy("Deny")
hud.close()
hud = Hud(exe, settings=None)
time.sleep(2)
hotkey("M")
time.sleep(2)
play(np.tile(x[:R] / peakx, 3), out)
s = watch(hud, 5)
sd.stop()
check("microphone turned off in Windows settings: app says blocked and never claims to hear you", hud.says() == "blocked" and share(s, "hears") == 0, hud.says())
privacy("Allow")
check("the app is still running", hud.p.poll() is None)
hud.close()
open("mic-results.md", "w", encoding="utf-8").write("## Microphone test\n\n| check | measured | result |\n| --- | --- | --- |\n" + "\n".join(rows) + "\n")
print("MIC", fails, "failed")
sys.exit(fails > 0)
