# Measurements

Raw results from GitHub-hosted virtual machines on 22 December 2026. All have one 1024 x 768 display and no physical GPU.

- App, browser and OBS tests of the current version: [run 51047583121](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51047583121)
- Windows behaviour probe: [run 51001222806](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51001222806). Its app-test step failed on that early version; the probe step is what is used here.

In the browser tables, "captured" is the picture as the browser takes it, compared exactly. "Received" is the same picture after video compression, decoded at the other end of a WebRTC connection. Compression changes colours by up to about 70 of 255 on this test pattern with no app running, so only differences above 96 are counted there. That limit was set after a first run at 48 also counted compression noise.

In the probe tables, "mag" is the number of window pixels visible in the capture and "blk" is the number of black pixels. `ERR 0x80070057` means Windows refused to offer that window for sharing. `ERR 0x887A0027` means no frame arrived.

Windows 11 reports itself as "Windows 10 Enterprise" in the registry value the probe prints; build 26200 is Windows 11.

The Windows 11 machines open windows of their own: a Start menu, an AutoPlay notification, and a terminal asking to update WSL. Earlier runs where one of these covered the test area or took the focus are not counted. The workflow file shows how each is kept away.

# Follow my voice

[Run 51047583182](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51047583182). The test plays each talk into the test build in place of the microphone, at the speed of speech, and reads ten times a second which words are above the reading line. The talks are synthetic, so the time of every sentence is known. "Loudness" is the same app without the recognizer, scrolling at its default 130 words a minute while somebody speaks. The two "unseen" talks have another script and other voices, and were added after the recognizer's settings were chosen; the rules for accepting a match were changed once more after that. "Skip and back" leaves out 44 words, later 19, and repeats two sentences. "Typing and fan" has loud key presses all through the talk; the rules were adjusted on it, and it has no pass mark.

## Windows Server 2022

| talk | follows | reading line within 12 words of the voice | typical distance | furthest | words moved while off script | recognizer ready after | matches | result |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| talk_adlib_and_pause | loudness | 22% | 20 words | -33 words | 10 | 0.0 s | 0 | for comparison |
| talk_adlib_and_pause | words | 100% | 1 words | +7 words | 6 | 0.5 s | 105 | PASS |
| talk_fast_american | loudness | 10% | 61 words | -115 words | 0 | 0.0 s | 0 | for comparison |
| talk_fast_american | words | 100% | 1 words | -5 words | 0 | 0.6 s | 171 | PASS |
| talk_hindi_man | loudness | 13% | 42 words | -64 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_man | words | 100% | 1 words | -5 words | 0 | 0.5 s | 158 | PASS |
| talk_hindi_woman | loudness | 10% | 51 words | -81 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_woman | words | 100% | 1 words | -7 words | 0 | 0.7 s | 163 | PASS |
| talk_only_adlib | loudness | - | - | - | 20 | 0.0 s | 0 | for comparison |
| talk_only_adlib | words | - | - | - | 0 | 0.8 s | 0 | PASS |
| talk_skip_and_back | loudness | 19% | 75 words | -108 words | 0 | 0.0 s | 0 | for comparison |
| talk_skip_and_back | words | 79% | 1 words | -45 words | 0 | 0.6 s | 103 | PASS |
| talk_typing_and_fan | loudness | 26% | 29 words | -61 words | 0 | 0.0 s | 0 | for comparison |
| talk_typing_and_fan | words | 97% | 2 words | -17 words | 0 | 0.5 s | 49 | hard case, no limit set |
| unseen_british_man | loudness | 28% | 37 words | -53 words | 5 | 0.0 s | 0 | for comparison |
| unseen_british_man | words | 95% | 1 words | -21 words | 5 | 0.7 s | 106 | PASS |
| unseen_hindi_woman | loudness | 31% | 15 words | -38 words | 3 | 0.0 s | 0 | for comparison |
| unseen_hindi_woman | words | 100% | 1 words | +7 words | 4 | 0.7 s | 104 | PASS |

## Windows Server 2025

