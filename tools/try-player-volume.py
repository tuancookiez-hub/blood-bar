"""Moves the volume in the panel of the song with a real mouse while Edge plays. For throwaway computers with a sound card only:
python tools/try-player-volume.py bloodbar.exe pictures      Needs pycaw, sounddevice and numpy."""
import ctypes as C, math, os, struct, subprocess, sys, time, wave
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
from pycaw.pycaw import AudioUtilities
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
cut = code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')
code = code[:cut]; a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])
def wheel(n): i = IN(0, MI(0, 0, n & 0xFFFFFFFF, 0x800, 0, 0)); u.SendInput(1, C.byref(i), C.sizeof(IN)); time.sleep(.4)
def voices():
    v = {}
    for s in AudioUtilities.GetAllSessions():
        if s.Process: v.setdefault(s.Process.name().lower(), []).append((round(s.SimpleAudioVolume.GetMasterVolume(), 2), s.SimpleAudioVolume.GetMute()))
    return v
def edge(): l = voices().get("msedge.exe"); return l[0] if l else None
def other(): l = voices().get(os.path.basename(sys.executable).lower()); return l[0] if l else None
def total(): return round(AudioUtilities.GetSpeakers().EndpointVolume.GetMasterVolumeLevelScalar(), 2)
def panel(): p = [b for b in boxes() if 340 < b[2] - b[0] < 380 and b[3] - b[1] > 120]; return p[0] if p else None

print("screen", screen(1920, 1080))
song = os.path.join(out, "song.wav"); w = wave.open(song, "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050)
w.writeframes(b"".join(struct.pack("<h", int(6000 * math.sin(i * .09))) for i in range(22050 * 60))); w.close()
page = os.path.join(out, "song.html"); open(page, "w").write('<title>Trial</title><audio id=a src=song.wav autoplay loop controls></audio><script>navigator.mediaSession.metadata=new MediaMetadata({title:"Trial song",artist:"Nobody"});a.play()</script>')
subprocess.Popen([r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", "--no-first-run", "--autoplay-policy=no-user-gesture-required", f"--user-data-dir={out}\\edge", "file:///" + page.replace("\\", "/")])
tone = subprocess.Popen([sys.executable, "-c", "import sounddevice as s,numpy as n;t=n.arange(48000)/48000;s.play((.1*n.sin(2*n.pi*330*t)).astype('float32'),48000,loop=True);s.sleep(10**8)"])
time.sleep(12); print("voices", voices(), "all", total())
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True); open(HOME + "/settings.txt", "w").write("glass = off\n")
subprocess.Popen([exe, "--try"]); time.sleep(16); picture("bar")
say(f"Edge and another program play: {edge()} {other()}", edge() is not None and other() is not None)
for go in range(4):
    if panel(): break
    i = [b for b in boxes() if b[3] - b[1] < 60 and b[2] - b[0] > 250]; print("islands", boxes())
    if i: b = max(i, key=lambda b: b[0]); click(b[0] + 120, (b[1] + b[3]) // 2, 3)
p = panel(); picture("panel"); say(f"the panel of the song opens: {p}", p is not None)
if not p: print(bad, "bad"); sys.exit(1)
start = (other(), total())
x0 = p[2] - 18 - 46 - 88; x1 = x0 + 88; y = p[1] + 7 + 4 + 11
move(int(x0 + (x1 - x0) * .9), y); time.sleep(.3); send(2); time.sleep(.2)
for k in range(9, 2, -1): move(int(x0 + (x1 - x0) * k / 10), y); time.sleep(.06)
time.sleep(.3); send(4); time.sleep(1.5)
picture("lower"); say(f"dragged to 30 percent: Edge {edge()}", abs(edge()[0] - .3) < .04)
say(f"nobody else moved: the other program {other()}, everything {total()}", (other(), total()) == start)
wheel(120 * 5); time.sleep(.6); say(f"the wheel turns it up by ten: {edge()}", abs(edge()[0] - .4) < .04)
was = edge(); click(x0 + 30, y + 26, 1.2); click(p[0] + 50, p[1] + 40, 1.2); say(f"a press on the song's name and on the cover changes nothing: {edge()}", edge() == was and panel() is not None)
click(x0 - 20, y, 1.5); picture("muted"); say(f"a press on the sign mutes it: {edge()}", edge()[1] == 1 and abs(edge()[0] - .4) < .04)
click(x0 - 20, y, 1.5); say(f"and the next one ends that, as loud as before: {edge()}", edge()[1] == 0 and abs(edge()[0] - .4) < .04)
click(x0 - 20, y, 1.5); move(int(x0 + (x1 - x0) * .5), y); press(); time.sleep(1.5); say(f"moving it ends the silence as well: {edge()}", edge()[1] == 0 and abs(edge()[0] - .5) < .04)
for s in AudioUtilities.GetAllSessions():
    if s.Process and s.Process.name().lower() == "msedge.exe": s.SimpleAudioVolume.SetMasterVolume(.8, None)
time.sleep(2.5); picture("elsewhere"); say("still the others as at first", (other(), total()) == start)
subprocess.run([exe, "--quit"]); tone.kill(); time.sleep(3); print(bad, "bad"); sys.exit(1 if bad else 0)
