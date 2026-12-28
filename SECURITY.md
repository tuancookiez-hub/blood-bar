# Security

**Found a weakness?** Please tell it in private: on GitHub, under **Security**, then **Report a vulnerability**. Do not open a public issue for it.
Only the newest version gets fixes.

## Good to know

- **The program is not signed.** Take it from the [release page](https://github.com/tuancookiez-hub/blood-bar/releases/latest) only, and compare the SHA-256 there with `Get-FileHash`.
- **It never goes online.** It links no network library, and `b.ps1 dist` refuses a build that does. Web searches open in your browser, when you click one.
- **It can take over keys.** For the Windows key, Alt+Tab and Win+1 to 9 a second process watches the keyboard, each only when you switch it on. It writes nothing down.
- **Reading private things is off until you switch it on:** notifications, login codes, the clipboard, recent files and screen time. Notifications and what you copied stay in
  memory and are gone when the bar ends. It skips what password managers mark as private.
- **It never opens the microphone.** With "Your microphone too" switched on, for its level beside the cover, it reads how loud the microphone is from Windows' own meter: one number
  at a time, and only the last one is kept, in memory. The meter stands still unless another program uses the microphone.
- **For Claude's limits** it reads the file that Claude Code keeps in your user folder, `.claude.json`, and takes only the limits from it.
- **What it does keep is plain text** in its own folder: settings, to-dos, your appointments, and screen time if it is on. Other programs that run as you can read it.
- **It hides the Windows taskbar** if you want that. A second process brings it back when Blood Bar crashes, and `bloodbar --restore` does it by hand. A way to lose the
  taskbar for good is worth a report.
