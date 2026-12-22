# Measurements

Raw results from GitHub-hosted virtual machines on 22 December 2026. All have one 1024 x 768 display and no physical GPU.

- App test: [run 51003426572](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51003426572)
- Windows behaviour probe: [run 51001222806](https://github.com/arpitsingh6055/TELEPROMPTER/actions/runs/51001222806). Its app-test step failed on that early version; the probe step is what is used here.

In the probe tables, "mag" is the number of window pixels visible in the capture and "blk" is the number of black pixels. `ERR 0x80070057` means Windows refused to offer that window for sharing. `ERR 0x887A0027` means no frame arrived.

Windows 11 reports itself as "Windows 10 Enterprise" in the registry value the probe prints; build 26200 is Windows 11.

One extra Windows 11 app-test run, with Explorer killed to remove a notification, is not counted: the WGC path returned no frames there, and the deck lost focus once for a reason that was not identified. The counted run keeps Explorer alive.

# Windows Server 2022, build 20348, x64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, app started with --visible | 225910 | 225910 | 225910 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 23 to 217 px | | | | | | | PASS |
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
| paste button used the clipboard, 5 of 5 words | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |

Continuous watch: 502 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 16 of 16 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 64 ms, capture clean again at 844 ms, app reports 1 afterwards. PASS

Idle CPU: 0.0% of one core on this virtual machine.

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows Server 2025, build 26100, x64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, app started with --visible | 225892 | 225892 | 225892 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 22 to 216 px | | | | | | | PASS |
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
| paste button used the clipboard, 5 of 5 words | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |

Continuous watch: 553 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 16 of 16 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 781 ms, app reports 1 afterwards. PASS

Idle CPU: 0.0% of one core on this virtual machine.

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

# Windows 11, build 26200, ARM64: app test

Screen 1024x768. Cells count changed pixels in the whole frame against a baseline taken before the app started.

| state | GDI | DXGI duplication | WGC | visible app windows | keystroke reached deck | focus | result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| no app, baseline repeated (noise floor) | 0 | 0 | 0 | - | - | - | PASS |
| **positive control**, app started with --visible | 225892 | 225892 | 225892 | 1 | - | - | PASS |
| --visible: app's own check reports "visible" | | | | | | | PASS |
| started with a script file | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| script file loaded, 200 of 200 words counted | | | | | | | PASS |
| app's own check reports "hidden" | | | | | | | PASS |
| playing | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| play button started scrolling | | | | | | | PASS |
| wheel scrolled | 0 | 0 | 0 | 1, unprotected 0 | yes | deck | PASS |
| wheel moved the script, 23 to 216 px | | | | | | | PASS |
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
| paste button used the clipboard, 5 of 5 words | | | | | | | PASS |
| play and pause by shortcut | | | | | | | PASS |

Continuous watch: 588 full-screen frames grabbed while all of the above ran, 0 contained any change. PASS Frames taken while this test ran its own WGC session are left out, because Windows draws a yellow border then.

Deck lost activation 0 times, received 16 of 16 keystrokes. PASS

## Protection dropped on purpose

Protection was removed while the app showed a script (own check said 1). Exposure first captured at 48 ms, capture clean again at 875 ms, app reports 1 afterwards. PASS

Idle CPU: 0.5% of one core on this virtual machine.

Close button ended the process. PASS

PASSED: 0 failed checks.

App test finished.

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

