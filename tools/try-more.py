"""The stopwatch, the graphics card, the words of a song, and a file dragged from Explorer onto an app, with a real mouse. For throwaway
computers with a sound card only: python tools/try-more.py bloodbar.exe pictures      Needs pillow."""
import os, subprocess, sys, time
from PIL import ImageGrab
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c): return subprocess.run(["powershell", "-NoProfile", "-Command", c], capture_output=True, text=True).stdout.strip()
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
def small(): return [q for q in boxes() if q[3] - q[1] < 60]
def tall(w): p = [q for q in boxes() if abs(q[2] - q[0] - w) < 14 and q[3] - q[1] > 90]; return p[0] if p else None
def begin(more):
    subprocess.run([exe, "--quit"]); time.sleep(5)
    for _ in range(20):
        try: open(HOME + "/settings.txt", "w").write("glass = off\n" + more); break
        except PermissionError: time.sleep(.5)
    subprocess.Popen([exe, "--try"]); time.sleep(16); clear()
def esc(): u.keybd_event(27, 0, 0, 0); time.sleep(.04); u.keybd_event(27, 0, 2, 0); time.sleep(1.2)
def guard(name, f):
    print("----", name)
    try: f()
    except Exception as x: say(f"{name} fell over: {x!r}", False)
ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"); print("screen", screen(1920, 1080))


def graphics():
    begin(""); plain = small(); begin("show graphics = on\n"); now = small(); picture("gpu"); print(plain, now)
    say(f"its island is there when switched on: {len(plain)} -> {len(now)}", len(now) == len(plain) + 1)
    q = now[3]; click((q[0] + q[2]) // 2, (q[1] + q[3]) // 2, 6); picture("gpu-panel"); say(f"a click opens its panel: {tall(290)}", tall(290) is not None); esc()
def stopwatch():
    begin(""); n = len(small()); c = small()[-1]; click((c[0] + c[2]) // 2, c[1] + 24, 2.5); picture("clock"); p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1]))
    # Greeting, timer, its lengths and its switch are above it.
    y = p[1] + 7 + 58 + 28 + 40 + 30 + 17; click(p[0] + 90, y, 4); p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); y2 = y - 42; w_ = (464 - 36) / 3
    click(int(p[0] + 18 + w_ * 1.5), y2, 1.5); picture("stopwatch-lap"); lap = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); say(f"a lap is written under it: {p} -> {lap}", 20 < lap[3] - lap[1] - (p[3] - p[1]) < 36)
    say(f"it starts, and has an island: {n} -> {len(small())}", len(small()) == n + 1); picture("stopwatch-panel"); esc(); time.sleep(3); picture("stopwatch-bar")
    begin(""); click(960, 300, .5)
