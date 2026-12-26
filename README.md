# VeilPrompter: a teleprompter for Windows that stays hidden from screen sharing

VeilPrompter is a floating teleprompter for Windows 10 and 11. You read your script on your own screen, and screen shares, recordings and screenshots do not contain it. It scrolls as you speak, shows the speaker notes of the PowerPoint slide you are on, and never takes the keyboard away from your slides.

![VeilPrompter in its Hidden state, with a script and the Hidden and Normal button at the top](docs/images/app.png)

## What it does

- **Hidden or Normal, with one big button.** Hidden keeps the window out of screen shares, screenshots, the taskbar and Alt+Tab. Normal is an ordinary window. It goes back to Hidden by itself when it notices a call, a recorder or a full-screen show.
- **Follows your voice.** Read any line you can see and the script keeps up. Talk freely and it waits for you. The recognizer runs on your PC, in English.
- **Works with PowerPoint.** The notes of each slide appear by themselves. You can write notes for each slide without changing the PowerPoint file.
- **Opens what you have.** Text, Markdown, PDF and Word files, or text you copied.
- **Keeps every script.** What you write or paste is added to **My scripts**. A new script never takes the place of the one before.
- **Tells you how the run went.** After the last line you see how long each section took, next to your talk length and the run before.
- **Made for the camera.** One press parks it under your webcam, so that you look at the people you talk to.
- **Private.** No account, no network access, nothing leaves your PC. [Privacy policy](PRIVACY.md).

| Normal, an ordinary window | Writing your script |
| --- | --- |
| ![VeilPrompter in its Normal state, with an amber edge](docs/images/normal.png) | ![Writing a script in VeilPrompter](docs/images/write.png) |

## Download

