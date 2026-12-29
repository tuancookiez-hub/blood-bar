"""Copies texts and a picture and uses the list of them with a real mouse. For throwaway computers only: python tools/try-clipboard.py bloodbar.exe pictures"""
import os, subprocess, sys, time
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse and the clipboard.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c): return subprocess.run(["powershell", "-NoProfile", "-STA", "-Command", c], capture_output=True, text=True).stdout.strip()
def copy(t): ps(f"Set-Clipboard -Value '{t}'"); time.sleep(1)
def now(): return ps("Get-Clipboard -Raw")
def has_picture(): return ps("Add-Type -AssemblyName System.Windows.Forms; [Windows.Forms.Clipboard]::ContainsImage()") == "True"
def picture_copied(): ps("Add-Type -AssemblyName System.Windows.Forms,System.Drawing; $b=New-Object Drawing.Bitmap 320,180; $g=[Drawing.Graphics]::FromImage($b); $g.Clear([Drawing.Color]::Orange); [Windows.Forms.Clipboard]::SetImage($b)"); time.sleep(1.5)
def wanted(k):
    l = [l.strip() for l in open(HOME + "/settings.txt")]
    return next((x.split(" = ")[1] for x in l if x.startswith(k + " = ")), None)


HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
open(HOME + "/settings.txt", "w").write("glass = off\nremember copies = on\nwindows v = on\n")
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force"])
print("screen", screen(1920, 1080))
subprocess.Popen([exe, "--try"]); time.sleep(16)
for i in range(1, 8): copy(f"copied text {i}")


def panel():
    """The list, opened from Start."""
    p = [b for b in big() if 760 < b[2] - b[0] < 800 and 380 < b[3] - b[1] < 420]
    if p: return p[0]
    open_start(); s = there(); click(s[0] + 100, s[1] + 7 + 44 + 17, 2)
    p = [b for b in big() if 760 < b[2] - b[0] < 800 and 380 < b[3] - b[1] < 420]
    if not p: picture("no-list"); say(f"the list opens from Start: {boxes()}", False); print(bad, "bad"); sys.exit(1)
    return p[0]


p = panel(); picture("list"); say(f"the list opens from Start: {p}", True)
row = lambda i: p[1] + 7 + 44 + 40 + 34 * i + 17
tab = lambda k: (p[0] + 18 + 424 / 5 * (k + .5), p[1] + 7 + 44 + 20)
under = p[1] + 7 + 252 + 28
button = p[0] + 460 - 18 - 10
click(button, row(2), .7); picture("copied"); got = now()
say(f"the copy button of the third row copies it: {got!r}", got == "copied text 5")
say("and the list stays open", any(760 < b[2] - b[0] < 800 and 380 < b[3] - b[1] < 420 for b in big()))
time.sleep(2); p = panel(); click(p[2] - 302 + 35, under + 20, 1.5); picture("five")
say(f"only the last 5 are kept: {wanted('x copies kept')}", wanted("x copies kept") == "5")
# The sixth row is empty now, so its button does nothing.
before = now(); click(button, row(5), 1); say("the sixth is gone", now() == before)
p = panel(); click(button, row(4), 1); got = now(); say(f"the fifth is still there: {got!r}", got == "copied text 3")
p = panel(); click(p[2] - 200, under + 40 + 15, 1.5); say(f"pictures are switched on there: {wanted('x copied pictures')}", wanted("x copied pictures") == "on")
picture_copied(); copy("a text after the picture"); p = panel(); time.sleep(1); picture("with-picture")
# The text is the first row, and the picture takes the next two.
click(button, row(1) + 17, 1.2); say("the copy button of the picture copies the picture", has_picture()); picture("picture-copied")
copy("https://example.com/page"); ps("Set-Clipboard -Value (\"fn main() {`n    print(1);`n}\")"); time.sleep(1); p = panel()
for k, name, want in ((2, "links", lambda: now() == "https://example.com/page"), (3, "code", lambda: now().startswith("fn main()")), (4, "pictures", has_picture)):
    click(*tab(k), 1.2); picture("tab-" + name); click(button, row(0), 1.2); say(f"the first one under {name} is one of them", want()); time.sleep(1.8)
click(*tab(0), 1); click(p[2] - 200, under + 40 + 30 + 17, 1.5); picture("cleared"); before = now(); copied = has_picture()
click(button, row(0), 1); say("cleared: the first row is empty", now() == before and has_picture() == copied)
copy("one more"); p = panel(); picture("after"); click(button, row(0), 1); say(f"and it goes on remembering: {now()!r}", now() == "one more")
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