def files():
    d = os.path.join(os.environ["RUNNER_TEMP"], "drop"); os.makedirs(d, exist_ok=True); done = os.path.join(out, "dropped.txt")
    open(d + "/marker.py", "w").write(f"import sys; open(r'{done}', 'w').write(sys.argv[0])")
    py = sys.executable.replace("python.exe", "pythonw.exe"); w = subprocess.Popen([py, "-c", "import tkinter as t; r=t.Tk(); r.title('Drop here'); r.geometry('300x120+1500+80'); r.mainloop()"]); time.sleep(5)
    subprocess.Popen(["explorer.exe", d.replace("/", chr(92))]); time.sleep(8)
    ps("$s=New-Object -ComObject Shell.Application; $w=@($s.Windows())[0]; $w.Left=100; $w.Top=80; $w.Width=900; $w.Height=500"); time.sleep(2)
    at = ps(r'''Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes; $r=[Windows.Automation.AutomationElement]::RootElement; $c=New-Object Windows.Automation.AndCondition((New-Object Windows.Automation.PropertyCondition([Windows.Automation.AutomationElement]::ControlTypeProperty,[Windows.Automation.ControlType]::ListItem)),(New-Object Windows.Automation.PropertyCondition([Windows.Automation.AutomationElement]::ClassNameProperty,'UIItem'))); foreach($e in $r.FindAll('Descendants',$c)){ if($e.Current.Name -like 'marker*'){ $b=$e.Current.BoundingRectangle; "$([int]$b.X) $([int]$b.Y) $([int]$b.Width) $([int]$b.Height)"; break } }''')
    print("file at", at); x, y, w_, h = map(int, at.split()); apps = max(small(), key=lambda q: q[2] - q[0]); picture("drop-before")
    # The app that was opened last stands last; Explorer came after it.
    for k in (1, 2, 3):
        time.sleep(8); apps = max(small(), key=lambda q: q[2] - q[0]); to = (apps[2] - 5 - int(46 * (k - .5)), apps[1] + 24); fx, fy = x + 40, y + h // 2
        move(fx, fy); time.sleep(.4); send(2); time.sleep(.4)
        for i in range(31): move(fx + (to[0] - fx) * i // 30, fy + (to[1] - fy) * i // 30); time.sleep(.03)
        time.sleep(.8); picture(f"drop-{k}"); send(4); time.sleep(6)
        if os.path.exists(done): break
    say(f"the file dropped on Python's icon was opened with it: {os.path.exists(done) and open(done).read()}", os.path.exists(done)); w.kill()
def lyrics():
    page = os.path.join(out, "song.html"); import math, struct, wave
    with wave.open(os.path.join(out, "song.wav"), "wb") as f: f.setparams((1, 2, 22050, 0, "NONE", "")); f.writeframes(b"".join(struct.pack("<h", int(1500 * math.sin(i / 9))) for i in range(22050 * 214)))
    open(page, "w").write('<title>Trial</title><audio id=a src=song.wav autoplay controls></audio><script>navigator.mediaSession.metadata=new MediaMetadata({title:"Never Gonna Give You Up",artist:"Rick Astley"});a.onloadedmetadata=()=>{a.currentTime=43;a.play()};a.ontimeupdate=()=>navigator.mediaSession.setPositionState({duration:a.duration,position:a.currentTime,playbackRate:1})</script>')
    begin(""); before = small()
    subprocess.Popen([r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", "--no-first-run", "--autoplay-policy=no-user-gesture-required", "--window-size=700,400", "--window-position=20,20", f"--user-data-dir={out}\\edge", "file:///" + page.replace("\\", "/")]); time.sleep(20); picture("lyrics-bar")
    print(before, small()); song = small()[-2]
    click(song[0] + 100, song[1] + 24, 3); picture("lyrics-off"); off = tall(360); say(f"the panel of the song opens: {off}", off is not None)
    say("nothing was asked for before it is switched on", "x lyrics = on" not in open(HOME + "/settings.txt", encoding="utf-8").read())
    click(off[0] + 60, off[3] - 7 - 34 - 17, 2)
    # "Show the player" may stand below it.
    if "x lyrics = on" not in open(HOME + "/settings.txt", encoding="utf-8").read():
        if not tall(360): click(song[0] + 100, song[1] + 24, 3)
        off = tall(360); click(off[0] + 60, off[3] - 7 - 34 - 34 - 17, 2)
    time.sleep(8); say("the row in it switches the lyrics on", "x lyrics = on" in open(HOME + "/settings.txt", encoding="utf-8").read()); picture("lyrics-panel"); time.sleep(6); picture("lyrics-later"); p = tall(360); say(f"the panel of the song has room for the words: {p}", p is not None and p[3] - p[1] > 250)
    say("nothing is left behind", not [f for f in os.listdir(HOME) if f.startswith("lyrics")]); subprocess.run(["taskkill", "/F", "/IM", "msedge.exe"], capture_output=True)
for n, f in (("graphics", graphics), ("stopwatch", stopwatch), ("files", files), ("lyrics", lyrics)): guard(n, f)
say("the bar still runs", "bloodbar.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
