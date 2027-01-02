"""More apps than fit on the bar: turns them with the wheel, and opens, closes and right-clicks those in the list behind the dots, with a real
mouse. For throwaway computers only: python tools/try-apps.py bloodbar.exe pictures      Needs pillow."""
import ctypes as C, os, shutil, subprocess, sys, time, winreg
from PIL import ImageChops, ImageGrab, ImageStat
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])
# try-power.py keeps wsl.exe away with rundll32, whose error box would come to the front in the middle and turn the bar to itself. This one is silent.
with winreg.CreateKeyEx(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\wsl.exe", 0, winreg.KEY_SET_VALUE) as k: winreg.SetValueEx(k, "Debugger", 0, winreg.REG_SZ, f'"{sys.base_prefix}\\pythonw.exe" -c pass')


HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"]); print("screen", screen(1280, 720))
# Error boxes and the welcome of Edge come some time after the start of a new computer, and are apps as well.
def quiet():
    for n in ("rundll32.exe", "msedge.exe"): subprocess.run(["taskkill", "/F", "/IM", n], capture_output=True)
for _ in range(12): quiet(); time.sleep(5)
# Each copy of Python under a name of its own is an app of its own.
base = sys.base_prefix; names = [f"Trial{chr(65 + i)}" for i in range(16)]; run = {}
for i, n in enumerate(names):
    shutil.copy(base + "/pythonw.exe", f"{base}/{n}.exe"); run[n] = subprocess.Popen([f"{base}/{n}.exe", "-c", f"import tkinter as t; r=t.Tk(); r.title('{n}'); r.geometry('220x90+{40 + i * 55}+{40 + i * 14}'); r.mainloop()"]); time.sleep(1)
time.sleep(4); subprocess.run([exe, "--quit"]); time.sleep(4)
quiet()
open(HOME + "/settings.txt", "w").write("x motion = quick\n"); subprocess.Popen([exe, "--try"]); time.sleep(18); clear()
def island(): return max((q for q in boxes() if q[3] - q[1] < 60), key=lambda q: q[2] - q[0])
def lists(): p = [q for q in boxes() if q[3] - q[1] > 70 and q[2] - q[0] in range(240, 520)]; return p[0] if p else None
shots = 0
def shot():
    global shots
    q = island(); move(640, 400); time.sleep(1.2); i = ImageGrab.grab(bbox=(q[0] + 50, q[1], q[2] - 50, q[3])).convert("RGB"); shots += 1; i.save(f"{out}/step-{shots:02}.png"); print(f"    step {shots}: {q}, in front: {front()!r}"); return i
def other(x, y): return ImageStat.Stat(ImageChops.difference(x, y).convert("L")).mean[0]
def wheel(n, flag=0x800):
    q = island(); move((q[0] + q[2]) // 2, q[1] + 24); time.sleep(.5); u.mouse_event(flag, 0, 0, C.c_ulong(n & 0xFFFFFFFF), 0); time.sleep(1.2)
def dots(): q = island(); click(q[2] - 5 - 23, q[1] + 24, 1.8); return lists()
def alike(x, y): return other(x, y) < 1.5
def esc(): u.keybd_event(27, 0, 0, 0); time.sleep(.04); u.keybd_event(27, 0, 2, 0); time.sleep(1.2)
def alive(): return [n for n in names if run[n].poll() is None]
def front(): t = C.create_unicode_buffer(99); u.GetWindowTextW(u.GetForegroundWindow(), t, 99); return t.value
def row(p, k): return p[1] + 7 + 30 + 34 * k + 17
def left(p): return p[0] + (250 if p[2] - p[0] > 400 else p[2] - p[0])
q = island(); print("island", q, "apps", len(alive())); picture("bar")
# The last one to open is in front, so the bar stands at its end: turn it all the way back.
# All trial apps look alike, so only the pinned ones at the
# beginning show that it turned.
for _ in range(12): wheel(120)
start = shot(); wheel(-120); one = shot(); picture("rolled"); say(f"the wheel turns the apps: {other(start, one):.1f}", other(start, one) > 3)
wheel(120); say(f"and back: {other(start, shot()):.1f}", other(start, shot()) < 1.5)
wheel(120, 0x1000); say(f"a wheel to the side does too: {other(start, shot()):.1f}", other(start, shot()) > 3); wheel(-120, 0x1000)
p = dots(); picture("list"); say(f"the dots show the others: {p}", p is not None)
if p:
    n = len(alive()); click(left(p) - 18 - 7, row(p, 1), 2.5); picture("closed"); now = lists(); say(f"the cross closes one and the list stays: {n} -> {len(alive())}, {p} -> {now}", len(alive()) == n - 1 and now is not None)
    p = now or dots(); move(p[0] + 90, row(p, 2)); time.sleep(.5); send(8); time.sleep(.04); send(16); time.sleep(1.8); picture("menu"); m = lists(); say(f"the right button opens its menu: {m}", m is not None and m != p)
    if m: n = len(alive()); click(m[0] + 90, m[3] - 7 - 17, 2.5); say(f"which closes it: {n} -> {len(alive())}", len(alive()) == n - 1)
    was = front(); p = dots()
    if p: picture("list-2"); click(p[0] + 90, row(p, 2), 2.5); picture("opened"); say(f"a press opens one: {was} -> {front()}", front() != was); say(f"and turns it into sight: {other(start, shot()):.1f}", other(start, shot()) > 3)
esc()
# When all fit there are no dots, and the wheel does nothing.
for n in alive()[3:]: run[n].kill()
time.sleep(4); wheel(-120); few = shot(); picture("few"); wheel(-120); say(f"with few apps nothing turns: {other(few, shot()):.1f}", other(few, shot()) < 1.5)
for n in alive(): run[n].kill()
say("the bar still runs", "bloodbar.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