| talk | follows | reading line within 12 words of the voice | typical distance | furthest | words moved while off script | recognizer ready after | matches | result |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| talk_adlib_and_pause | loudness | 25% | 19 words | -35 words | 9 | 0.0 s | 0 | for comparison |
| talk_adlib_and_pause | words | 100% | 1 words | +7 words | 6 | 0.6 s | 104 | PASS |
| talk_fast_american | loudness | 9% | 64 words | -116 words | 0 | 0.0 s | 0 | for comparison |
| talk_fast_american | words | 100% | 1 words | -4 words | 0 | 0.4 s | 170 | PASS |
| talk_hindi_man | loudness | 15% | 43 words | -64 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_man | words | 100% | 1 words | -5 words | 0 | 0.5 s | 158 | PASS |
| talk_hindi_woman | loudness | 9% | 53 words | -79 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_woman | words | 100% | 1 words | -9 words | 0 | 0.6 s | 163 | PASS |
| talk_only_adlib | loudness | - | - | - | 24 | 0.0 s | 0 | for comparison |
| talk_only_adlib | words | - | - | - | 0 | 0.6 s | 0 | PASS |
| talk_skip_and_back | loudness | 17% | 77 words | -108 words | 0 | 0.0 s | 0 | for comparison |
| talk_skip_and_back | words | 80% | 1 words | -45 words | 0 | 0.6 s | 103 | PASS |
| talk_typing_and_fan | loudness | 22% | 28 words | -59 words | 0 | 0.0 s | 0 | for comparison |
| talk_typing_and_fan | words | 97% | 2 words | -18 words | 0 | 0.5 s | 49 | hard case, no limit set |
| unseen_british_man | loudness | 26% | 38 words | -53 words | 4 | 0.0 s | 0 | for comparison |
| unseen_british_man | words | 96% | 1 words | -20 words | 5 | 0.5 s | 106 | PASS |
| unseen_hindi_woman | loudness | 24% | 18 words | -38 words | 2 | 0.0 s | 0 | for comparison |
| unseen_hindi_woman | words | 100% | 1 words | +7 words | 4 | 0.6 s | 104 | PASS |

## Windows 11 ARM64

| talk | follows | reading line within 12 words of the voice | typical distance | furthest | words moved while off script | recognizer ready after | matches | result |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| talk_adlib_and_pause | loudness | 41% | 14 words | -27 words | 16 | 0.0 s | 0 | for comparison |
| talk_adlib_and_pause | words | 100% | 1 words | +7 words | 7 | 0.5 s | 105 | PASS |
| talk_fast_american | loudness | 8% | 61 words | -104 words | 0 | 0.0 s | 0 | for comparison |
| talk_fast_american | words | 100% | 1 words | -5 words | 0 | 0.5 s | 171 | PASS |
| talk_hindi_man | loudness | 21% | 30 words | -49 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_man | words | 100% | 1 words | -5 words | 0 | 0.5 s | 157 | PASS |
| talk_hindi_woman | loudness | 14% | 43 words | -69 words | 0 | 0.0 s | 0 | for comparison |
| talk_hindi_woman | words | 100% | 1 words | -7 words | 0 | 0.5 s | 163 | PASS |
| talk_only_adlib | loudness | - | - | - | 27 | 0.0 s | 0 | for comparison |
| talk_only_adlib | words | - | - | - | 0 | 0.5 s | 0 | PASS |
| talk_skip_and_back | loudness | 23% | 73 words | -100 words | 0 | 0.0 s | 0 | for comparison |
| talk_skip_and_back | words | 79% | 1 words | -45 words | 0 | 0.5 s | 103 | PASS |
| talk_typing_and_fan | loudness | 27% | 22 words | -47 words | 0 | 0.0 s | 0 | for comparison |
| talk_typing_and_fan | words | 96% | 2 words | -18 words | 0 | 0.6 s | 49 | hard case, no limit set |
| unseen_british_man | loudness | 26% | 36 words | -50 words | 9 | 0.0 s | 0 | for comparison |
| unseen_british_man | words | 96% | 1 words | -21 words | 5 | 0.6 s | 106 | PASS |
| unseen_hindi_woman | loudness | 44% | 14 words | -26 words | 5 | 0.0 s | 0 | for comparison |
| unseen_hindi_woman | words | 100% | 1 words | +7 words | 4 | 0.5 s | 102 | PASS |

Speech detector alone, on recordings of rooms with nobody speaking (Speech Commands background noise, and synthetic key presses), one minute each. Share of the time it reported speech:

| sound | first version, by loudness | now, loudness and pitch |
| --- | --- | --- |
| pink noise, -35 dB | 27% | 0% |
| running tap, -35 dB | 25% | 0% |
| washing dishes, -35 dB | 53% | 0% |
| exercise bike, -35 dB | 43% | 0% |
| typing, -35 dB | 99.8% | 0% |
| a person miaowing, -35 dB | 73% | 6% |

# A real PC and a live Zoom meeting

Windows 11 PC with a real GPU and one display, 22 December 2026, with the version before the Write editor.

| check | result |
| --- | --- |
| protection off | 1,002,340 of 1,003,200 pixels changed |
| 8 protected states, GDI and DXGI duplication | 0 changed pixels |
| Zoom recording, whole screen shared, protection off | about 975,000 of 977,184 compared pixels changed |
| Zoom recording, protection on, 617 frames | at most 939 changed pixels, in one patch of at most 46 pixels across: the mouse pointer |

Changed means off by more than 48 of 255, because Zoom compresses the video. Frames within a moment of each change of state are left out. The recording was made by the person sharing, with nobody else in the meeting.

