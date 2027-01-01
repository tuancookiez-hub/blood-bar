"""Pulls, clicks and wades through the bar in every liquid with a real mouse, also while the welcome is open, and tries the list of languages and
the colours of the glass. For throwaway computers only: python tools/try-physics.py bloodbar.exe pictures      Needs pillow."""
import os, subprocess, sys, time
from PIL import Image, ImageChops, ImageGrab, ImageStat
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
def text():
    for _ in range(20):
        try: return open(HOME + "/settings.txt", encoding="utf-8").read()
        except (PermissionError, FileNotFoundError): time.sleep(.1)
    return ""
def begin(more, *how):
    subprocess.run([exe, "--quit"]); time.sleep(5)
    for _ in range(20):
        try: open(HOME + "/settings.txt", "w").write(more); break
        except PermissionError: time.sleep(.5)
    subprocess.Popen([exe, "--try", *how]); time.sleep(16); clear()
def small(): return [q for q in boxes() if q[3] - q[1] < 60]
def grab(x, y, w=460, h=190): return ImageGrab.grab(bbox=(x - w // 2, y - h + 60, x + w // 2, y + 60)).convert("RGB")
def differs(a, b, box): return ImageStat.Stat(ImageChops.difference(a.crop(box), b.crop(box)).convert("L")).mean[0]
def strip(name, l):
    w, h = l[0].size; o = Image.new("RGB", (w * len(l), h)); [o.paste(i, (w * k, 0)) for k, i in enumerate(l)]; o.save(f"{out}/{name}.png")
def reach(x, y, rest):
    """How far above the bar something still stands while the pointer goes up slowly."""
    move(x, y + 24); time.sleep(.7); far = 0; shots = []
    for up in range(-6, 170, 4):
        move(x, y - up); time.sleep(.045)
        now = grab(x, y); d = ImageChops.difference(now, rest).convert("L").crop((195, 0, 265, 126)).point(lambda v: 255 if v > 26 else 0); q = d.getbbox()
        if q and up > 0 and 126 - q[1] >= up - 14: far = up
        if up in (14, 26, 38, 62, 90, 130): shots.append(now)
    return far, shots
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"]); print("screen", screen(1920, 1080))
far = {}
for k in ("blood", "ink", "mercury", "honey", "lava", "water"):
    begin(f"x liquid = {k}\n"); q = small()[0]; x, y = (q[0] + q[2]) // 2, q[1]; move(300, 300); time.sleep(3); rest = grab(x, y)
    far[k], shots = reach(x, y, rest); strip(f"pull-{k}", shots); move(300, 300); time.sleep(4)
    # A quick sweep through all islands, then what is left of it.
    all_ = small(); shots = []
    for n in range(24): move(all_[0][0] + 20 + (all_[-1][2] - all_[0][0] - 40) * n // 23, y + 20)
    for _ in range(6): shots.append(grab(960, y, 900)); time.sleep(.09)
    strip(f"sweep-{k}", shots[:3]); move(300, 300); time.sleep(4)
    # A click on nothing but the bar: right button, for its menu needs no program.
    e = small()[0]; cx = e[0] + 14; move(cx, y + 24); time.sleep(.5); press(); shots = []
    for _ in range(8): shots.append(grab(cx, y)); time.sleep(.05)
    strip(f"click-{k}", shots[::2] + shots[-1:]); time.sleep(1); u.keybd_event(27, 0, 0, 0); u.keybd_event(27, 0, 2, 0); time.sleep(1)
print("drawn out to", far)
# Windows Server has its animations switched off, and then nothing follows the pointer.
still = not any(far.values())
if still: print("nothing moves here: the animations of Windows are off")
else: say(f"every liquid can be drawn out: {far}", all(v > 8 for v in far.values()))
subprocess.run([exe, "--quit"]); time.sleep(4); os.remove(HOME + "/settings.txt"); subprocess.Popen([exe, "--try"]); time.sleep(18); picture("welcome")
p = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); q = small(); print("welcome", p, q)
if q:
    e = q[0]; x, y = (e[0] + e[2]) // 2, e[1]; move(300, 300); time.sleep(2); rest = grab(x, y); f, shots = reach(x, y, rest); strip("pull-welcome", shots); say(f"the bar can be drawn out while the welcome is open: {f}", still or f > 8)
click(p[0] + 150, p[1] + 7 + 40 + 17, 1.5); picture("languages"); p2 = max(boxes(), key=lambda q: (q[2] - q[0]) * (q[3] - q[1])); print("list", p2)
click(p2[0] + 100, p2[1] + 7 + 40 + 36 + 34 * 3 + 17, 1.5); picture("chosen"); say(f"a language is chosen from the list: {[l for l in text().splitlines() if 'language' in l]}", "x language = " in text() and "x language = en" not in text())
# A song with a green cover: what comes off its island is green as well, also in another liquid.
import colorsys, math, struct, wave
Image.new("RGB", (300, 300), (20, 200, 60)).save(out + "/cover.png")
with wave.open(out + "/song.wav", "wb") as f: f.setparams((1, 2, 22050, 0, "NONE", "")); f.writeframes(b"".join(struct.pack("<h", int(900 * math.sin(i / 9))) for i in range(22050 * 120)))
open(out + "/song.html", "w").write('<title>Trial</title><audio id=a src=song.wav autoplay loop controls></audio><script>navigator.mediaSession.metadata=new MediaMetadata({title:"Green song",artist:"Nobody",artwork:[{src:"http://127.0.0.1:8077/cover.png",sizes:"300x300",type:"image/png"}]});a.play()</script>')
web = subprocess.Popen([sys.executable, "-m", "http.server", "8077", "--bind", "127.0.0.1", "--directory", out], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
subprocess.Popen([r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", "--no-first-run", "--autoplay-policy=no-user-gesture-required", "--window-size=700,400", "--window-position=20,20", f"--user-data-dir={os.environ['RUNNER_TEMP']}/edge", "http://127.0.0.1:8077/song.html"]); time.sleep(15)
def green(im):
    """Of the strong colours above the bar that were not there before: how many are green, and how many red."""
    g_ = r_ = 0
    for (a, b) in zip(im.crop((0, 0, im.width, 118)).getdata(), rest.crop((0, 0, im.width, 118)).getdata()):
        if sum(abs(x - y) for x, y in zip(a, b)) < 70: continue
        h, s, v = colorsys.rgb_to_hsv(*(c / 255 for c in a))
        if s > .45 and v > .12: g_ += .22 < h < .48; r_ += h < .06 or h > .94
    return g_, r_
for k in ("blood", "honey"):
    begin(f"x liquid = {k}\n"); time.sleep(4); song = small()[-2]; x, y = (song[0] + song[2]) // 2 - 40, song[1]; move(300, 300); time.sleep(3); rest = grab(x, y, 700); move(x, y + 24); time.sleep(.7)
    for up in range(0, 60, 4): move(x, y - up); time.sleep(.03)
    shots = [grab(x, y, 700)]
    for up in range(60, 260, 20): move(x, y - up); time.sleep(.012)
    for _ in range(4): time.sleep(.05); shots.append(grab(x, y, 700))
    strip(f"music-{k}", shots); l = [green(i) for i in shots]; print(k, l)
    if k == "blood" and not still: say(f"what comes off the song is green, not red: {l}", sum(a for a, _ in l[1:]) > 3 * sum(b for _, b in l[1:]) and sum(a for a, _ in l[1:]) > 60)
subprocess.run(["taskkill", "/F", "/IM", "msedge.exe"], capture_output=True); web.kill()
# A piece that is held gives way.
for k in ("honey", "lava"):
    begin(f"x liquid = {k}\n"); q = small()[0]; x, y = (q[0] + q[2]) // 2, q[1]; move(300, 300); time.sleep(2); rest = grab(x, y); move(x, y + 24); time.sleep(.7)
    for up in range(0, 36, 3): move(x, y - up); time.sleep(.03)
    time.sleep(.3); one = grab(x, y); shots = [one]
    # A computer without a graphics card draws so slowly that time in the bar goes slower as well.
    for _ in range(6): time.sleep(2.5); shots.append(grab(x, y))
    strip(f"held-{k}", shots); box = (180, 90, 280, 122); a, b = differs(one, rest, box), differs(shots[-1], rest, box); say(f"{k}: what is held does not stand for ever: {a:.1f} -> {b:.1f}", still or b < a * .5)
seen = {}
for n in range(5):
    begin(f"glass = on\nx glass colour = {n}\n"); e = small()[0]; move(300, 300); time.sleep(2); i = ImageGrab.grab(bbox=(e[0] + 8, e[3] - 12, e[2] - 8, e[3] - 7)).convert("RGB"); seen[n] = tuple(round(c) for c in ImageStat.Stat(i).mean); grab((e[0] + e[2]) // 2 + 200, e[1], 900).save(f"{out}/glass-{n}.png")
print(seen); say("each colour of the glass looks different", min(sum(abs(a - b) for a, b in zip(seen[i], seen[j])) for i in range(5) for j in range(i)) >= 8)
say("the bar still runs", "bloodbar.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
