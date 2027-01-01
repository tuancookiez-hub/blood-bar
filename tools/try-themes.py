"""Chooses every theme in the settings with a real mouse, and takes a picture of each, dark and light. For throwaway computers only:
python tools/try-themes.py bloodbar.exe pictures      Needs pillow."""
import os, subprocess, sys, time
from PIL import ImageGrab, ImageStat
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
def setting(k):
    # It cannot be read in the moment the bar puts a new one in its place.
    for _ in range(20):
        try: lines = open(HOME + "/settings.txt", encoding="utf-8").read().splitlines(); break
        except (PermissionError, FileNotFoundError): time.sleep(.1)
    else: return None
    return next((l.split(" = ", 1)[1].strip() for l in lines if l.startswith(k + " = ")), None)
def write(t):
    # The bar may still be putting its own file in place.
    for _ in range(20):
        try: open(HOME + "/settings.txt", "w").write(t); return
        except PermissionError: time.sleep(.5)
def begin(more, *how): subprocess.run([exe, "--quit"]); time.sleep(4); [os.path.exists(HOME + "/settings.txt") and time.sleep(1)]; write(more); subprocess.Popen([exe, "--try", *how]); time.sleep(16)
def ground(q): return tuple(round(c) for c in ImageStat.Stat(ImageGrab.grab(bbox=(q[0] + 10, q[3] - 12, q[2] - 10, q[3] - 7)).convert("RGB")).mean)
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"]); print("screen", screen(1920, 1080))
KEYS = ["blood", "ink", "mercury", "honey", "lava", "water"]
begin("x motion = quick\n", "--settings"); clear(); subprocess.run([exe, "--quit"]); time.sleep(5); subprocess.Popen([exe, "--try", "--settings"]); time.sleep(16); picture("settings")
p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); print("settings", p)
right = p[2]; left = right - 720; click(left + 60, p[1] + 7 + 40 + 30 + 15, 1.5); picture("appearance")
p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); nav = None; seen = set()
for y in range(p[1] + 7 + 30 + 46 + 30, p[1] + 260, 20):
    # The row of the themes is where a press changes the setting.
    click(right - 18 - 250, y, .5)
    if setting("x liquid") or setting("glass") == "on": nav = y; break
say(f"the themes are found: {nav}", nav is not None)
if nav:
    x0 = None
    # Left of this is the list of pages.
    for x in range(left + 186 + 24, right - 24, 12):
        click(x, nav, .4)
        k = "glass" if setting("glass") == "on" else setting("x liquid"); seen.add(k)
        if k == "blood" and x0 is None: x0 = x
    picture("chosen"); say(f"each of the seven can be chosen: {sorted(filter(None, seen))}", seen >= set(KEYS) | {"glass"})
looks = {}
for shade in ("dark", "light"):
    for k in KEYS:
        begin(f"shade = {shade}\nx liquid = {k}\n"); clear(); q = [b for b in boxes() if b[3] - b[1] < 60]; looks[shade, k] = ground(q[0])
        w = q[-1]; move((w[0] + w[2]) // 2, w[1] + 24); click((w[0] + w[2]) // 2, w[1] + 24, 2.5); picture(f"{shade}-{k}")
print(looks)
for shade in ("dark", "light"):
    l = [looks[shade, k] for k in KEYS]; far = min(sum(abs(a - b) for a, b in zip(l[i], l[j])) for i in range(6) for j in range(i)); say(f"{shade}: no two look the same, the nearest differ by {far}", far >= 8)
# The list of languages in the settings: one row, which opens, and closes when one is chosen.
begin("x motion = quick\n", "--settings"); big_ = lambda: max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1]))
p = big_(); left = p[2] - 720; click(left + 60, p[1] + 7 + 40 + 15 + 38, 1.5); p = big_(); click(left + 400, p[1] + 7 + 30 + 23, 1.5); q = big_(); ImageGrab.grab(bbox=(left - 10, 200, p[2] + 10, 1000)).save(f"{out}/list.png")
click(left + 400, q[1] + 7 + 30 + 46 + 34 * 2 + 17, 2); ImageGrab.grab(bbox=(left - 10, 200, p[2] + 10, 1000)).save(f"{out}/list-chosen.png"); say(f"a language is chosen in the settings: {setting('x language')}, {p} {q} {big_()}", setting("x language") == "pt" and big_()[3] - big_()[1] == p[3] - p[1])
for k in ("en", "zh-cn", "es", "pt", "de", "fr", "ja", "ko", "ru", "pl"):
    begin(f"x motion = quick\nx language = {k}\n", "--settings"); p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); right_ = p[2]; left = right_ - 720
    for n in range(12):
        # The first page stands beneath the name of the bar, and each of the others 38 below the one before.
        # Each page is as tall as it needs, and the list goes up and down with it.
        p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); click(left + 60, p[1] + 7 + 40 + 15 + 38 * n, .9); ImageGrab.grab(bbox=(left - 10, 300, right_ + 10, 980)).save(f"{out}/words-{k}-{n}.png")
    subprocess.run([exe, "--quit"]); time.sleep(4); subprocess.Popen([exe, "--try"]); time.sleep(14); w = [b for b in boxes() if b[3] - b[1] < 60][-1]; click((w[0] + w[2]) // 2, w[1] + 24, 2.5); ImageGrab.grab(bbox=(900, 560, 1920, 1040)).save(f"{out}/words-{k}-clock.png")
say("the bar still runs", "bloodbar.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