# Windows Server 2022, build 20348, x64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, test build with protection off | 248897 | 248897 | 248897 | 1 | - | - | PASS |
| protection off: the build's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 0 to 191 px | | | | | | | PASS |
| font panel open, slider moved | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| opacity panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| speed panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| dragged | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| drag moved the window by 40, 120 px | | | | | | | PASS |
| resized | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| resize changed the size by 30, 60 px | | | | | | | PASS |
| parked under camera | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| no click or wheel meant for the app reached the deck | | | | | | | PASS |
| locked (click-through) | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| locked: click and wheel pass to the deck | | | | | | | PASS |
| unlocked by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hidden by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| shown again | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hide and lock toggled 6 times | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file edited on disk | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| edited file reloaded by itself, 150 of 150 words | | | | | | | PASS |
| pasted from clipboard | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| paste button used the clipboard, 5 of 5 words after 0 ms | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |
| text panel: margins and centre | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| centre alignment applied | | | | | | | PASS |
| look panel: colours, mirror, flip | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| colours, mirror and flip applied | | | | | | | PASS |
| clicked a line | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| clicking a line moved the script there, 0 to 116 px | | | | | | | PASS |
| pace panel: talk length | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| a 4 minute talk of 600 words set the speed from 130 to 150 wpm | | | | | | | PASS |
| voice pacing on | | | | | | | PASS |
| voice: silent 0 px, speaking 617 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 578 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
DEACT 1 during stage: playing PowerPoint notes
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
DEACT 2 during stage: reading own points for a slide
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
DEACT 3 during stage: reading own points for a slide
| Write opens by shortcut and takes the keyboard | | | | | | | PASS |
| editor with a script | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| New clears the page | | | | | | | PASS |
| editor, empty page with outlines | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| typed text is exact, and Enter continues and ends the list | | | | | | | PASS |
| typing | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| undo takes back the last word, redo brings it back | | | | | | | PASS |
| copy and paste inside the editor | | | | | | | PASS |
| Hindi, accents and emoji type in, and Backspace removes a whole emoji | | | | | | | PASS |
| typing Hindi and emoji | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| while typing, Ctrl+Alt does not lock or play | | | | | | | PASS |
| double click selected 7 characters, dragging selected 33 | | | | | | | PASS |
| text selected with the mouse | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| right click and Shift+F10 open no menu window | | | | | | | PASS |
| the pointer stays an arrow over the hidden window | | | | | | | PASS |
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
DEACT 4 during stage: reading what was typed
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| report.docx opened directly: text loaded, 16 words | | | | | | | PASS |
| report.docx | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| report.pdf opened directly: text loaded, 16 words | | | | | | | PASS |
| report.pdf | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 125 ms. PASS

Continuous watch: 2058 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 29 of 29 keystrokes. PASS

## No way to show it

| check | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| the switch is in the test build and not in the app | | | | | | | PASS |
| app started with --visible | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| app sent the test build's message to drop protection | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| duplicated display: the script stays blank, and play and write do nothing | | | | | | | PASS |

## Protection dropped on purpose, in the test build

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 734 ms, app reports 1 afterwards. PASS

Idle CPU: 0.0% of one core on this virtual machine.

Voice pacing with this machine's own audio: no microphone, so the app went back to steady scrolling. PASS

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows Server 2025, build 26100, x64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, test build with protection off | 248886 | 248886 | 248886 | 1 | - | - | PASS |
| protection off: the build's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 0 to 191 px | | | | | | | PASS |
| font panel open, slider moved | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| opacity panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| speed panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| dragged | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| drag moved the window by 40, 120 px | | | | | | | PASS |
| resized | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| resize changed the size by 30, 60 px | | | | | | | PASS |
| parked under camera | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| no click or wheel meant for the app reached the deck | | | | | | | PASS |
| locked (click-through) | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| locked: click and wheel pass to the deck | | | | | | | PASS |
| unlocked by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hidden by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| shown again | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hide and lock toggled 6 times | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file edited on disk | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| edited file reloaded by itself, 150 of 150 words | | | | | | | PASS |
| pasted from clipboard | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| paste button used the clipboard, 5 of 5 words after 0 ms | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |
| text panel: margins and centre | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| centre alignment applied | | | | | | | PASS |
| look panel: colours, mirror, flip | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| colours, mirror and flip applied | | | | | | | PASS |
| clicked a line | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| clicking a line moved the script there, 0 to 116 px | | | | | | | PASS |
| pace panel: talk length | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| a 4 minute talk of 600 words set the speed from 130 to 150 wpm | | | | | | | PASS |
| voice pacing on | | | | | | | PASS |
| voice: silent 0 px, speaking 603 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 375 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
DEACT 1 during stage: playing PowerPoint notes
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
DEACT 2 during stage: reading own points for a slide
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
DEACT 3 during stage: reading own points for a slide
| Write opens by shortcut and takes the keyboard | | | | | | | PASS |
| editor with a script | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| New clears the page | | | | | | | PASS |
| editor, empty page with outlines | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| typed text is exact, and Enter continues and ends the list | | | | | | | PASS |
| typing | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| undo takes back the last word, redo brings it back | | | | | | | PASS |
| copy and paste inside the editor | | | | | | | PASS |
STALL 765 ms after stage: typing
STALL 547 ms after stage: typing
| Hindi, accents and emoji type in, and Backspace removes a whole emoji | | | | | | | PASS |
| typing Hindi and emoji | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| while typing, Ctrl+Alt does not lock or play | | | | | | | PASS |
| double click selected 7 characters, dragging selected 33 | | | | | | | PASS |
| text selected with the mouse | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| right click and Shift+F10 open no menu window | | | | | | | PASS |
| the pointer stays an arrow over the hidden window | | | | | | | PASS |
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
DEACT 4 during stage: reading what was typed
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| report.docx opened directly: Windows on this machine has no reader for it, 4 words | | | | | | | PASS |
| report.docx | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| report.pdf opened directly: text loaded, 16 words | | | | | | | PASS |
| report.pdf | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 765 ms. PASS

