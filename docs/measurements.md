# Measurements

Raw results from GitHub-hosted virtual machines on 22 December 2026. All have one 1024 x 768 display and no physical GPU.

- App, browser and OBS tests of the current version: [run 51033088997](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51033088997)
- Windows behaviour probe: [run 51001222806](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51001222806). Its app-test step failed on that early version; the probe step is what is used here.

In the browser tables, "captured" is the picture as the browser takes it, compared exactly. "Received" is the same picture after video compression, decoded at the other end of a WebRTC connection. Compression changes colours by up to about 70 of 255 on this test pattern with no app running, so only differences above 96 are counted there. That limit was set after a first run at 48 also counted compression noise.

In the probe tables, "mag" is the number of window pixels visible in the capture and "blk" is the number of black pixels. `ERR 0x80070057` means Windows refused to offer that window for sharing. `ERR 0x887A0027` means no frame arrived.

Windows 11 reports itself as "Windows 10 Enterprise" in the registry value the probe prints; build 26200 is Windows 11.

The Windows 11 machines open windows of their own: a Start menu, an AutoPlay notification, and a terminal asking to update WSL. Earlier runs where one of these covered the test area or took the focus are not counted. The workflow file shows how each is kept away.

# Windows Server 2022, build 20348, x64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, app started with --visible | 248897 | 248897 | 248897 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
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
| voice: silent 0 px, speaking 653 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 484 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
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
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| Word report opened directly: text loaded, 16 words | | | | | | | PASS |
| Word report | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 94 ms. PASS

Continuous watch: 2074 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 28 of 28 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 906 ms, app reports 1 afterwards. PASS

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
| **positive control**, app started with --visible | 248886 | 248886 | 248886 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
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
| voice: silent 0 px, speaking 677 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 547 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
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
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| Word report opened directly: Windows on this machine has no reader for it, 4 words | | | | | | | PASS |
| Word report | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 110 ms. PASS

Continuous watch: 2820 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 28 of 28 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 812 ms, app reports 1 afterwards. PASS

Idle CPU: 2.1% of one core on this virtual machine.

Voice pacing with this machine's own audio: no microphone, so the app went back to steady scrolling. PASS

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows 11, build 26200, ARM64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, app started with --visible | 248886 | 248886 | 248886 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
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
| voice: silent 0 px, speaking 678 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 625 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
| deck: Write opens on the slide you are on | | | | | | | PASS |
| writing points for a slide | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| deck: slide titles cannot be deleted by accident | | | | | | | PASS |
| deck: Done gives the keyboard back to the deck | | | | | | | PASS |
| deck: the points show under their slide | | | | | | | PASS |
| deck: PowerPoint's own notes are unchanged | | | | | | | PASS |
| reading own points for a slide | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
STALL 750 ms after stage: reading own points for a slide
| deck: points are kept, and move with their slide | | | | | | | PASS |
| a click right after Esc counts | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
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
| arrow keys stay in the editor while writing | | | | | | | PASS |
| Esc gives the keyboard back to the deck | | | | | | | PASS |
| reading what was typed | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| the file that was open is untouched | | | | | | | PASS |
| typed text is back after a restart | | | | | | | PASS |
STALL 703 ms after stage: reading what was typed
| a script replaced by paste comes back with undo | | | | | | | PASS |
| report outline: typing fills the first blank, Tab selects the next | | | | | | | PASS |
| report outline | 0 | 0 | 0 | 1, unprotected 0 | not sent | app, on purpose | PASS |
| Ctrl+Alt+Down steps from point 0 to point 1, Up goes back | | | | | | | PASS |
| stepping through points | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| points do not scroll by themselves until a talk length is set | | | | | | | PASS |
| Word report opened directly: Windows on this machine has no reader for it, 4 words | | | | | | | PASS |
| Word report | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 750 ms. PASS

Continuous watch: 2879 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Outside the editor the deck lost the keyboard 0 times. It received 28 of 28 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 32 ms, capture clean again at 844 ms, app reports 1 afterwards. PASS

Idle CPU: 1.6% of one core on this virtual machine.

Voice pacing with this machine's own audio: no microphone, so the app went back to steady scrolling. PASS

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows Server 2022, build 20348, x64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (58) | 30 / 30 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237150 (255) | 30 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (66) | 30 / 29 | yes | PASS |
| shown | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| playing | 0 (0) | 0 (70) | 39 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (68) | 30 / 29 | yes | PASS |
| opacity panel open | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| speed panel open | 0 (0) | 0 (72) | 30 / 30 | yes | PASS |
| locked | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| hidden | 0 (0) | 0 (66) | 30 / 30 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (50) | 12 / 11 | yes | PASS |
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
| no app, noise floor | 0 (0) | 0 (58) | 30 / 30 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237147 (255) | 29 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| shown | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| playing | 0 (0) | 0 (70) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| opacity panel open | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| speed panel open | 0 (0) | 0 (68) | 30 / 29 | yes | PASS |
| locked | 0 (0) | 0 (68) | 29 / 30 | yes | PASS |
| hidden | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (58) | 15 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

