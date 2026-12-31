"""Uses the signs beside the clock with a real mouse while two programs play: the mixer, the network, the quick settings and their names.
For throwaway computers with a sound card only: python tools/try-mixer.py bloodbar.exe pictures      Needs pycaw, sounddevice and numpy."""
import os, subprocess, sys, time
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
from pycaw.pycaw import AudioUtilities
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c): return subprocess.run(["powershell", "-NoProfile", "-Command", c], capture_output=True, text=True).stdout.strip()
def wheel(n): i = IN(0, MI(0, 0, n & 0xFFFFFFFF, 0x800, 0, 0)); u.SendInput(1, C.byref(i), C.sizeof(IN)); time.sleep(.6)
def voices(): return {s.Process.name().lower(): (round(s.SimpleAudioVolume.GetMasterVolume(), 2), s.SimpleAudioVolume.GetMute()) for s in AudioUtilities.GetAllSessions() if s.Process}
def total(): v = AudioUtilities.GetSpeakers().EndpointVolume; return round(v.GetMasterVolumeLevelScalar(), 2), v.GetMute()
def panel(w): p = [b for b in boxes() if abs(b[2] - b[0] - w) < 12 and b[3] - b[1] > 90]; return p[0] if p else None
def key(k): u.keybd_event(k, 0, 0, 0); time.sleep(.04); u.keybd_event(k, 0, 2, 0); time.sleep(1)


ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"); print("screen", screen(1920, 1080))
play = "import sounddevice as s,numpy as n;t=n.arange(48000)/48000;s.play((%s*n.sin(2*n.pi*330*t)).astype('float32'),48000,loop=True);s.sleep(10**8)"
two = [subprocess.Popen([os.path.join(os.path.dirname(sys.executable), n), "-c", play % a]) for n, a in (("python.exe", .1), ("pythonw.exe", .4))]; time.sleep(8)
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True); open(HOME + "/settings.txt", "w").write("glass = off\n")
subprocess.Popen([exe, "--try"]); time.sleep(16); clear(); print("voices", voices(), "all", total())
i = [b for b in boxes() if b[3] - b[1] < 60 and b[2] - b[0] in (96, 126)]; say(f"network, speaker and quick settings have an island: {i}", len(i) == 1)
if not i: picture("mix-none"); print(boxes(), bad, "bad"); sys.exit(1)
# With a microphone it has a sign more here and a row more in the mixer.
i = i[0]; ear = 50 if i[2] - i[0] == 126 else 0; net, loud, quick, y = i[0] + 18, i[2] - 48, i[2] - 18, (i[1] + i[3]) // 2
for n, x in (("network", net), ("volume", loud), ("quick", quick)): move(x, y - 1); move(x, y); time.sleep(1.4); picture("tip-" + n)
clear(); click(quick, y, 2); picture("mix-quick"); q = panel(424); say(f"the sliders open the quick settings: {q}", q is not None)
# The third of the wide tiles, or wherever it stands, is tried by the picture. Here only the sign itself.
# The volume in there is that of the PC, and its sign is a button.
def quick_drag(a, b_):
    move(int(a), v); time.sleep(.2); send(2); time.sleep(.15)
    for k in range(9): move(int(a + (b_ - a) * k / 8), v); time.sleep(.05)
    time.sleep(.2); send(4); time.sleep(1)
v = q[1] + 197; l, w_ = q[0] + 18, q[2] - q[0] - 36; first = voices(); quick_drag(l + w_ * .9, l + w_ * .6); say(f"its volume is that of the PC: {total()}, the programs stay", abs(total()[0] - .6) < .03 and total()[1] == 0 and voices() == first)
move(l + 20, v); time.sleep(.3); press(); time.sleep(1); picture("quick-muted"); say(f"a press on its sign mutes, as loud as before: {total()}", total()[1] == 1 and abs(total()[0] - .6) < .03)
press(); time.sleep(1); say(f"and the next ends that: {total()}", total()[1] == 0 and abs(total()[0] - .6) < .03)
quick_drag(l + w_ * .6, l - 6); picture("quick-zero"); say(f"dragged to nothing it is muted: {total()}", total()[1] == 1 and total()[0] < .01)
move(l + 20, v); time.sleep(.3); press(); time.sleep(1); say(f"its sign brings back what it was before: {total()}", total()[1] == 0 and abs(total()[0] - .6) < .03)
press(); time.sleep(.8); quick_drag(l + w_ * .5, l + w_ * .99); picture("quick-up"); say(f"and moving it while muted ends that too: {total()}", total()[1] == 0 and total()[0] > .95); say("it stays open", panel(424) is not None)
click(net, y, 2); picture("mix-network"); say("the network opens another panel", panel(424) is None and (panel(320) or panel(340)) is not None)
click(loud, y, 2.5); picture("mix"); p = panel(360); say(f"the speaker opens the mixer: {p}", p is not None)
if not p: print(boxes(), bad, "bad"); sys.exit(1)
say("and nothing is silent by that", not total()[1])
names = ["python.exe", "pythonw.exe"]; x0, x1 = p[0] + 18 + 38, p[2] - 18 - 78; row = lambda k: p[1] + 7 + 30 + 50 + ear + 30 + 50 * k + 34
at = lambda v: int(x0 + (x1 - x0) * v)
def drag(y, v):
    move(at(.9), y); time.sleep(.2); send(2); time.sleep(.15)
    for k in range(9): move(int(at(.9) + (at(v) - at(.9)) * k / 8), y); time.sleep(.05)
    time.sleep(.2); send(4); time.sleep(1)
was, all_ = voices(), total(); drag(row(0), .3); now = voices(); picture("mix-lower")
who = next((n for n in names if now[n] != was[n]), None); other = next(n for n in names if n != who)
say(f"the first slider moves one program to 30 percent: {now}", who is not None and abs(now[who][0] - .3) < .04)
say(f"the other and the PC stay: {now[other]} {total()}", now[other] == was[other] and total() == all_)
move(at(.5), row(1)); time.sleep(.4); wheel(-120 * 10); now = voices(); say(f"the wheel over the second row turns that one down by twenty: {now}", abs(now[other][0] - was[other][0] + .2) < .04 and abs(now[who][0] - .3) < .04)
move(p[2] - 18 - 10, row(0)); time.sleep(.2); press(); time.sleep(1); picture("mix-muted"); now = voices(); say(f"its speaker makes it silent, as loud as before: {now[who]}", now[who][1] == 1 and abs(now[who][0] - .3) < .04 and now[other][1] == 0)
drag(row(0), .6); now = voices(); say(f"moving it ends that: {now[who]}", now[who][1] == 0 and abs(now[who][0] - .6) < .04)
drag(p[1] + 7 + 30 + 34, .5); say(f"the first row is the PC: {total()}", abs(total()[0] - .5) < .04)
move(p[2] - 28, p[1] + 7 + 30 + 34); press(); time.sleep(1); say(f"and its speaker silences the PC: {total()}", total()[1] == 1); press(); time.sleep(1); say("and back", total()[1] == 0)
two[1].kill(); time.sleep(4); picture("mix-one"); n = panel(360); say(f"a program that ends leaves the panel: {p} -> {n}", n is not None and n[1] - p[1] == 50)
click(loud, y, 1.5); say("another press on the speaker closes it", panel(360) is None)
move(quick, y); time.sleep(1.4); picture("tip-again")
subprocess.run([exe, "--quit"]); two[0].kill(); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