Continuous watch: 2360 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 29 of 29 keystrokes. PASS

## No way to show it

| check | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| the switch is in the test build and not in the app | | | | | | | PASS |
| app started with --visible | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| app sent the test build's message to drop protection | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| duplicated display: the script stays blank, and play and write do nothing | | | | | | | PASS |

## Protection dropped on purpose, in the test build

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 63 ms, capture clean again at 796 ms, app reports 1 afterwards. PASS

Idle CPU: 0.5% of one core on this virtual machine.

Voice pacing with this machine's own audio: no microphone, so the app went back to steady scrolling. PASS

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows 11, build 26200, ARM64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, test build with protection off | 248886 | 248886 | 248886 | 1 | - | - | PASS |
| protection off: the build's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 0 to 191 px | | | | | | | PASS |
| font panel open, slider moved | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| opacity panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| speed panel open | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| dragged | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| drag moved the window by 40, 120 px | | | | | | | PASS |
| resized | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| resize changed the size by 30, 60 px | | | | | | | PASS |
| parked under camera | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| no click or wheel meant for the app reached the deck | | | | | | | PASS |
| locked (click-through) | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| locked: click and wheel pass to the deck | | | | | | | PASS |
| unlocked by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hidden by shortcut | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| shown again | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| hide and lock toggled 6 times | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file edited on disk | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| edited file reloaded by itself, 150 of 150 words | | | | | | | PASS |
| pasted from clipboard | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| paste button used the clipboard, 5 of 5 words after 0 ms | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |
| text panel: margins and centre | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| centre alignment applied | | | | | | | PASS |
| look panel: colours, mirror, flip | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| colours, mirror and flip applied | | | | | | | PASS |
| clicked a line | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| clicking a line moved the script there, 0 to 116 px | | | | | | | PASS |
| pace panel: talk length | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| a 4 minute talk of 600 words set the speed from 130 to 150 wpm | | | | | | | PASS |
| voice pacing on | | | | | | | PASS |
| voice: silent 0 px, speaking 642 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 640 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
DEACT 1 during stage: playing PowerPoint notes
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
DEACT 2 during stage: reading own points for a slide
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
DEACT 3 during stage: reading own points for a slide
| Write opens by shortcut and takes the keyboard | | | | | | | PASS |
| editor with a script | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| New clears the page | | | | | | | PASS |
| editor, empty page with outlines | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| typed text is exact, and Enter continues and ends the list | | | | | | | PASS |
| typing | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| undo takes back the last word, redo brings it back | | | | | | | PASS |
| copy and paste inside the editor | | | | | | | PASS |
| Hindi, accents and emoji type in, and Backspace removes a whole emoji | | | | | | | PASS |
| typing Hindi and emoji | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| while typing, Ctrl+Alt does not lock or play | | | | | | | PASS |
| double click selected 7 characters, dragging selected 33 | | | | | | | PASS |
| text selected with the mouse | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| right click and Shift+F10 open no menu window | | | | | | | PASS |
| the pointer stays an arrow over the hidden window | | | | | | | PASS |
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
DEACT 4 during stage: reading what was typed
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| report.docx opened directly: Windows on this machine has no reader for it, 4 words | | | | | | | PASS |
| report.docx | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| report.pdf opened directly: text loaded, 16 words | | | | | | | PASS |
| report.pdf | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 78 ms. PASS

Continuous watch: 2922 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 29 of 29 keystrokes. PASS

## No way to show it

