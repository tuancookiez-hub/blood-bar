"""Types into Start and looks at what comes first, with a real keyboard and mouse. For throwaway computers only: python tools/try-search.py bloodbar.exe pictures"""
import os, subprocess, sys, time
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse and the keyboard.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c): return subprocess.run(["powershell", "-NoProfile", "-STA", "-Command", c], capture_output=True, text=True).stdout.strip()
def key(k, wait=.05): u.keybd_event(k, 0, 0, 0); time.sleep(.03); u.keybd_event(k, 0, 2, 0); time.sleep(wait)
def runs(n): return n.lower() in subprocess.run(["tasklist"], capture_output=True, text=True).stdout.lower()
def end(n): subprocess.run(["taskkill", "/F", "/IM", n], capture_output=True); time.sleep(1.5)
def used(): return [l.rstrip("\n").split("\t") for l in open(HOME + "/used.txt", encoding="utf-8")] if os.path.exists(HOME + "/used.txt") else []


def typed(t):
    """Start with `t` in it. Its panel. The bar can move just when it is clicked, and other programs take the front, so it is tried again."""
    for go in range(4):
        # The first pages of a new Windows come up over everything, sometimes late.
        for n in ("WWAHost.exe", "UserOOBEBroker.exe", "WebExperienceHostApp.exe"): subprocess.run(["taskkill", "/F", "/IM", n], capture_output=True)
        if start_panel(): key(27, 1)
        open_start(); time.sleep(.6)
        if not start_panel(): continue
        for c in t: key(0x20 if c == " " else ord(c.upper()))
        time.sleep(1.6)
        # A slow computer may still be opening it.
        for _ in range(8):
            p = [b for b in big() if b[2] - b[0] > 600 and 420 < b[3] - b[1] < 460]
            if p: return p[0]
            time.sleep(.3)
        print("    again", t)


HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
open(HOME + "/settings.txt", "w").write("glass = off\n")
docs = os.path.join(os.environ["USERPROFILE"], "Documents"); os.makedirs(docs, exist_ok=True)
for f in ("zebra.txt", "Zebra crossing plan.txt", "all about a zebra.txt"): open(os.path.join(docs, f), "w").write("x")
ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force")
print("screen", screen(1920, 1080)); subprocess.Popen([exe, "--try"]); time.sleep(20)
open_start(); time.sleep(8); key(27, 1)
p = typed("notepad"); picture("notepad"); say(f"the results open: {p}", p is not None)
if not p: print(boxes(), bad + 1, "bad"); sys.exit(1)
end("notepad.exe"); end("Notepad.exe"); key(13, 5); say("Enter starts Notepad", runs("notepad.exe"))
u_ = used(); say(f"that is remembered: {u_}", len(u_) == 1 and u_[0][3] == "notepad"); end("notepad.exe")
typed("note"); picture("note"); typed("code"); picture("code"); typed("paint"); picture("paint"); typed("sound"); picture("sound"); typed("cmd"); picture("cmd"); key(27, 1)
typed("notpad"); picture("slip"); key(13, 5); say("with a letter missing Enter still starts Notepad", runs("notepad.exe")); end("notepad.exe")
typed("dark mode"); picture("dark-mode"); key(13, 8); say("dark mode opens Windows' settings", runs("SystemSettings.exe")); end("SystemSettings.exe")
typed("zebra"); time.sleep(6); picture("files")
# The one that Enter opens is zebra.txt: its action copies the path.
p = typed("zebra"); right = p[2] - 118; top = p[1] + 7 + 150
click(right, top + 34 * 2 + 17, 1.5); got = ps("Get-Clipboard -Raw"); say(f"the best file is the whole name, and its path is copied: {got!r}", got.lower().endswith("\\zebra.txt")); picture("copied")
tab = lambda k: (p[0] + 18 + (620 - 236 - 36) / 5 * (k + .5), p[1] + 7 + 44 + 20)
p = typed("no"); picture("no"); click(*tab(1), 1.5); picture("tab-apps"); click(*tab(3), 1.5); picture("tab-settings"); click(*tab(4), 1.5); picture("tab-web"); say("the tabs keep it open", start_panel() is not None)
p = typed("no")
for _ in range(9): key(40, .15)
picture("down"); say("the arrows keep it open", start_panel() is not None)
for _ in range(9): key(38, .15)
key(13, 5); say("and back up it is Notepad again, chosen before", runs("notepad.exe")); end("notepad.exe")
# Something chosen by hand comes first the next time.
p = typed("w"); picture("w-before"); key(40, .3); key(40, .3); picture("w-second"); n = len(used()); key(13, 5); l = used(); say(f"the third for w is started: {l[-1] if l else None}", len(l) > 0 and l[-1][3].split("|")[-1] == "w")
who = l[-1][0]; time.sleep(2); ps("Get-Process | ? { $_.MainWindowHandle -ne 0 -and $_.Name -notmatch 'bloodbar|python|Terminal|Runner' } | Stop-Process -Force"); time.sleep(3)
p = typed("w"); picture("w-after"); before = float(used()[-1][1]); key(13, 5); l = used(); say(f"now Enter alone starts it: {l[-1]}", l[-1][0] == who and float(l[-1][1]) > before)
ps("Get-Process | ? { $_.MainWindowHandle -ne 0 -and $_.Name -notmatch 'bloodbar|python|Terminal|Runner' } | Stop-Process -Force"); time.sleep(2)
# Many files: how much of the processor one letter takes.
ps("$d=[Environment]::GetFolderPath('MyDocuments')+'\\many'; 1..40 | % { $k=\"$d\\folder $_\"; [void][IO.Directory]::CreateDirectory($k); foreach ($i in 1..1000) { [IO.File]::Create(\"$k\\report number $i of $_.txt\").Close() } }")
subprocess.run([exe, "--quit"]); time.sleep(4); subprocess.Popen([exe, "--try"]); time.sleep(16); open_start(); time.sleep(25); key(27, 1)
def spent(): return float(ps("(Get-Process bloodbar | Sort-Object CPU -Descending)[0].CPU"))
def letters():
    """Processor time for one letter, with what is drawn for it."""
    typed("re"); time.sleep(2); a = spent(); time.sleep(4); idle = (spent() - a) / 4; a = spent(); t = time.time()
    for c in "PORTPORT": key(ord(c), .25)
    time.sleep(1); return (spent() - a - idle * (time.time() - t)) / 8 * 1000
def files(on): subprocess.run([exe, "--quit"]); time.sleep(4); open(HOME + "/settings.txt", "a").write(f"find files = {on}\n"); subprocess.Popen([exe, "--try"]); time.sleep(16); open_start(); time.sleep(20); key(27, 1)
# The search in many files waits for a pause, so what it takes is not felt while typing.
with_ = letters(); typed("report number 77 of 3"); picture("many");  files("off"); without = letters(); picture("none")
say(f"one letter takes {with_:.0f} ms with 40000 files and {without:.0f} ms without any", start_panel() is not None and with_ < without + 200)
islands = lambda: len([b for b in boxes() if b[3] - b[1] < 60 and b[2] - b[0] > 30])
if start_panel(): key(27, 1)
n = islands(); typed("timer"); picture("timer"); key(13, 3); picture("timer-runs"); say(f"timer and Enter start one on the bar: {n} islands, now {islands()}", islands() > n)
p = typed("5 min"); picture("five-min"); say("5 min is understood", p is not None); key(27, 1)
typed("zzqqx"); picture("nothing"); key(27, 1); say("the bar still runs", runs("bloodbar.exe"))
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
