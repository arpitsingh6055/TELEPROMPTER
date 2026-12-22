# Teleprompter

A floating script window for Windows. You can read it; screen shares, recordings and screenshots do not contain it. While you present, clicking or scrolling it never takes the keyboard away from your slides or demo.

![The teleprompter over a test pattern](docs/images/app.png)

Native Win32, Direct2D and DirectComposition in two source files. No runtime, no network access. [Privacy policy](PRIVACY.md).

## Use it

Start `teleprompter.exe` and press **Write**. Type your speaking points, press **Done**, and read. What you type is saved as you go.

![Writing speaking points](docs/images/write.png)

### Write

- Start a line with `-` for a speaking point and with `#` for a section title, or use the Point and Section buttons. Enter continues a list; Enter on an empty point ends it. Text in `[brackets]` is a cue and is not counted as spoken words.
- **New** offers outlines for a presentation and for a report. Type over the amber text; Tab goes to the next blank.
- **PowerPoint:** choose Pace, PowerPoint notes, then Write. Every slide gets its own place, and the editor opens on the slide you are on. A slide without points of yours shows its PowerPoint notes. Your points stay in this app: the deck is never changed. They follow a slide when you move it, and come back when you open the deck again. Clear a slide's points to get its PowerPoint notes back.
- Drop a `.txt` or `.md` file on the window to use it; edits to that file show up while it is open. A `.pdf` or `.docx` file loads as plain text; Word files need Office on the PC. `.rtf` and `.odt` files work if Windows has a reader for them. If a file does not load, copy its text and paste it. Editing in the app never changes your file.
- While you write, this window has the keyboard, so a slide show behind it does not react to keys. Done gives the keyboard back.

### Present

When most of the script is points, it does not scroll by itself: Ctrl+Alt+Down goes to the next point. Set a talk length to have it scroll evenly over that time. Other scripts scroll at your reading speed.

- **Text:** size up to 120, margins, left, centre or right.
- **Look:** background strength, five text colours, four backgrounds, and mirror or flip for a glass teleprompter.
- **Pace:** speed in words per minute, a talk length that sets the speed for you, a 3-2-1 countdown, and two ways to follow you:
  - **Follow my voice** follows the words you say. It waits when you pause or talk off the script, and finds the place again when you skip ahead or go back. It uses the English speech recognizer that ships with Windows, on this PC. If that is missing, or the script is in another language, it scrolls while you speak. The microphone is read only while this is on; audio is never stored or sent. Use a headset if other people in the call come out of your speakers.
  - **PowerPoint notes** loads the speaker notes of the open deck and jumps to the notes of the slide you are on. Scrolling waits at the end of each slide's notes. Edits to the notes show up by themselves.
- Click any line to continue from there.
- The dot at the top left is live: green means the app looked for itself in a real screen capture and was not there. If it ever finds itself, it blanks the script and turns red.

| Shortcut | Action |
| --- | --- |
| Ctrl+Alt+Space | Play or pause |
| Ctrl+Alt+W | Write |
| Ctrl+Alt+Up / Down | Previous or next point; in other scripts, scroll |
| Ctrl+Alt+Page Up / Page Down | Previous or next section |
| Ctrl+Alt+Plus / Minus | Text size |
| Ctrl+Alt+V | Follow my voice |
| Ctrl+Alt+N | PowerPoint notes |
| Ctrl+Alt+L | Lock: clicks pass through to the window behind |
| Ctrl+Alt+H | Hide or show |
| Ctrl+Alt+C | Park under the camera |
| Ctrl+Alt+R | Back to the start, clear the timer |

There is no switch, button or setting that lets captures see the window.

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
- `probe/probe.cpp` measures how Windows itself treats each window style, menu and lifecycle step. It is not part of the workflow; its results are in `docs/measurements.md`.

## Package for the Microsoft Store

Windows 11 can block programs that are not signed (Smart App Control), and `teleprompter.exe` from this repository is not signed. The version for other people is therefore a Store package: Microsoft signs it, and Microsoft's own rule file for Smart App Control accepts that signature.

`.github/workflows/store.yml` builds one bundle for x64 and ARM64 from `package/`, and then:

- installs it on Windows Server 2022, Windows Server 2025 and Windows 11, and runs the whole app test on the installed copy;
- runs the Windows App Certification Kit, saves, uninstalls, and checks what is left;
- switches on the Smart App Control rules that ship with Windows and tries the plain program, the package, and an app that came from the Store;
- takes the pictures for the listing.

`package/store/submission.md` has the listing and the steps. What was measured is in `docs/smart-app-control.md`.

Your script, your points for each deck, and settings are stored in `%LOCALAPPDATA%\Teleprompter`. The script that was replaced last is kept there as `script-previous.txt`. The Store version keeps new files in its own storage, which Windows deletes when you uninstall it; it uses the files of the plain program if they are there.