# Windows Server 2022, build 20348, x64: OBS Studio

## OBS Studio 33.0.3, display capture by DXGI duplication

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 18 | yes | PASS |
| **positive control**, protection off | 248897 | 11 | yes | PASS |
| app closed, back to baseline | 0 | 12 | yes | PASS |
| shown | 0 | 12 | yes | PASS |
| playing | 0 | 23 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 315 frames decoded. With protection on, 250 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242562. PASS

## OBS Studio 33.0.3, display capture by Windows.Graphics.Capture

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 17 | yes | PASS |
| **positive control**, protection off | 248897 | 11 | yes | PASS |
| app closed, back to baseline | 0 | 12 | yes | PASS |
| shown | 0 | 12 | yes | PASS |
| playing | 0 | 23 | yes | PASS |
| font panel open | 0 | 7 | yes | PASS |
| opacity panel open | 0 | 7 | yes | PASS |
| speed panel open | 0 | 7 | yes | PASS |
| locked | 0 | 7 | yes | PASS |
| hidden | 0 | 7 | yes | PASS |
| shown again | 0 | 7 | yes | PASS |

The recording: 319 frames decoded. With protection on, 254 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242562. PASS

# Windows Server 2025, build 26100, x64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237092 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (70) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (68) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (54) | 39 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (54) | 19 / 19 | yes | PASS |
| speed panel open | 0 (0) | 0 (56) | 18 / 18 | yes | PASS |
| locked | 0 (0) | 0 (54) | 17 / 17 | yes | PASS |
| hidden | 0 (0) | 0 (54) | 19 / 19 | yes | PASS |
| shown again | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 13 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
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
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237102 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (66) | 11 / 12 | yes | PASS |
| shown | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (59) | 39 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (55) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (56) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 17 / 17 | yes | PASS |
| locked | 0 (0) | 0 (51) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (56) | 19 / 19 | yes | PASS |
| shown again | 0 (0) | 0 (58) | 20 / 20 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (50) | 11 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (54) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (48) | 13 / 13 | yes | PASS |
| opacity panel open | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (48) | 11 / 11 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |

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

The recording: 323 frames decoded. With protection on, 258 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242568. PASS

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

The recording: 322 frames decoded. With protection on, 257 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242568. PASS

# Windows 11, build 26200, ARM64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 11 / 11 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237110 (255) | 16 / 17 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (66) | 11 / 12 | yes | PASS |
| shown | 0 (0) | 0 (68) | 17 / 17 | yes | PASS |
| playing | 0 (0) | 0 (70) | 39 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (68) | 15 / 16 | yes | PASS |
| opacity panel open | 0 (0) | 0 (70) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (68) | 18 / 18 | yes | PASS |
| locked | 0 (0) | 0 (68) | 16 / 16 | yes | PASS |
| hidden | 0 (0) | 0 (66) | 18 / 18 | yes | PASS |
| shown again | 0 (0) | 0 (70) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (56) | 11 / 11 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 11 / 11 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (54) | 11 / 12 | yes | PASS |
| shown | 0 (0) | 0 (52) | 11 / 11 | yes | PASS |
| playing | 0 (0) | 0 (50) | 15 / 15 | yes | PASS |
| font panel open | 0 (0) | 0 (54) | 11 / 11 | yes | PASS |
| opacity panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237116 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (70) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (50) | 16 / 16 | yes | PASS |
| playing | 0 (0) | 0 (66) | 39 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (49) | 13 / 13 | yes | PASS |
| opacity panel open | 0 (0) | 0 (51) | 17 / 17 | yes | PASS |
| speed panel open | 0 (0) | 0 (66) | 17 / 17 | yes | PASS |
| locked | 0 (0) | 0 (70) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (68) | 17 / 17 | yes | PASS |
| shown again | 0 (0) | 0 (70) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 11 / 11 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 11 / 11 | yes | PASS |
| playing | 0 (0) | 0 (52) | 16 / 15 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| opacity panel open | 0 (0) | 0 (48) | 11 / 11 | yes | PASS |
| speed panel open | 0 (0) | 0 (48) | 11 / 11 | yes | PASS |
| locked | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| shown again | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |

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

