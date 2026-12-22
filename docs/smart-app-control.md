# Smart App Control: what was measured

Measured on 22 December 2026 by `.github/workflows/store.yml`, on Windows Server 2025 (x64) and Windows 11 build 26200 (ARM64).

## The rules

Smart App Control enforces a rule file. Windows contains a copy of it as an example: `C:\Windows\schemas\CodeIntegrity\ExamplePolicies\SmartAppControl.xml`. Its policy number, `{0283AC0F-FFF1-49AE-ADA1-8A933130CAD6}`, is the one Microsoft lists for Smart App Control in enforcement mode. For programs, the file allows these signers, and any file that Microsoft's reputation service knows to be good:

- Microsoft's own roots;
- certificates from providers in Microsoft's trusted root program;
- Azure Code Signing;
- `ID_SIGNER_STORE_1`: the certificate authority "Microsoft MarketPlace PCA 2011", for certificates marked for the Windows Store.

The test switched this file on in blocking mode, with one change that Microsoft asks for: the rule that marks the original (`Enabled:Conditional Windows Lockdown Policy`) is removed, because Windows refuses it in anyone else's policy.

## Results

| Program | Rules off | Rules on |
| --- | --- | --- |
| `teleprompter.exe`, unsigned, as it was handed out before | runs | **blocked**, event 3077 |
| The package, signed with a certificate that the rules do not know | runs | **blocked**, event 3077 |
| Clipchamp, which came to the Windows 11 machine from the Store | not tried | **runs** |
| The package, once its certificate is trusted by the rules | - | **runs**, and the whole app test passes |
| An altered copy of `teleprompter.exe`, with the package's certificate trusted | runs | **blocked** |

Clipchamp is the closest stand-in for this app that a test machine has. Its program file has no signature of its own, it is a full-trust desktop program as this one is, and the only signature is the one that the Store put on the package: issued by "Microsoft Marketplace CA G 022", under "Microsoft MarketPlace PCA 2011", for a publisher that is a number, as every developer gets.

In the fourth row a test certificate plays the part of the Store's. It shows that the rules check the package's signature and nothing else in it: no file of the app is refused later on, for example when it reads the microphone, a Word file or PowerPoint's notes.

With the package's certificate trusted, the identical unsigned `teleprompter.exe` outside the package also runs, because the package vouches for that exact file. The altered copy is the control for that.

## The package itself

On Windows Server 2022, Windows Server 2025 and Windows 11 (ARM64):

- the whole app test passes on the installed package: nothing of the window in any capture, no lost keystrokes;
- the Windows App Certification Kit reports PASS for the bundle on the two Servers; the Windows 11 machine does not have the kit;
- the script and settings are kept in the package's own storage, and uninstalling removes them;
- a script that the plain program saved before is picked up.

A run on Windows 11 found a pause of 3.2 seconds when the first Hindi letters and emoji were typed, with one letter arriving wrong. The app now looks for those fonts in the background when it starts.

In one of the runs on Server 2025, the check "the pointer stays an arrow over the hidden window" failed once. It passed in the runs before and after.

## Not measured

- A copy that has really been through the Store. That needs a submission. Until then, "the Store's signature is accepted" rests on the rule file and on Clipchamp.
- The real Smart App Control switch in Windows Settings. The test uses its rules, not the switch. The reputation service may also behave differently on a home PC.
- Microsoft's decision. The reviewers can refuse an app or ask for changes.