| check | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| the switch is in the test build and not in the app | | | | | | | PASS |
| app started with --visible | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| app sent the test build's message to drop protection | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| duplicated display: the script stays blank, and play and write do nothing | | | | | | | PASS |

## Protection dropped on purpose, in the test build

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 32 ms, capture clean again at 750 ms, app reports 1 afterwards. PASS

Idle CPU: 0.5% of one core on this virtual machine.

Voice pacing with this machine's own audio: no microphone, so the app went back to steady scrolling. PASS

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows Server 2022, build 20348, x64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (54) | 30 / 30 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237162 (255) | 30 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| shown | 0 (0) | 0 (68) | 29 / 30 | yes | PASS |
| playing | 0 (0) | 0 (68) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| opacity panel open | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| speed panel open | 0 (0) | 0 (66) | 29 / 29 | yes | PASS |
| locked | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| hidden | 0 (0) | 0 (66) | 30 / 30 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (52) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (48) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (58) | 29 / 29 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237185 (255) | 30 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (62) | 30 / 30 | yes | PASS |
| shown | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| playing | 0 (0) | 0 (66) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| opacity panel open | 0 (0) | 0 (70) | 30 / 31 | yes | PASS |
| speed panel open | 0 (0) | 0 (68) | 29 / 29 | yes | PASS |
| locked | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| hidden | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (52) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (48) | 12 / 11 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

# Windows Server 2022, build 20348, x64: OBS Studio

## OBS Studio 33.0.3, display capture by DXGI duplication

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 16 | yes | PASS |
| **positive control**, protection off | 248897 | 10 | yes | PASS |
| app closed, back to baseline | 0 | 11 | yes | PASS |
| shown | 0 | 11 | yes | PASS |
| playing | 0 | 21 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 321 frames decoded. With protection on, 256 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242567. PASS

## OBS Studio 33.0.3, display capture by Windows.Graphics.Capture

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 16 | yes | PASS |
| **positive control**, protection off | 248897 | 10 | yes | PASS |
| app closed, back to baseline | 0 | 11 | yes | PASS |
| shown | 0 | 11 | yes | PASS |
| playing | 0 | 20 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 322 frames decoded. With protection on, 257 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242556. PASS

# Windows Server 2025, build 26100, x64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237154 (255) | 17 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (70) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (66) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (56) | 39 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (54) | 18 / 19 | yes | PASS |
| opacity panel open | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (54) | 19 / 19 | yes | PASS |
| locked | 0 (0) | 0 (54) | 18 / 19 | yes | PASS |
| hidden | 0 (0) | 0 (54) | 19 / 19 | yes | PASS |
| shown again | 0 (0) | 0 (52) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 11 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (58) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 11 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (58) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237148 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (62) | 11 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (62) | 39 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (48) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (54) | 18 / 17 | yes | PASS |
| locked | 0 (0) | 0 (51) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (56) | 19 / 19 | yes | PASS |
| shown again | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (52) | 15 / 15 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (48) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

# Windows Server 2025, build 26100, x64: OBS Studio

## OBS Studio 33.0.3, display capture by DXGI duplication

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 16 | yes | PASS |
| **positive control**, protection off | 248886 | 10 | yes | PASS |
| app closed, back to baseline | 0 | 11 | yes | PASS |
| shown | 0 | 11 | yes | PASS |
| playing | 0 | 21 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 322 frames decoded. With protection on, 257 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242567. PASS

## OBS Studio 33.0.3, display capture by Windows.Graphics.Capture

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 16 | yes | PASS |
| **positive control**, protection off | 248886 | 10 | yes | PASS |
| app closed, back to baseline | 0 | 11 | yes | PASS |
| shown | 0 | 11 | yes | PASS |
| playing | 0 | 21 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 324 frames decoded. With protection on, 259 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242568. PASS

# Windows 11, build 26200, ARM64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (22) | 11 / 11 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237188 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (40) | 11 / 11 | yes | PASS |
| shown | 0 (0) | 0 (34) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (26) | 38 / 38 | yes | PASS |
| font panel open | 0 (0) | 0 (26) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (24) | 18 / 17 | yes | PASS |
| speed panel open | 0 (0) | 0 (26) | 17 / 17 | yes | PASS |
| locked | 0 (0) | 0 (24) | 16 / 16 | yes | PASS |
| hidden | 0 (0) | 0 (24) | 18 / 18 | yes | PASS |
| shown again | 0 (0) | 0 (26) | 18 / 17 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (58) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (48) | 11 / 11 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| shown again | 0 (0) | 0 (48) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (56) | 11 / 11 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237150 (255) | 17 / 17 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (64) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (56) | 17 / 17 | yes | PASS |
| playing | 0 (0) | 0 (52) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (58) | 17 / 17 | yes | PASS |
| opacity panel open | 0 (0) | 0 (52) | 17 / 17 | yes | PASS |
| speed panel open | 0 (0) | 0 (56) | 17 / 18 | yes | PASS |
| locked | 0 (0) | 0 (60) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (68) | 19 / 19 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 11 / 11 | yes | PASS |
| playing | 0 (0) | 0 (54) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (46) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (56) | 11 / 11 | yes | PASS |
| speed panel open | 0 (0) | 0 (48) | 12 / 11 | yes | PASS |
| locked | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

