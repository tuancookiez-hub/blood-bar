"""Looks at the network beside the speaker, with and without a connection. For throwaway computers only: python tools/try-network.py bloodbar.exe pictures      Needs pillow."""
import os, subprocess, sys, time
from PIL import ImageGrab
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse and cuts the network.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
# The mouse, the pictures and the places of the bar are those of try-power.py, up to its own trials.
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c): return subprocess.run(["powershell", "-NoProfile", "-Command", c], capture_output=True, text=True).stdout.strip()
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
def begin(more=""): subprocess.run([exe, "--quit"]); time.sleep(4); open(HOME + "/settings.txt", "w").write("glass = off\n" + more); subprocess.Popen([exe, "--try"]); time.sleep(16)
def islands(): return [b for b in boxes() if b[3] - b[1] < 60 and b[2] - b[0] > 30]
def look(b):
    """The bright dots of a place on the screen. Asked dot by dot it takes ten seconds and more, and the network is back before the answer."""
    im = ImageGrab.grab(bbox=b).convert("RGB"); d = im.load(); return {(x, y) for x in range(im.width) for y in range(im.height) if min(d[x, y]) > 120}
ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"); print("screen", screen(1920, 1080))
total = lambda: sum(b[2] - b[0] for b in islands())
begin("x network sign = off\n"); clear(); without = total(); before = islands(); picture("net-off")
begin(); clear(); with_ = total(); now = islands(); picture("net-on"); 
grown = [b for b in now if b[2] - b[0] - 30 in [q[2] - q[0] for q in before] and b[2] - b[0] not in [q[2] - q[0] for q in before]]; say(f"one island has room for one more sign: {grown}", len(grown) == 1)
i = grown[0]; place = (i[0] + 6, i[1] + 8, i[0] + 32, i[3] - 8)
click(i[0] + 18, (i[1] + i[3]) // 2, 2); picture("net-panel"); say(f"a click opens its panel: {big()}", len(big()) > 0)
click(i[0] + 18, (i[1] + i[3]) // 2, 2); say("another one closes them", not big()); move(300, 300); time.sleep(1)
on = look(place)
# The network comes back by itself, whatever happens here.
subprocess.Popen(["powershell", "-NoProfile", "-Command", "$n = @(Get-NetAdapter | ? Status -eq Up | % Name); $n | % { Disable-NetAdapter -Name $_ -Confirm:$false }; Start-Sleep 30; $n | % { Enable-NetAdapter -Name $_ -Confirm:$false }"])
# Only the sign counts, not the blood behind it. It may lie a dot beside its old place.
alike = lambda a, b: max(len(a & {(x + d, y) for x, y in b}) for d in (-1, 0, 1))
gone = None
for _ in range(20):
    time.sleep(1); up = ps("@(Get-NetAdapter | ? Status -eq Up).Count")
    if up == "0": time.sleep(7); gone = look(place); picture("net-gone"); break
say(f"the network was cut: adapters up {up}", gone is not None)
time.sleep(45); again = look(place); picture("net-back"); a, c, b_ = on, again, gone or on
say(f"without a network the sign is another one: {len(a)} bright dots, {len(b_)} then, {alike(a, b_)} the same", alike(a, b_) < len(a) * .7); say(f"and it comes back: {len(c)}, {alike(a, c)} the same", alike(a, c) > len(a) * .6)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
