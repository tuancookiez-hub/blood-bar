"""Looks at the network beside the speaker, with and without a connection. For throwaway computers only: python tools/try-network.py bloodbar.exe pictures"""
import os, subprocess, sys, time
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
    """The colours of a place on the screen."""
    dc = u.GetDC(None); l = [g.GetPixel(P(dc), x, y) for x in range(*b[0::2], 1) for y in range(*b[1::2], 1)]; u.ReleaseDC(None, P(dc)); return l
ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"); print("screen", screen(1920, 1080))
total = lambda: sum(b[2] - b[0] for b in islands())
begin("x network sign = off\n"); without = total(); before = islands(); picture("net-off")
begin(); with_ = total(); now = islands(); picture("net-on"); say(f"there is room for one more sign: {without} -> {with_}", with_ - without == 30)
grown = [b for b in now if b[2] - b[0] - 30 in [q[2] - q[0] for q in before] and b[2] - b[0] not in [q[2] - q[0] for q in before]]; say(f"in one island: {grown}", len(grown) == 1)
i = grown[0]; x = i[2] - 30 * (i[2] - i[0] - 1) // 30; place = (i[0] + 6, i[1] + 8, i[0] + 40, i[3] - 8)
click(i[0] + 23, (i[1] + i[3]) // 2, 2); picture("net-panel"); say(f"a click opens the quick settings: {big()}", len(big()) > 0)
click(i[0] + 23, (i[1] + i[3]) // 2, 2); say("another one closes them", not big()); move(300, 300); time.sleep(1)
on = look(place)
# The network comes back by itself, whatever happens here.
subprocess.Popen(["powershell", "-NoProfile", "-Command", "$n = @(Get-NetAdapter | ? Status -eq Up | % Name); $n | % { Disable-NetAdapter -Name $_ -Confirm:$false }; Start-Sleep 22; $n | % { Enable-NetAdapter -Name $_ -Confirm:$false }"])
time.sleep(17); off = look(place); picture("net-gone"); time.sleep(40); again = look(place); picture("net-back")
say("without a network the sign is another one", sum(p != q for p, q in zip(on, off)) > 40); say("and it comes back", sum(p != q for p, q in zip(on, again)) < sum(p != q for p, q in zip(on, off)))
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
