# Signing our programs

Not signed yet (2027-01-01): Windows says "unknown publisher", and antivirus programs distrust `injector.exe` more. A signature names a publisher and helps
a reputation grow. It doesn't promise that either warning goes away.

**Ready:** `tools\package-together.ps1 -Installer` signs our four programs, the installer and its uninstaller once this PC has a certificate and
`$env:BF3VR_SIGN` names it (`tools\sign.ps1` says how). Checked with a throwaway certificate: all signed and timestamped. Keys and passwords never go in the
repository, a command line or a chat.

**Which certificate** (the owner's to get: each checks who you are):

| Choice | Fits us? |
| --- | --- |
| [Certum Open Source Code Signing](https://shop.certum.eu/open-source-code-signing-on-simplysign.html) | The likeliest. For private persons with an open-source project, paid yearly. **Your real name is in the signature, for everyone to see.** Check the price and the papers asked for there |
| [SignPath Foundation](https://signpath.org/terms.html) | Free, but doubtful: a fork may be signed only if the original publishes signed builds (criminalvictory's aren't), and they judge a project's reputation themselves |
| [Microsoft's Artifact Signing](https://azure.microsoft.com/pricing/details/artifact-signing/) | Paid monthly. Whether a private person in the owner's country can get it wasn't found out |

**Without one:** each release's `injector.exe` can be reported to Microsoft as a false alarm at <https://www.microsoft.com/wdsi/filesubmission>
(the owner's account).
