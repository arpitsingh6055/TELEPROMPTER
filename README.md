# Teleprompter

A floating script window for Windows. You can read it; screen shares, recordings and screenshots do not contain it. Clicking or scrolling it never takes the keyboard away from your slides or demo.

![The teleprompter over a test pattern](docs/images/app.png)

Native Win32, Direct2D and DirectComposition in one source file. No runtime, no installer, no network access.

## Use it

Start `teleprompter.exe`, copy your script anywhere, and press the paste button. You can also drop a `.txt` or `.md` file on the window; edits to that file show up while it is open.

- **Text:** size up to 120, margins, left, centre or right.
- **Look:** background strength, five text colours, four backgrounds, and mirror or flip for a glass teleprompter.
- **Pace:** speed in words per minute, a talk length that sets the speed for you, a 3-2-1 countdown, and two ways to follow you:
  - **Follow my voice** scrolls only while you speak. The microphone is read only while this is on, and only for loudness; audio is never stored or sent.
  - **PowerPoint notes** loads the speaker notes of the open deck and jumps to the notes of the slide you are on. Scrolling waits at the end of each slide's notes. Edits to the notes show up by themselves.
- Click any line to continue from there.
- A line starting with `#` is a section title. Text in `[brackets]` is a cue and is not counted as spoken words.
- The dot at the top left is live: green means the app looked for itself in a real screen capture and was not there. If it ever finds itself, it blanks the script and turns red.

| Shortcut | Action |
| --- | --- |
| Ctrl+Alt+Space | Play or pause |
| Ctrl+Alt+Up / Down | Scroll |
| Ctrl+Alt+Page Up / Page Down | Previous or next section |
| Ctrl+Alt+Plus / Minus | Text size |
| Ctrl+Alt+V | Follow my voice |
| Ctrl+Alt+N | PowerPoint notes |
| Ctrl+Alt+L | Lock: clicks pass through to the window behind |
| Ctrl+Alt+H | Hide or show |
| Ctrl+Alt+C | Park under the camera |
| Ctrl+Alt+R | Back to the start, clear the timer |

`teleprompter.exe --visible` turns protection off, for recording the app itself.

Needs Windows 10 version 2004 or later. On anything older the app keeps the script blank instead of showing it unprotected.

## What it cannot hide from

A duplicated display, an HDMI capture card, a projector showing the same screen, or a camera pointed at the monitor. The app blanks the script when Windows reports a duplicated display or a remote session, until you choose to show it.

## Build and test

`.github/workflows/probe.yml` builds with MSVC and runs these tests on Windows Server 2022, Windows Server 2025 and Windows 11:

- `probe/apptest.cpp` drives the real app with synthetic input and compares whole captured frames with a baseline.
- `probe/sharetest.py` shares the screen from Chrome and Edge over WebRTC, and records it with OBS Studio (Server 2022 and 2025), and looks for the window in every frame that arrives.
- `probe/probe.cpp` measures how Windows itself treats each window style, menu and lifecycle step. It is not part of the workflow; its results are in `docs/measurements.md`.

Your script and settings are stored in `%LOCALAPPDATA%\Teleprompter`.
