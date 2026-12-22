# Measurements

Raw results from GitHub-hosted virtual machines on 22 December 2026. All have one 1024 x 768 display and no physical GPU.

- App, browser and OBS tests of the current version: [run 51012894641](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51012894641)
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
| voice: silent 0 px, speaking 672 px, silent again 0 px | | | | | | | PASS |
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
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 93 ms. PASS

Continuous watch: 1300 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 24 of 24 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 656 ms, app reports 1 afterwards. PASS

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
| voice: silent 0 px, speaking 681 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 344 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 62 ms. PASS

Continuous watch: 1530 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 24 of 24 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 33 ms, capture clean again at 1063 ms, app reports 1 afterwards. PASS

Idle CPU: 4.2% of one core on this virtual machine.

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
| voice: silent 0 px, speaking 686 px, silent again 0 px | | | | | | | PASS |
| voice pacing while playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| notes of 4 slides loaded through COM (0x00000000), 4 sections, on slide 1 | | | | | | | PASS |
| PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| next slide: notes jumped there after 1000 ms | | | | | | | PASS |
| jump to the last slide | | | | | | | PASS |
| black end screen keeps the notes | | | | | | | PASS |
| scrolling waits at the end of a slide's notes, at 14175 of 14175 px | | | | | | | PASS |
| and continues on the next slide | | | | | | | PASS |
| playing PowerPoint notes | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| follows the open slide outside a slide show | | | | | | | PASS |
| edited notes reload | | | | | | | PASS |
| PowerPoint closed: the notes stay | | | | | | | PASS |
| own script back, 600 of 600 words | | | | | | | PASS |
| window left on a missing monitor comes back | | | | | | | PASS |
| moved back | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |

Slowest answer from the app's window during the run: 297 ms. PASS

Continuous watch: 1619 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 24 of 24 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 875 ms, app reports 1 afterwards. PASS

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
| no app, noise floor | 0 (0) | 0 (60) | 30 / 30 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237205 (255) | 30 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| shown | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| playing | 0 (0) | 0 (70) | 40 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (70) | 29 / 30 | yes | PASS |
| opacity panel open | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| speed panel open | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| locked | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| hidden | 0 (0) | 0 (70) | 30 / 29 | yes | PASS |
| shown again | 0 (0) | 0 (70) | 29 / 30 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 11 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (58) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 30 / 30 | yes | PASS |
| **positive control**, protection off | 249688 (255) | 237192 (255) | 30 / 30 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (64) | 30 / 30 | yes | PASS |
| shown | 0 (0) | 0 (66) | 30 / 30 | yes | PASS |
| playing | 0 (0) | 0 (68) | 40 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (68) | 29 / 30 | yes | PASS |
| opacity panel open | 0 (0) | 0 (70) | 30 / 30 | yes | PASS |
| speed panel open | 0 (0) | 0 (68) | 30 / 30 | yes | PASS |
| locked | 0 (0) | 0 (70) | 30 / 29 | yes | PASS |
| hidden | 0 (0) | 0 (68) | 29 / 30 | yes | PASS |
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
| locked | 0 (0) | 0 (52) | 12 / 11 | yes | PASS |
| hidden | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

# Windows Server 2022, build 20348, x64: OBS Studio

## OBS Studio 33.0.3, display capture by DXGI duplication

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 15 | yes | PASS |
| **positive control**, protection off | 248897 | 10 | yes | PASS |
| app closed, back to baseline | 0 | 10 | yes | PASS |
| shown | 0 | 10 | yes | PASS |
| playing | 0 | 19 | yes | PASS |
| font panel open | 0 | 6 | yes | PASS |
| opacity panel open | 0 | 6 | yes | PASS |
| speed panel open | 0 | 6 | yes | PASS |
| locked | 0 | 6 | yes | PASS |
| hidden | 0 | 6 | yes | PASS |
| shown again | 0 | 6 | yes | PASS |

The recording: 314 frames decoded. With protection on, 249 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242580. PASS

## OBS Studio 33.0.3, display capture by Windows.Graphics.Capture

| state | changed pixels, most in any of the pictures taken | pictures | stream live | result |
| --- | --- | --- | --- | --- |
| no app, noise floor | 0 | 15 | yes | PASS |
| **positive control**, protection off | 248897 | 9 | yes | PASS |
| app closed, back to baseline | 0 | 10 | yes | PASS |
| shown | 0 | 10 | yes | PASS |
| playing | 0 | 19 | yes | PASS |
| font panel open | 0 | 6 | yes | PASS |
| opacity panel open | 0 | 6 | yes | PASS |
| speed panel open | 0 | 6 | yes | PASS |
| locked | 0 | 6 | yes | PASS |
| hidden | 0 | 6 | yes | PASS |
| shown again | 0 | 6 | yes | PASS |