# Windows Server 2022, build 20348, x64: Windows behaviour


Screen 1024x768, display adapter "Microsoft Hyper-V Video", D3D hardware, DWM composing 1, remote session 0, monitors 1

HUD area is 96000 px. Magenta = HUD content visible in the capture. Black = blanked area.

## A. Window construction against capture path

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| plain popup | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| plain popup | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| plain popup | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, uniform alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered, uniform alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, uniform alpha | MONITOR | ok | 0x1 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, UpdateLayeredWindow | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered, UpdateLayeredWindow | EXCLUDE | FAIL 8 | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered, UpdateLayeredWindow | MONITOR | FAIL 8 | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| DirectComposition, per-pixel alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| DirectComposition, per-pixel alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition, per-pixel alpha | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered + transparent (click-through) | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered + transparent (click-through) | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered + transparent (click-through) | MONITOR | ok | 0x1 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition + transparent | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| DirectComposition + transparent | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition + transparent | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |

## B. Lifecycle: does protection survive, and does it reach related windows

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| hide then show | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| SetWindowPos + FRAMECHANGED | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp, layered+transparent added while live | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp, layered+transparent removed again | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp never hidden: click-through added after EXCLUDE | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| same window, EXCLUDE set again while click-through | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| same window, click-through removed | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DWM thumbnail of a protected HUD, drawn in an unprotected window | EXCLUDE on HUD | thumbnail hr 0x0 | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | - | - | - |
| owned popup, only its owner protected | none on popup | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| WS_CHILD inside protected parent | EXCLUDE on parent | child: FAIL 87 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |

## B2. Sharing one window through Windows.Graphics.Capture

| window offered for sharing | ex-style | result |
| --- | --- | --- |
| ordinary overlapped window | 0x100 | 77184 mag / 6062 blk |
| ordinary overlapped window, EXCLUDE | 0x100 | ERR 0x80070057 |
| popup | 0x0 | 96000 mag / 0 blk |
| popup, EXCLUDE | 0x0 | ERR 0x80070057 |
| popup TOPMOST | 0x8 | 96000 mag / 0 blk |
| popup TOOLWINDOW | 0x80 | ERR 0x80070057 |
| popup NOACTIVATE | 0x8000000 | ERR 0x80070057 |
| popup NOACTIVATE + APPWINDOW | 0x8040000 | 96000 mag / 0 blk |
| document window with an UNPROTECTED HUD floating over it | 0x0 | window share: 0 mag / 13062 blk; full screen at the same moment: 96000 mag / 0 blk |

## C. Secondary windows

| case | set result / window | affinity | GDI BitBlt | DXGI duplication | WGC monitor |
| --- | --- | --- | --- | --- | --- |
| popup menu of a protected window | found 1, ex 0x189 | 0x0 | 39944 mag / 808 blk | 39944 mag / 808 blk | 39944 mag / 808 blk |
| popup menu, affinity set after it opened | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |
| popup menu, protected by an in-context WinEvent hook | found 1, ex 0x189 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |

Hook result: set 0, last error 8

Affinity of each visible top-level window while a protected HUD owns a combo list, a tooltip and a message box:

- no hook: `#32770` affinity 0x0
- no hook: `tooltips_class32` affinity 0x0
- no hook: `ProbeHud` affinity 0x11
- with creation hook: `#32770` affinity 0x11
- with creation hook: `tooltips_class32` affinity 0x11
- with creation hook: `ProbeHud` affinity 0x11

## D. First-frame race, 60 windows each, GDI polled continuously

| order | polls | polls that saw the HUD |
| --- | --- | --- |
| protect, then show | 56 | 0 |
| show, then protect 20 ms later | 89 | 0 |
| show, then protect 120 ms later (control) | 272 | 146 |

## E. Focus and input routing

A second process stands in for the slide deck and has focus. The probe clicks the middle of the HUD, scrolls the wheel there, then presses Right Arrow.

| HUD construction | protect | focus before | window under pointer | HUD clicks / wheels | deck clicks / wheels | deck keys | deck deactivations | foreground events | focus after |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| control: topmost popup without NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 0 | 1 | 1 | HUD |
| plain + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + TRANSPARENT only | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| layered + TRANSPARENT | ok | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |
| DComp + layered + TRANSPARENT | FAIL 8 | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |

Probe finished.

# Windows Server 2025, build 26100, x64: Windows behaviour


