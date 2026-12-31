# Security

**Found a weakness?** Please tell it in private: on GitHub, under **Security**, then **Report a vulnerability**. Do not open a public issue for it.
Only the newest version gets fixes.

## Good to know

- **The program is not signed.** Take it from the [release page](https://github.com/tuancookiez-hub/blood-bar/releases/latest) only, and compare the SHA-256 there with `Get-FileHash`.
- **It goes online only for the weather and the lyrics, which are off until you switch them on.** With the weather on, Windows' own `curl.exe` asks open-meteo.com, only while the calendar is open, with nothing but the name you search for or the rough place you chose. The answer is read as plain data. The program itself links no network library, and `b.ps1 dist` refuses a build that does. Web searches open in your browser, when you click one. The lyrics of a song are off until you switch them on as well: then `curl.exe` sends the title and artist of what plays to lrclib.net.
- **It can take over keys.** For the Windows key, Alt+Tab and Win+1 to 9 a second process watches the keyboard, each only when you switch it on. It writes nothing down.
- **Reading private things is off until you switch it on:** notifications, login codes, the clipboard, recent files, screen time and the mail on the clock. The mail has no login: it shows the notifications of mail
  sites and programs, and reads from Windows' own list of notifications on this PC which website each came from. Notifications and what you copied stay in
  memory and are gone when the bar ends. It skips what password managers mark as private.
- **It never opens the microphone.** With "Microphone beside the speaker" switched on, it reads how loud the microphone is from Windows' own meter: one number
  at a time, with the last second or two of them in memory only. The meter stands still unless another program uses the microphone.
- **For Claude's limits** it reads the file that Claude Code keeps in your user folder, `.claude.json`, and takes only the limits from it.
- **What it does keep is plain text** in its own folder: settings, to-dos, your appointments, and screen time if it is on. Other programs that run as you can read it.
- **It hides the Windows taskbar** if you want that. A second process brings it back when Blood Bar crashes, and `bloodbar --restore` does it by hand. A way to lose the
  taskbar for good is worth a report.