Get `VeilPrompter.exe` from [Releases](https://github.com/arpitsingh6055/VeilPrompter/releases). There is nothing to install. It needs 64-bit Windows 10 version 2004 or later, or Windows 11.

The program is not signed yet, so Windows may warn about it, and Smart App Control blocks it on PCs where that is switched on. Windows has no exception for a single app. The text of each release has the SHA-256 of the file, to check your download.

## Questions

**Can people in Zoom, Microsoft Teams or Google Meet see it?** Not in the Hidden state: Windows leaves the window out of screen captures, and the app checks that with a real capture while it runs. It cannot hide from a projector or a camera that shows your actual screen: see [what it cannot hide from](#what-it-cannot-hide-from). Try it once with your own call app before an important talk.

**Does it work without a microphone?** Yes. It then scrolls at a speed you set, or evenly over the length of your talk.

**Does it send my script or my voice anywhere?** No. The app has no network code.

## The window

Native Win32, Direct2D and DirectComposition. The window is a sheet of tinted glass: on Windows 11 it blurs what is behind it, and on Windows 10, or when transparency effects are off, it is plain tinted glass.

- **The big button at the top** says who can see the window, and changes it.
  - **Hidden** (green) is how it always starts: you see the window, and screen shares, recordings and screenshots do not. Green means that the app has just looked for itself in a real capture and was not there.
  - **Normal** (amber, with an amber edge around the whole window) makes it an ordinary window: its logo on the taskbar and in Alt+Tab, other windows can cover it, it minimizes, fills the screen (green button, or a double click on the bar), snaps to the edges and answers to Win and the arrow keys. Everybody can see it. If a call is on, a recorder is open, something is full screen or your script is running, it asks for a second press.
  - While it is Normal it goes back to Hidden by itself when an app starts using your microphone or camera, OBS or another recorder opens, a slide show or another full-screen app starts, a second screen is connected, or the PC is locked. It looks twice a second. It never opens itself.
  - Windows does not tell apps that a screen is being shared, so a share without any of these signs is not noticed. Press Hidden before you share.
  - When your screen starts to be duplicated to a projector, the hidden window leaves the screen, because a projector shows everything. It is back when the duplication ends; Ctrl+Alt+H brings it back sooner, without the script.
- **Top left:** red, yellow and green, as on a Mac. While Normal: close, minimize to the taskbar, and fill the screen. While Hidden there is no taskbar button to come back from, so yellow puts the window out of your own sight and Ctrl+Alt+H brings it back; green makes it a low strip.
- **Top:** File, Write, Text, Look and Speed. Each opens its panel under the bar, and closes it again. On the right are the camera button (park under the webcam), the lock and the settings.
- **Bottom:** the player. Back to the start, previous section, play, next section, and the microphone check. The line above it is the whole script, split at your section titles: press or drag it to go anywhere.
- **While the script runs** the window turns to clear glass, so that you see what is behind it. Each word carries a soft dark halo and stays readable over a white page or a dark video. Pause, and the full window is back.
- **Move the pointer over it while it runs** for quick controls, without stopping: text size, speed, how dark the glass is, and Follow my voice. Ctrl and the mouse wheel changes the text size.
- **Size:** drag any edge or corner. The line you are on stays where it is, and the app opens at that size and place next time.
- The movements stop when animation effects are off in Windows (Settings, Accessibility, Visual effects). Nothing you do ever waits for one.

## Use it

Start `VeilPrompter.exe`. It takes three steps: choose your file, add what you want to say, press play. **File** brings the first step back at any time:

| You are | Choose | Then |
| --- | --- | --- |
| Presenting a PowerPoint | **Choose your file** | It opens in PowerPoint, and there is a place to write for each slide. Notes that the deck already has are there too. They follow your slides. |
| Presenting a PDF, a Word file or anything else | **Choose your file** | It opens in the app you always use for it, and there is a place to write for each page. |
| Presenting a deck that is open already | **Use the open deck** | The notes of each slide appear by themselves. Slides without notes: press **Write**. |
| Reading something you copied | **Paste** | Press play. |
| Speaking from your own points | **Write** | Type them, press **Done**. What you type is saved as you go. |

You can also drop a file on the window. A text file (.txt, .md) becomes the script itself. The file window of Windows is kept out of shared screens, as this window is; where that is not possible, a list of your newest files takes its place. Files you wrote points for come first under **File**. Rest the mouse on any button to see what it does and its shortcut.

### Points for your slides and pages

A file that you choose for the first time opens straight in the editor; otherwise press **Write**, or press the line "No notes yet" on a slide.

- **One slide at a time.** The pictures at the top are your slides; a green mark means that a slide has notes. Press one, or press **Next slide** (Ctrl+Enter), and PowerPoint shows the same slide. Choose a slide in PowerPoint and the editor goes there.
- **An empty slide** offers its own words as points to start from, the text you copied, and your script.
- **You already have the whole talk?** Copy it and press **Paste my talk**. Lines such as "Slide 3" or the names of your slides say where each part goes. Without them the app makes a best guess and says so. You see where everything goes before anything changes, and one Ctrl+Z takes it back.
- **Your PowerPoint file is never changed.** What you write stays in this app, belongs to its slide when you move it, and comes back when you open the deck again. Clear a slide and it stays empty; **PowerPoint's notes** brings the ones from the file back. They go along with Save As, a new name and a new folder, as long as most slides keep their titles or largest words. Save a new deck once in PowerPoint, so that the notes can be kept with it.
- **Other files work the same way**, page by page. Pages of a PDF are shown as pictures. Where the number of pages is not known, press **Add a page**. The pages are not turned for you: your points run on from one page to the next.
- During a slide show the pictures of the slides are not made, and the show is never moved from here.

### Write

- Start a line with `-` for a speaking point and with `#` for a section title, or use the Point and Section buttons. Enter continues a list; Enter on an empty point ends it. Text in `[brackets]` is a cue and is not counted as spoken words.
- **New** starts another script, with outlines for a presentation and for a report. The one before stays under **My scripts**. Type over the amber text; Tab goes to the next blank.
- Drop a `.txt` or `.md` file on the window to use it; edits to that file show up while it is open. A `.pdf` or `.docx` file loads as plain text; Word files need Office on the PC. `.rtf` and `.odt` files work if Windows has a reader for them. If a file does not load, copy its text and paste it. Editing in the app never changes your file.
- While you write, this window has the keyboard, so a slide show behind it does not react to keys. Done gives the keyboard back.

### My scripts

**File, My scripts** lists every script that you wrote or pasted here, the newest first. Press one to open it, or **New script** for an empty page. The button appears when there is a script other than the one that is open.

- Scripts are kept by themselves, each in a text file of its own in `%LOCALAPPDATA%\Teleprompter\scripts`. The list shows the newest 100; older ones stay in the folder.
- The bin deletes a script from this PC, and asks for a second press first. The open script has no bin.
- A `.txt` or `.md` file that you open stays where it is and is not copied. When you edit it here, your edited version is added.
- Pasting over all the text in the editor starts another script, and Ctrl+Z goes back into the one before.

### After a run

When the script reaches its end, or you pause near it, a report opens above the text: the whole time, how far that is from your talk length, and how long each section took. From the second run on it also says what changed since the run before.

- **Go again** starts from the first line with the timer at zero.
- **Use ... wpm** sets the speed to how fast you really spoke. It is offered when that differs from your setting. If you skipped parts of the text, or speak from points, there is no words per minute, because it would not be true.
- It stays closed during a slide show, and for runs under 10 seconds. **Speed, Last run** opens it again. The report is not saved, and is gone when you close the app.

### Check that you can be heard

Press the microphone button next to play, or Ctrl+Alt+M. A wave moves with the sound that Windows gets from your microphone, and stays in view while you present, also when the window is locked.

- The line next to it says what is going on: the microphone hears you, you are very quiet, too loud, muted in Windows, no sound at all, blocked by Windows, or in use by another app.
- **Automatic** uses the microphone that your call uses, and otherwise the one Windows gives to calls. Or pick one from the list. The list shows which app is using which microphone, and you get a warning when your call uses a different one from the one you are looking at.
- This does not change the microphone in Zoom, Teams or Meet; do that in the call. The mute button inside a call cannot be seen from here either, so look at that too.
- Follow my voice uses the microphone you pick here.

### Present

When most of the script is points, it does not scroll by itself: Ctrl+Alt+Down goes to the next point. Set a talk length to have it scroll evenly over that time. Other scripts scroll at your reading speed.

- **Text:** size up to 120, margins, left, centre or right.
- **Look:** background strength, how dark the glass is while playing, five text colours, five themes (Graphite, Black, Ocean, Sakura and the light Frost), and mirror or flip for a glass teleprompter.
- **Speed:** words per minute, a talk length that sets the speed for you, a 3-2-1 countdown, and:
  - **Follow my voice.** Turn it on, press play, and read any line you can see.
    - The phrase to say next lies on a coloured pill. Words you have said step back. Words you skipped stay bright.
    - Talk freely and it waits: the pill becomes an outline at your place and nothing scrolls.
    - Start reading another paragraph that you can see and it goes there. It never goes beyond what is on the screen. Scroll yourself, and it goes on from there.
    - It understands English, with many accents, and evens out a quiet microphone. In another language the script scrolls while you speak. The recognizer is inside the program and runs on this PC: audio is never stored or sent. Use a headset if other people in the call come out of your speakers.
- **File, Use the open deck** loads the speaker notes of the open deck and jumps to the notes of the slide you are on. Scrolling waits at the end of each slide's notes. Edits to the notes show up by themselves.
- **Settings:** float over your slides, a small strip, or Normal, which is the same as the button at the top; always on top; shortcuts on or off; pause when you switch windows; **All shortcuts**, which also marks the ones that another app on your PC has taken; and a log for a problem report, which holds none of your words and stays on this PC.
- A locked or hidden window always keeps its own shortcut, also when shortcuts are off. If another app has taken that shortcut, the window does not lock or hide.
- Click any line to continue from there.
- The dot at the bottom left is live: green means the app looked for itself in a real screen capture and was not there. If it ever finds itself, it blanks the script and turns red.

| Shortcut | Action |
| --- | --- |
| Ctrl+Alt+Space | Play or pause |
| Ctrl+Alt+W | Write |
| Ctrl+Alt+Up / Down | Previous or next point; in other scripts, scroll |
| Ctrl+Alt+Page Up / Page Down | Previous or next section |
| Ctrl+Alt+Plus / Minus | Text size |
| Ctrl+Alt+V | Follow my voice |
| Ctrl+Alt+M | Microphone check on or off |
| Ctrl+Alt+N | PowerPoint notes |
| Ctrl+Alt+L | Lock: clicks pass through to the window behind |
| Ctrl+Alt+H | Hide or show |
| Ctrl+Alt+C | Park under the camera |
| Ctrl+Alt+R | Back to the start, clear the timer |

Only the Normal button at the top lets captures see the window, and it is off every time the app starts.

Needs Windows 10 version 2004 or later. On anything older the app keeps the script blank instead of showing it unprotected.

## What it cannot hide from

A duplicated display, an HDMI capture card, a projector showing the same screen, or a camera pointed at the monitor. The app keeps the script blank while Windows reports a duplicated display or a remote session. With a projector, press Windows+P and choose Extend.

Viewers can still see the mouse pointer. It stays an arrow over the window, so it does not give the buttons away. They can also notice that the window behind loses the keyboard while you write.

Input methods that need a suggestion list (Chinese, Japanese, Korean, phonetic Hindi) are off in this window, because the list is a separate window that captures can see. Keyboards that type letters directly, such as Hindi INSCRIPT, should work, and so does pasting.

## Build and test

`.github/workflows/probe.yml` builds with MSVC and runs these tests on Windows Server 2022, Windows Server 2025 and Windows 11:

- `probe/apptest.cpp` drives the real app with synthetic input and compares whole captured frames with a baseline. To prove that the captures work, the tests build a second program from the same source with `CAPTURE_CONTROL` defined, which can be seen. That code is not in the app.
- `probe/sharetest.py` shares the screen from Chrome and Edge over WebRTC, and records it with OBS Studio (Server 2022 and 2025), and looks for the window in every frame that arrives.
- `probe/voice/follow.py` (in `.github/workflows/voice.yml`) plays talks into the app in place of the microphone and compares the reading line with the word being said.
- `probe/mic/mictest.py` (in `.github/workflows/mic.yml`) plays a recorded voice into a virtual microphone and compares what the app says with what was played: loud, quiet, distorted, muted, unplugged, blocked, taken by another app, and used by Chrome. `probe/mic/look.py` takes a picture of each state.
- `probe/probe.cpp` measures how Windows itself treats each window style, menu and lifecycle step. It is not part of the workflow; its results are in `docs/measurements.md`.

## Package for the Microsoft Store

Windows 11 can block programs that are not signed (Smart App Control), and `VeilPrompter.exe` from this repository is not signed. The version for other people is therefore a Store package: Microsoft signs it, and Microsoft's own rule file for Smart App Control accepts that signature.

`.github/workflows/store.yml` builds one bundle for x64 and ARM64 from `package/`, and then:

- installs it on Windows Server 2022, Windows Server 2025 and Windows 11, and runs the whole app test on the installed copy;
- runs the Windows App Certification Kit, saves, uninstalls, and checks what is left;
- switches on the Smart App Control rules that ship with Windows and tries the plain program, the package, and an app that came from the Store;
- takes the pictures for the listing.

`package/store/submission.md` has the listing and the steps. What was measured is in `docs/smart-app-control.md`.

Your script, your points for each deck, and settings are stored in `%LOCALAPPDATA%\Teleprompter`, the name the app had before. Each script is a text file in `scripts`, and the text that was replaced last is also kept as `script-previous.txt`. The Store version keeps new files in its own storage, which Windows deletes when you uninstall it; it uses the files of the plain program if they are there.

## Made with

Speech recognition: [Kroko ASR](https://huggingface.co/Banafo/Kroko-ASR) by Banafo ([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)), run by [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) (Apache 2.0). Typeface: [Outfit](https://github.com/Outfitio/Outfit-Fonts) (SIL Open Font License). See `app/sherpa/NOTICE.md` and `app/art/outfit-license.txt`.
