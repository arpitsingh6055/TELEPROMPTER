# Microsoft Store submission

Everything below is ready to paste into Partner Center, in the order of its pages.

## Before the first submission

1. Reserve the name. "Teleprompter" alone is probably taken. The listing below works with any name; replace `<name>`.
2. Open Product management, Product identity. Copy the three values into `package/identity.json`: Package/Identity/Name, Package/Identity/Publisher, Package/Properties/PublisherDisplayName. Set `displayName` to the reserved name.
3. Push. The `store-package` workflow builds `teleprompter.msixbundle` for both processor types. Leave it unsigned: the Store signs it.

For an update, raise `version` in `package/identity.json`. The last of the four numbers must stay 0.

## Pricing and availability

- Audience: Public. Base price: Free.
- Discoverability: "Make this product available and discoverable in the Store" to be found in search. To share it by link only, choose "available but not discoverable" and then "Direct link only".

## Properties

- Category: Productivity.
- Does this product access, collect or transmit personal information: Yes (it uses the microphone on the PC).
- Privacy policy: https://github.com/arpitsingh6055/teleprompter/blob/claude/project-thread-9inlmd/PRIVACY.md
- Website and support: https://github.com/arpitsingh6055/teleprompter
- System requirements: microphone recommended, not required.

## Age ratings

The answers are yours to give. What the app does: no violence, no sexual content, no gambling, no purchases, no chat or sharing between users, no location, no internet access.

## Store listing, English (United States)

**Short description**

Your script, floating over your slides. You can read it; people watching your shared screen cannot see it.

**Description**

<name> keeps your speaking points in a floating window on your screen. When you share that screen, record it or take a screenshot, the window is left out. Your audience sees your slides. You see your slides and your notes.

You need one screen, not two. Clicking or scrolling the script does not take the keyboard away from your presentation, so your next arrow key still turns the slide.

WRITE
• Type your speaking points in the app, or paste a script, or drop in a text file.
• Start from an outline for a presentation or a report.
• Give every PowerPoint slide its own points, or use the speaker notes you already have. Your deck is never changed.

PRESENT
• Scroll at your reading speed, or set the length of the talk.
• Follow my voice keeps the line you are saying in view. It waits when you pause and finds the place again when you skip. It works on your PC, in English, and nothing is recorded or sent.
• See a live wave of your microphone, with a plain answer: it hears you, you are too quiet, or it is muted in Windows. Pick which microphone to use.
• Jump to the right notes when you change slides in PowerPoint.
• Lock the window, and clicks go through to whatever is behind it.
• Park it under your webcam to keep your eyes near the lens.
• Pick one of five glass themes, change text size and colours, or mirror it for a glass teleprompter.

HIDDEN UNTIL YOU SAY OTHERWISE
The big button at the top says who can see the window. It starts on Hidden every time. Press Normal to use it as an ordinary window that captures contain; it goes back to Hidden by itself when a call, a slide show or a recorder starts. While hidden, the app also keeps checking, and blanks the script if it ever finds itself in one.

WHAT IT CANNOT HIDE FROM
A camera pointed at your screen, an HDMI capture box, or a projector or TV that duplicates your display. While Windows reports a duplicated display, the script stays blank; press Windows+P and choose Extend. Your audience can still see your mouse pointer.

No account. No ads. No internet access.

**Product features**

- Left out of screen shares, recordings and screenshots
- Keeps the keyboard with your slides
- Speaking points for each PowerPoint slide
- Scrolling that follows the words you say, in English
- Live microphone check, with a choice of microphone
- Works on one screen
- Runs on your PC, with no account and no internet access

**Search terms** (seven at most)

teleprompter, speaker notes, presentation, screen share, autocue, script, video call

**Screenshots**: `package/store/1-read.png` to `6-mic.png`. **Store logo, 300 x 300**: `package/store/logo-300.png`.

## Submission options

**Why the app needs runFullTrust**

This is a native Win32 desktop program. It needs full trust for its floating window that stays above a slide show without taking the keyboard (WS_EX_NOACTIVATE, WDA_EXCLUDEFROMCAPTURE), for system-wide keyboard shortcuts, to read the speaker notes of the deck that is open in PowerPoint through PowerPoint's automation interface, and for the speech recognizer that is part of Windows. It installs no driver or service, does not ask for administrator rights, and has no network access.

**Notes for certification**

PLEASE TEST ON THE PC ITSELF, NOT THROUGH REMOTE DESKTOP. The app is a teleprompter whose window is left out of screen captures on purpose, through the documented Windows function SetWindowDisplayAffinity with WDA_EXCLUDEFROMCAPTURE. This has two effects on testing:

1. Your own screenshots and recordings will not contain the window. That is the feature, not a fault. The listing says so.
2. In a Remote Desktop session (including a Hyper-V enhanced session) or on a duplicated display, the app shows a message in place of the script, because someone else could be looking. In Hyper-V, turn Enhanced Session off to see the script.

How to test: start the app. A window opens at the top of the screen with a sample script. Press the play button and it scrolls. Press Write (Ctrl+Alt+W), type some points, press Done. Press Windows+Shift+S and take a screenshot: the window is not in it. Ctrl+Alt+H hides and shows the window; so does opening the app again from the Start menu. The red button at the top left closes it.

The app has no taskbar button, so that it does not show up in a shared screen. The microphone is used only while the microphone check (the microphone button next to play) or Speed, Follow my voice is on; the app processes sound on the PC and stores nothing. The app also works with the microphone blocked.