Screen 1024x768, display adapter "Microsoft Hyper-V Video", D3D hardware, DWM composing 1, remote session 0, monitors 1

HUD area is 96000 px. Magenta = HUD content visible in the capture. Black = blanked area.

## A. Window construction against capture path

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| plain popup | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| plain popup | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| plain popup | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, uniform alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered, uniform alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, uniform alpha | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, UpdateLayeredWindow | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered, UpdateLayeredWindow | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered, UpdateLayeredWindow | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition, per-pixel alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| DirectComposition, per-pixel alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition, per-pixel alpha | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered + transparent (click-through) | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| layered + transparent (click-through) | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| layered + transparent (click-through) | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition + transparent | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| DirectComposition + transparent | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DirectComposition + transparent | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | ERR 0x80070057 | 0 mag / 96000 blk |

## B. Lifecycle: does protection survive, and does it reach related windows

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| hide then show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| SetWindowPos + FRAMECHANGED | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp, layered+transparent added while live | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp, layered+transparent removed again | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| GDI: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DComp never hidden: click-through added after EXCLUDE | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| same window, EXCLUDE set again while click-through | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| same window, click-through removed | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |
| DWM thumbnail of a protected HUD, drawn in an unprotected window | EXCLUDE on HUD | thumbnail hr 0x0 | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | - | - | - |
| owned popup, only its owner protected | none on popup | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | ERR 0x80070057 | 96000 mag / 0 blk |
| WS_CHILD inside protected parent | EXCLUDE on parent | child: FAIL 87 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x80070057 | 0 mag / 96000 blk |

## B2. Sharing one window through Windows.Graphics.Capture

| window offered for sharing | ex-style | result |
| --- | --- | --- |
| ordinary overlapped window | 0x100 | 77184 mag / 0 blk |
| ordinary overlapped window, EXCLUDE | 0x100 | ERR 0x80070057 |
| popup | 0x0 | 96000 mag / 0 blk |
| popup, EXCLUDE | 0x0 | ERR 0x80070057 |
| popup TOPMOST | 0x8 | 96000 mag / 0 blk |
| popup TOOLWINDOW | 0x80 | ERR 0x80070057 |
| popup NOACTIVATE | 0x8000000 | ERR 0x80070057 |
| popup NOACTIVATE + APPWINDOW | 0x8040000 | 96000 mag / 0 blk |
| document window with an UNPROTECTED HUD floating over it | 0x0 | window share: 0 mag / 0 blk; full screen at the same moment: 96000 mag / 0 blk |

## C. Secondary windows

| case | set result / window | affinity | GDI BitBlt | DXGI duplication | WGC monitor |
| --- | --- | --- | --- | --- | --- |
| popup menu of a protected window | found 1, ex 0x189 | 0x0 | 41000 mag / 808 blk | 41000 mag / 808 blk | 41000 mag / 808 blk |
| popup menu, affinity set after it opened | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |
| popup menu, protected by an in-context WinEvent hook | found 1, ex 0x189 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |

Hook result: set 0, last error 8

Affinity of each visible top-level window while a protected HUD owns a combo list, a tooltip and a message box:

- no hook: `#32770` affinity 0x0
- no hook: `tooltips_class32` affinity 0x0
- no hook: `ProbeHud` affinity 0x11
- with creation hook: `#32770` affinity 0x11
- with creation hook: `tooltips_class32` affinity 0x11
- with creation hook: `ProbeHud` affinity 0x11

## D. First-frame race, 60 windows each, GDI polled continuously

| order | polls | polls that saw the HUD |
| --- | --- | --- |
| protect, then show | 75 | 0 |
| show, then protect 20 ms later | 107 | 0 |
| show, then protect 120 ms later (control) | 319 | 169 |

## E. Focus and input routing

A second process stands in for the slide deck and has focus. The probe clicks the middle of the HUD, scrolls the wheel there, then presses Right Arrow.

| HUD construction | protect | focus before | window under pointer | HUD clicks / wheels | deck clicks / wheels | deck keys | deck deactivations | foreground events | focus after |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| control: topmost popup without NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 0 | 1 | 1 | HUD |
| plain + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + TRANSPARENT only | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| layered + TRANSPARENT | ok | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |
| DComp + layered + TRANSPARENT | ok | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |

Probe finished.

# Windows 11, build 26200, ARM64: Windows behaviour


Screen 1024x768, display adapter "Microsoft Hyper-V Video", D3D hardware, DWM composing 1, remote session 0, monitors 1

HUD area is 96000 px. Magenta = HUD content visible in the capture. Black = blanked area.

