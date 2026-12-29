"""Takes Win+V over and looks up the weather, with a real mouse and real keys. For throwaway computers only: python tools/try-weather.py bloodbar.exe pictures"""
import os, subprocess, sys, time
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse and the keyboard.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)


def wanted(k): return next((l.strip().split(" = ", 1)[1] for l in open(HOME + "/settings.txt", encoding="utf-8") if l.startswith(k + " = ") and " = " in l.strip()), None)
def key(*ks):
    for k in ks: u.keybd_event(k, 0, 0, 0); time.sleep(.04)
    for k in reversed(ks): u.keybd_event(k, 0, 2, 0); time.sleep(.04)
def write(t):
    for c in t: key(ord(c.upper()))
def clips(): p = [b for b in big() if 600 < b[2] - b[0] < 660 and 440 < b[3] - b[1] < 560]; return p[0] if p else None


open(HOME + "/settings.txt", "w").write("glass = off\nremember copies = on\nwindows v = off\n")
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force"])
print("screen", screen(1920, 1080)); subprocess.Popen([exe, "--try"]); time.sleep(16)
subprocess.run(["powershell", "-NoProfile", "-STA", "-Command", "Set-Clipboard -Value 'copied text'"]); time.sleep(1)
clear(); open_start(); s = there(); click(s[0] + 100, s[1] + 7 + 44 + 17, 2); p = clips(); picture("take-the-key"); say(f"the list opens from Start: {p}", p is not None)
if p: click(p[0] + 100, p[1] + 7 + 44 + 34 * 8 + 17, 6); picture("key-on")
say(f"the row there takes the key: {wanted('windows v')}", wanted("windows v") == "on")
click(960, 300, 2); say("a click beside it closes it", clips() is None)
key(0x5B, 0x56); time.sleep(2); picture("win-v"); say("Win+V opens it", clips() is not None)
key(0x5B, 0x56); time.sleep(2); say("and closes it again", clips() is None)


def calendar(): p = [b for b in big() if b[2] - b[0] > 660]; return p[0] if p else None
def open_calendar():
    for b in sorted([b for b in boxes() if b[3] - b[1] < 60 and b[2] - b[0] > 60], reverse=True)[:4]:
        clear(); click((b[0] + b[2]) // 2, (b[1] + b[3]) // 2, 2.5)
        if calendar(): return calendar()
        click(960, 300, 1)


p = open_calendar(); picture("calendar"); say(f"the calendar opens: {p}", p is not None)
if not p: print(bad, "bad"); sys.exit(1)
x, below = p[2] - 150, 7 + 34 + 196
say("nothing was asked before it was wanted", not os.path.exists(HOME + "/weather.txt") and wanted("x weather") is None)
click(x, calendar()[1] + below + 17, 1.5); picture("wanted"); say(f"the weather is switched on: {wanted('x weather')}", wanted("x weather") == "on")
click(x, calendar()[1] + below + 22, 1.5); write("tokyo"); time.sleep(.5); picture("typed"); key(13); time.sleep(5); picture("found")
click(x, calendar()[1] + below + 44 + 17, 6); picture("weather"); say(f"the first place is taken: {wanted('x weather place')!r}", (wanted("x weather place") or "").startswith("Tokyo|35."))
say("the forecast came", os.path.exists(HOME + "/weather.txt") and not os.path.exists(HOME + "/weather.new"))
c = calendar(); click(c[2] - 18 - 17, c[1] + below + 78 + 70 + 27 * 5 + 16, 1.5); picture("fahrenheit"); say(f"degrees in Fahrenheit: {wanted('x weather in')}", wanted("x weather in") == "f")
click(960, 200, 2); say("the bar still runs", bool(boxes())); say("no curl is left", "curl.exe" not in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