The recording: 315 frames decoded. With protection on, 250 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242580. PASS

# Windows Server 2025, build 26100, x64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237180 (255) | 18 / 18 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (66) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (68) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (58) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 18 / 17 | yes | PASS |
| opacity panel open | 0 (0) | 0 (52) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 18 / 18 | yes | PASS |
| locked | 0 (0) | 0 (57) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (57) | 18 / 18 | yes | PASS |
| shown again | 0 (0) | 0 (58) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (48) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (52) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 13 / 13 | yes | PASS |
| shown again | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237178 (255) | 19 / 19 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (62) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (58) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (64) | 40 / 39 | yes | PASS |
| font panel open | 0 (0) | 0 (58) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (64) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (62) | 19 / 19 | yes | PASS |
| locked | 0 (0) | 0 (62) | 18 / 17 | yes | PASS |
| hidden | 0 (0) | 0 (62) | 19 / 20 | yes | PASS |
| shown again | 0 (0) | 0 (62) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (52) | 13 / 13 | yes | PASS |
| playing | 0 (0) | 0 (52) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (50) | 12 / 13 | yes | PASS |
| speed panel open | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |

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

The recording: 323 frames decoded. With protection on, 258 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242594. PASS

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

The recording: 323 frames decoded. With protection on, 258 frames, at most 0 pixels off by more than 48. Protection off at the end, at most 242594. PASS

# Windows 11, build 26200, ARM64: browser screen share

## Chrome 159.0.8154.59, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (26) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237225 (255) | 16 / 16 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (44) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (38) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (40) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (40) | 18 / 18 | yes | PASS |
| opacity panel open | 0 (0) | 0 (40) | 18 / 18 | yes | PASS |
| speed panel open | 0 (0) | 0 (42) | 15 / 15 | yes | PASS |
| locked | 0 (0) | 0 (40) | 17 / 17 | yes | PASS |
| hidden | 0 (0) | 0 (38) | 18 / 18 | yes | PASS |
| shown again | 0 (0) | 0 (40) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Chrome 159.0.8154.59, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (62) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (46) | 11 / 11 | yes | PASS |
| shown | 0 (0) | 0 (56) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (50) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (54) | 11 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (50) | 11 / 11 | yes | PASS |
| speed panel open | 0 (0) | 0 (50) | 12 / 11 | yes | PASS |
| locked | 0 (0) | 0 (52) | 11 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 11 / 11 | yes | PASS |
| shown again | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the entire screen

Shared surface: monitor, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| **positive control**, protection off | 249669 (255) | 237176 (255) | 17 / 17 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (64) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |
| playing | 0 (0) | 0 (56) | 40 / 40 | yes | PASS |
| font panel open | 0 (0) | 0 (53) | 15 / 15 | yes | PASS |
| opacity panel open | 0 (0) | 0 (60) | 17 / 17 | yes | PASS |
| speed panel open | 0 (0) | 0 (54) | 18 / 18 | yes | PASS |
| locked | 0 (0) | 0 (70) | 18 / 18 | yes | PASS |
| hidden | 0 (0) | 0 (66) | 18 / 18 | yes | PASS |
| shown again | 0 (0) | 0 (68) | 18 / 18 | yes | PASS |

The app's own check while shared: not in capture. PASS

## Edge 159.0.4402.55, sharing the deck window

Shared surface: window, 4096x4096. Screen: 1024x768.

| state | captured: changed pixels (worst channel difference) | received: pixels off by more than 96 (worst) | frames captured / received | stream live | result |
| --- | --- | --- | --- | --- | --- |
| no app, noise floor | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| protection off: a window share holds only that window | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| app closed, back to baseline | 0 (0) | 0 (54) | 12 / 12 | yes | PASS |
| shown | 0 (0) | 0 (60) | 12 / 12 | yes | PASS |
| playing | 0 (0) | 0 (58) | 16 / 16 | yes | PASS |
| font panel open | 0 (0) | 0 (50) | 12 / 12 | yes | PASS |
| opacity panel open | 0 (0) | 0 (51) | 12 / 12 | yes | PASS |
| speed panel open | 0 (0) | 0 (48) | 12 / 12 | yes | PASS |
| locked | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| hidden | 0 (0) | 0 (52) | 12 / 12 | yes | PASS |
| shown again | 0 (0) | 0 (56) | 11 / 11 | yes | PASS |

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