## A. Window construction against capture path

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| plain popup | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| plain popup | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| plain popup | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |
| layered, uniform alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| layered, uniform alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| layered, uniform alpha | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |
| layered, UpdateLayeredWindow | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| layered, UpdateLayeredWindow | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| layered, UpdateLayeredWindow | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |
| DirectComposition, per-pixel alpha | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| DirectComposition, per-pixel alpha | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DirectComposition, per-pixel alpha | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |
| layered + transparent (click-through) | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| layered + transparent (click-through) | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| layered + transparent (click-through) | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |
| DirectComposition + transparent | none (control) | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| DirectComposition + transparent | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DirectComposition + transparent | MONITOR | ok | 0x1 | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk | 0 mag / 96000 blk |

## B. Lifecycle: does protection survive, and does it reach related windows

| case | protection | set result | read back | GDI BitBlt | DXGI duplication | WGC monitor | WGC of this window | PrintWindow |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| hide then show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| SetWindowPos + FRAMECHANGED | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp, layered+transparent added while live | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp, layered+transparent removed again | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| GDI: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: hidden, shown, nothing else | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: hidden, shown, EXCLUDE set again after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: hidden, NONE then EXCLUDE while hidden, shown | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: hidden, shown, NONE then EXCLUDE after show | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: DWM cloak and uncloak instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp: moved off screen and back instead of hide | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DComp never hidden: click-through added after EXCLUDE | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| same window, EXCLUDE set again while click-through | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| same window, click-through removed | EXCLUDE | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |
| DWM thumbnail of a protected HUD, drawn in an unprotected window | EXCLUDE on HUD | thumbnail hr 0x0 | 0x11 | 0 mag / 96000 blk | 0 mag / 96000 blk | - | - | - |
| owned popup, only its owner protected | none on popup | - | 0x0 | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk | 96000 mag / 0 blk |
| WS_CHILD inside protected parent | EXCLUDE on parent | child: FAIL 87 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk | ERR 0x887A0027 | 0 mag / 96000 blk |

## B2. Sharing one window through Windows.Graphics.Capture

| window offered for sharing | ex-style | result |
| --- | --- | --- |
| ordinary overlapped window | 0x100 | 77184 mag / 0 blk |
| ordinary overlapped window, EXCLUDE | 0x100 | ERR 0x887A0027 |
| popup | 0x0 | 96000 mag / 0 blk |
| popup, EXCLUDE | 0x0 | ERR 0x887A0027 |
| popup TOPMOST | 0x8 | 96000 mag / 0 blk |
| popup TOOLWINDOW | 0x80 | 96000 mag / 0 blk |
| popup NOACTIVATE | 0x8000000 | 96000 mag / 0 blk |
| popup NOACTIVATE + APPWINDOW | 0x8040000 | 96000 mag / 0 blk |
| document window with an UNPROTECTED HUD floating over it | 0x0 | window share: 0 mag / 0 blk; full screen at the same moment: 96000 mag / 0 blk |

## C. Secondary windows

| case | set result / window | affinity | GDI BitBlt | DXGI duplication | WGC monitor |
| --- | --- | --- | --- | --- | --- |
| popup menu of a protected window | found 1, ex 0x189 | 0x0 | 41000 mag / 808 blk | 41000 mag / 808 blk | 41000 mag / 808 blk |
| popup menu, affinity set after it opened | ok | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |
| popup menu, protected by an in-context WinEvent hook | found 1, ex 0x189 | 0x11 | 0 mag / 0 blk | 0 mag / 0 blk | 0 mag / 0 blk |

Hook result: set 0, last error 8

Affinity of each visible top-level window while a protected HUD owns a combo list, a tooltip and a message box:

- no hook: `#32770` affinity 0x0
- no hook: `tooltips_class32` affinity 0x0
- no hook: `ProbeHud` affinity 0x11
- with creation hook: `#32770` affinity 0x11
- with creation hook: `tooltips_class32` affinity 0x11
- with creation hook: `ProbeHud` affinity 0x11

## D. First-frame race, 60 windows each, GDI polled continuously

| order | polls | polls that saw the HUD |
| --- | --- | --- |
| protect, then show | 92 | 0 |
| show, then protect 20 ms later | 171 | 1 |
| show, then protect 120 ms later (control) | 512 | 332 |

## E. Focus and input routing

A second process stands in for the slide deck and has focus. The probe clicks the middle of the HUD, scrolls the wheel there, then presses Right Arrow.

| HUD construction | protect | focus before | window under pointer | HUD clicks / wheels | deck clicks / wheels | deck keys | deck deactivations | foreground events | focus after |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| control: topmost popup without NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 0 | 1 | 1 | HUD |
| plain + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + NOACTIVATE | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| DComp + TRANSPARENT only | ok | deck | HUD | 1 / 1 | 0 / 0 | 1 | 0 | 0 | deck |
| layered + TRANSPARENT | ok | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |
| DComp + layered + TRANSPARENT | ok | deck | deck | 0 / 0 | 1 / 1 | 1 | 0 | 0 | deck |

Probe finished.

