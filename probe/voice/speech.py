"""Makes the audio for the voice tests. Usage: python speech.py <folder>

Real people: four short public recordings. Synthetic: longer talks read by Piper voices, two of them trained on Hindi speakers
of English (L2-ARCTIC), because a synthetic talk comes with the exact time of every sentence. Each .wav gets the script as
.txt and, for the talks, a .json with [start, end, first word, last word] for each sentence; -1 marks words that are not in
the script."""
import io, json, pathlib, sys, tarfile, time, urllib.error, urllib.request
import numpy as np, soundfile as sf
from piper_tts import PiperVoice, SynthesisConfig

out = pathlib.Path(sys.argv[1]); out.mkdir(exist_ok=True); work = pathlib.Path("/tmp/voices"); work.mkdir(exist_ok=True); RATE = 16000

def fetch(url):
    """tries again when the server is busy, which it is now and then"""
    for wait in (5, 15, 45, 90, None):
        try:
            return urllib.request.urlopen(url, timeout=120).read()
        except (urllib.error.URLError, TimeoutError) as e:
            if wait is None or (isinstance(e, urllib.error.HTTPError) and e.code < 500 and e.code != 429): raise
            print(f"{e}, trying again in {wait} s", flush=True); time.sleep(wait)

def at16k(x, rate):
    n = int(len(x) * RATE / rate); spec = np.fft.rfft(x); return np.fft.irfft(spec[:n // 2 + 1] if n < len(x) else spec, n) * n / len(x)

def save(name, x, text, marks=None):
    sf.write(out / f"{name}.wav", np.clip(x, -1, 1), RATE, subtype="PCM_16"); (out / f"{name}.txt").write_text(text)
    if marks: (out / f"{name}.json").write_text(json.dumps(marks))

SCRIPT = """Good morning everyone, and thank you for joining this call.
Today I want to show you how our delivery times changed over the last year.
We started with a simple question from a customer in Pune.
She asked why her parcel took nine days to travel forty kilometres.
Nobody in the room could answer her.
So we followed one hundred parcels from the warehouse to the front door.
Most of the time was not spent on the road at all.
Parcels waited in the sorting centre because the labels were printed too late.
We moved the printer next to the packing table and changed nothing else.
Within three weeks the average delivery fell from six days to four.
The second change was a daily message to every driver before seven in the morning.
Drivers told us they finally knew what to expect.
Complaints dropped by a third, and returns fell as well.
There is one risk I want to be open about.
Our largest warehouse still depends on a single supplier for its scanners.
If that supplier stops, we lose two days of work.
My proposal is to test a second supplier in January.
It costs very little, and it protects everything we have gained.
I would like your approval today.
Thank you, and I am happy to take your questions.""".split("\n")
ADLIB = ["By the way, somebody just asked me about the weather in Mumbai, and yes, it is raining again.", "Can everybody see my screen, or should I share it one more time?"]

for name, url, text in (
    ("human_jfk", "https://raw.githubusercontent.com/openai/whisper/main/tests/jfk.flac", "And so my fellow Americans ask not what your country can do for you ask what you can do for your country"),):
    x, r = sf.read(io.BytesIO(fetch(url))); save(name, at16k(x if x.ndim == 1 else x.mean(1), r), text)
tar = tarfile.open(fileobj=io.BytesIO(fetch("https://github.com/mozilla/DeepSpeech/releases/download/v0.9.3/audio-0.9.3.tar.gz")))
LIBRI = {"2830-3980-0043": "experience proves this", "4507-16021-0012": "why should one halt on the way", "8455-210777-0068": "your power is sufficient i said"}
for m in tar.getmembers():
    stem = pathlib.Path(m.name).stem
    if stem in LIBRI and m.name.endswith(".wav") and "._" not in m.name:
        x, r = sf.read(io.BytesIO(tar.extractfile(m).read())); save("human_" + stem, at16k(x, r), LIBRI[stem] + "\n" + "\n".join(SCRIPT[:4]))

def voice(kind):
    d = work / kind
    if not d.exists(): tarfile.open(fileobj=io.BytesIO(fetch(f"https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/{kind}.tar.bz2"))).extractall(work, filter="data")
    return PiperVoice.load(next(d.glob("*.onnx")))

def talk(tts, speaker, order, speed=1.0, gap=.6, seed=1, SCRIPT=SCRIPT):
    """order: sentence numbers of the script, or a string to speak that is not in the script, or a pause in seconds as a float"""
    rng = np.random.default_rng(seed); first = np.cumsum([0] + [len(s.split()) for s in SCRIPT]); parts = [np.zeros(RATE)]; t = 1.0; marks = []
    for o in order:
        said, o = o if isinstance(o, tuple) else (None, o)      # (what is really said, the sentence it stands for)
        if isinstance(o, float): parts.append(np.zeros(int(o * RATE))); t += o; continue
        x = np.concatenate([c.audio_float_array for c in tts.synthesize(said or (o if isinstance(o, str) else SCRIPT[o]), SynthesisConfig(speaker_id=speaker, length_scale=1 / speed))]).astype(float); x = at16k(x, tts.config.sample_rate); loud = np.nonzero(np.abs(x) > .01)[0]; x = x[loud[0]:loud[-1] + 1]
        marks.append([round(t, 2), round(t + len(x) / RATE, 2)] + ([-1, -1] if isinstance(o, str) else [int(first[o]), int(first[o + 1] - 1)]))
        g = gap * rng.uniform(.5, 1.5); parts += [x, np.zeros(int(g * RATE))]; t += len(x) / RATE + g
    x = np.concatenate(parts + [np.zeros(RATE)]); x = x / np.abs(x).max() * .35; return x + rng.normal(0, .0008, len(x)), marks

l2 = voice("vits-piper-en_US-l2arctic-medium"); ids = l2.config.speaker_id_map; hindi = [ids["ASI"], ids["RRBI"], ids["SVBI"]]; whole = list(range(len(SCRIPT))); text = "\n".join(SCRIPT)
save("talk_hindi_man", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[1], whole)))
save("talk_hindi_woman", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[2], whole)))
save("talk_adlib_and_pause", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[0], [0, 1, 2, 3, ADLIB[0], 4, 5, 4.0, 6, 7, ADLIB[1], 8, 9, 10])))
save("talk_skip_and_back", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[0], [0, 1, 2, 7, 8, 9, 10, 13, 14, 15, 14, 15, 16])))
save("talk_only_adlib", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[0], ADLIB + ["I had idli and coffee for breakfast, and the traffic was terrible.", "Let us wait two more minutes for the others to arrive."])))
x, marks = talk(l2, hindi[0], list(range(12))); rng = np.random.default_rng(3); loud = np.sqrt(np.mean(x ** 2)); keys = np.zeros(len(x)); t = 0      # a fan, and typing about five keys a second
while (t := t + int(rng.uniform(.08, .35) * RATE)) + 640 < len(x): keys[t:t + 640] += rng.normal(0, 1, 640) * np.exp(-np.arange(640) / 90) * rng.uniform(.4, 1)
fan = np.convolve(rng.normal(0, 1, len(x)), np.ones(24) / 24, "same"); x = x + loud * .3 * keys / keys.std() + loud * .1 * fan / fan.std(); save("talk_typing_and_fan", x / np.abs(x).max() * .7, text, marks)
us = voice("vits-piper-en_US-lessac-medium"); save("talk_fast_american", *(lambda r: (r[0], text, r[1]))(talk(us, None, whole, speed=1.25, gap=.3)))
# Two talks with another script and other voices. They were added after the settings were chosen, and nothing was tuned on them.
REPORT = """This report covers the energy use of our four campus buildings.
We read the meters every hour between April and September.
The library used more power at night than during the day, which surprised us.
A faulty timer had kept the air conditioning running since March.
Replacing that timer cost less than two thousand rupees.
In the first month after the repair, the library saved eleven percent.
The hostels show a different pattern.
Their demand peaks at eight in the evening, when students return and switch on geysers.
Solar panels cannot help at that hour unless we store the energy.
We compared batteries with simple hot water tanks.
Tanks store the same heat for a quarter of the price.
We therefore recommend tanks for both hostels before next summer.
The laboratory needs a separate study, because its machines run all night.""".split("\n")
save("unseen_hindi_woman", *(lambda r: (r[0], "\n".join(REPORT), r[1]))(talk(l2, ids["TNI"], [0, 1, 2, 3, "Sorry, I think somebody is not on mute.", 4, 5, 3.0, 6, 7, 8, 9, 10, 11, 12], gap=.45, seed=7, SCRIPT=REPORT)))
save("unseen_british_man", *(lambda r: (r[0], "\n".join(REPORT), r[1]))(talk(voice("vits-piper-en_GB-alan-medium"), None, [0, 1, 2, 5, 6, 7, 8, 9, 10, "Any questions so far? No? Good, then let me continue.", 11, 12], speed=1.1, gap=.4, seed=8, SCRIPT=REPORT)))
# Talking more freely: explaining a point with the script's own vocabulary, starting to read another paragraph that is in view, and reading loosely.
EXPLAIN = ["Let me explain that a little, because the printer was really at the other end of the building, and somebody had to walk there every single time.", "So a parcel could be ready at ten and still sit there until the afternoon, you know, just waiting for a sticker."]
save("free_explain", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[1], [0, 1, 2, 3, 4, 5, 6, 7, EXPLAIN[0], EXPLAIN[1], 8, 9, 10, "And honestly, when I first saw those numbers I did not believe them, so we checked the whole thing twice.", 11, 12, 13], seed=11)))
save("free_visible_jumps", *(lambda r: (r[0], text, r[1]))(talk(l2, hindi[2], [0, 1, 4, 5, 6, 8, 9, 10, 9, 10, 13, 14, 15, 14, 15, 18, 19], seed=12)))
LOOSE = {1: "Today I want to um show you how the delivery times have changed over the last year.", 3: "She asked why did her parcel take nine days to travel just forty kilometres.", 5: "So we followed a hundred parcels, from the warehouse, to the front door.", 7: "The parcels waited in the sorting centre because labels were printed too late.", 9: "And within three weeks average delivery fell from six days to only four."}
x, marks = talk(l2, hindi[0], [(LOOSE.get(i), i) for i in range(14)], seed=13); save("free_loose_reading", x, text, marks)
rng = np.random.default_rng(5); n = int(.35 * RATE); tail = rng.normal(0, 1, n) * np.exp(-np.arange(n) / (.07 * RATE)); tail /= np.sqrt((tail ** 2).sum()); x, marks = talk(l2, hindi[1], [0, 1, 2, 3, ADLIB[0], 4, 5, 6, 7, 8, 11, 12, 13], seed=14)      # a laptop microphone across a room
wet = np.fft.irfft(np.fft.rfft(x, len(x) + n) * np.fft.rfft(tail, len(x) + n))[:len(x)]; x = x + .7 * wet; hiss = np.convolve(rng.normal(0, 1, len(x)), np.ones(12) / 12, "same"); x = x + hiss / hiss.std() * np.sqrt(np.mean(x ** 2)) * .06; save("free_laptop_in_a_room", x / np.abs(x).max() * .3, text, marks)
# A quiet microphone whose own noise removal cuts everything between phrases to nothing: speech peaks at a tenth of full level.
def gated(x, peak=.1):
    n = RATE // 50; e = np.sqrt(np.convolve(x ** 2, np.ones(n) / n, "same")); open_ = np.convolve((e > e.max() * .04).astype(float), np.ones(n * 6) / (n * 6), "same") > .15
    return np.where(open_, x, 0) / np.abs(x).max() * peak
x, marks = talk(l2, hindi[1], [0, 1, 2, 3, EXPLAIN[0], 4, 5, 6, 9, 10, 11, 12], seed=15); save("free_quiet_laptop", gated(x), text, marks)
print(sorted(p.name for p in out.iterdir()))
