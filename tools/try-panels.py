"""The mail on the clock, the microphone and the AI limits, with a real mouse and with notifications of real browsers. For throwaway computers only."""
import json, os, subprocess, sys, time
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
code = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "try-power.py"), encoding="utf-8").read()
code = code[:code.index('subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost')]
a, b = code.index('NOTE = '), code.index('def say('); exec(code[:a] + code[b:])


def ps(c):
    r = subprocess.run(["powershell", "-NoProfile", "-Command", c], capture_output=True, text=True)
    if r.stderr.strip(): print("    ps:", r.stderr.strip()[:200])
    return r.stdout.strip()
def toast(title, text, web=""):
    x = f"<toast><visual><binding template='ToastGeneric'><text>{title}</text><text>{text}</text>" + (f"<text placement='attribution'>{web}</text>" if web else "") + "</binding></visual></toast>"
    ps("[void][Windows.UI.Notifications.ToastNotificationManager,Windows.UI.Notifications,ContentType=WindowsRuntime];[void][Windows.Data.Xml.Dom.XmlDocument,Windows.Data.Xml.Dom.XmlDocument,ContentType=WindowsRuntime];"
       f"$d=New-Object Windows.Data.Xml.Dom.XmlDocument;$d.LoadXml(\"{x}\");[Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('{{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}}\\WindowsPowerShell\\v1.0\\powershell.exe').Show((New-Object Windows.UI.Notifications.ToastNotification $d))"); time.sleep(4)
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True)
def setting(k): return next((l.split(" = ", 1)[1].strip() for l in open(HOME + "/settings.txt", encoding="utf-8") if l.startswith(k + " = ")), None)
def panel(w): p = [q for q in boxes() if abs(q[2] - q[0] - w) < 12 and q[3] - q[1] > 90]; return p[0] if p else None
def islands(): return [q for q in boxes() if q[3] - q[1] < 60 and q[2] - q[0] > 30]
def key(k): u.keybd_event(k, 0, 0, 0); time.sleep(.04); u.keybd_event(k, 0, 2, 0); time.sleep(1)
def right(x, y): move(x, y); time.sleep(.25); send(32); time.sleep(.04); send(64); time.sleep(1.2)
def begin(more):
    subprocess.run([exe, "--quit"]); time.sleep(4); open(HOME + "/settings.txt", "w", encoding="utf-8").write("glass = off\nnotifications = on\n" + more); subprocess.Popen([exe, "--try"]); time.sleep(18); clear()
def tall(p): return p and p[3] - p[1]


ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force"); print("screen", screen(1920, 1080))
now = time.time(); iso = lambda s: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(now + s))
json.dump({"accounts": [{"name": "Gemini", "icon": "C:\\Windows\\System32\\notepad.exe", "windows": [{"label": "5h", "used": 36, "minutes": 300, "resets_at": iso(9000)}, {"label": "week", "used": 71, "minutes": 10080, "resets_at": iso(300000)}]},
                        {"name": "Wallet", "windows": [{"label": "wallet", "used": 6.7, "of": 13.7, "note": "$7.01 left ($6.72 spent)"}]}]}, open(HOME + "/limits.json", "w"))

print("---- mail")
begin(""); off = islands(); begin("x mail = on\n"); on = islands(); picture("mail-none")
wider = [q for o, q in zip(off, on) if q[2] - q[0] - (o[2] - o[0]) >= 18]; print("islands", off, on)
say(f"the clock has room for the mail: {wider}", len(off) == len(on) and len(wider) == 1)
if len(wider) != 1: print(bad, "bad"); sys.exit(1)
c = wider[0]
def mail_at():
    q = min(islands(), key=lambda q: abs((q[0] + q[2]) - (c[0] + c[2]))); return q[0] + 14 + 12, (q[1] + q[3]) // 2
def mail():
    # One that is still closing takes no press, and these computers are slow.
    for _ in range(3):
        if panel(420): break
        click(*mail_at(), 3)
    return panel(420)
p = mail(); empty = tall(p); picture("mail-empty"); key(27)
allowed = ps("[void][Windows.UI.Notifications.Management.UserNotificationListener,Windows.UI.Notifications.Management,ContentType=WindowsRuntime];[Windows.UI.Notifications.Management.UserNotificationListener]::Current.GetAccessStatus()") == "Allowed"
full = lambda n, tabs=True: 14 + 38 + (38 if tabs else 0) + 54 * n
knob = lambda p, k: (p[2] - 18 - (9, 39, 92)[k], p[1] + 7 + 19)  # The gear, the pin and clear all.
line = lambda p, i, tabs=True: p[1] + 7 + 38 + (38 if tabs else 0) + 27 + 54 * i
chip = lambda p, k: (p[0] + 18 + (18, 74)[k], p[1] + 7 + 38 + 17)  # All, and the account after it.
d = os.path.join(os.environ["RUNNER_TEMP"], "web"); os.makedirs(d, exist_ok=True)
open(d + "/i.html", "w").write("<title>Mail</title><script>const q=new URLSearchParams(location.search);Notification.requestPermission().then(p=>{document.title=p;const n=new Notification(q.get('t'),{body:q.get('b')});n.onerror=()=>document.title='error';n.onshow=()=>document.title='shown'})</script>")
subprocess.run([r"C:\Program Files\Git\usr\bin\openssl.exe", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "2", "-subj", "/CN=mail.google.com", "-addext", "subjectAltName=DNS:mail.google.com", "-keyout", d + "/k.pem", "-out", d + "/c.pem"], capture_output=True)
srv = subprocess.Popen([sys.executable, "-c", f"import http.server,ssl,os;os.chdir(r'{d}');s=http.server.ThreadingHTTPServer(('127.0.0.1',8443),http.server.SimpleHTTPRequestHandler);c=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);c.load_cert_chain('c.pem','k.pem');s.socket=c.wrap_socket(s.socket,server_side=True);s.serve_forever()"], stderr=subprocess.DEVNULL)
for k in ("Microsoft\\Edge", "Google\\Chrome"): ps(f"$k='HKLM:\\SOFTWARE\\Policies\\{k}'; New-Item $k -Force | Out-Null; foreach ($n in 'DefaultNotificationsSetting','HideFirstRunExperience','AllowSystemNotifications') {{ Set-ItemProperty $k $n 1 -Type DWord }}")
EDGE, CHROME = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", r"C:\Program Files\Google\Chrome\Application\chrome.exe"
def web(browser, host, t, text="hello"):
    subprocess.Popen([browser, "--no-first-run", "--no-default-browser-check", "--ignore-certificate-errors", "--host-resolver-rules=MAP * 127.0.0.1:8443", "--enable-features=NativeNotifications", "--window-size=700,500", "--window-position=20,20", f"https://{host}/i.html?t={t}&b={text}"]); time.sleep(3); picture("message-" + t); time.sleep(13)
def closed():
    for n in ("msedge.exe", "chrome.exe"): subprocess.run(["taskkill", "/F", "/IM", n], capture_output=True)
    time.sleep(2)
def look(name):
    if panel(420): key(27); time.sleep(2)
    p = mail(); time.sleep(2); picture(name); return p
if not allowed: print("notifications are blocked on this computer, the mail is not tried")
else:
    say(f"the empty inbox says how it begins: {empty}", empty == 14 + 38 + 104 + 52)
    web(CHROME, "mail.google.com", "Anna", "Lunch"); p = look("mail-gmail"); say(f"a mail of Gmail in Chrome is in the inbox, without accounts to choose: {tall(p)} of {full(1, False)}", tall(p) == full(1, False))
    web(EDGE, "mail.qq.com", "Boss", "Friday"); p = look("mail-qq"); say(f"and one of QQ Mail in Edge: {tall(p)} of {full(2)}", tall(p) == full(2))
    web(CHROME, "discord.com", "Alex", "see%20https://mail.google.com/mail/help"); p = look("mail-chat"); say(f"a chat that only names Gmail is not: {tall(p)}", tall(p) == full(2))
    click(*chip(p, 1), 1.5); p = panel(420); picture("filter-gmail"); one = tall(p); key(27)
    web(EDGE, "mail.qq.com", "Boss2"); p = look("filter-after-qq"); say(f"Gmail stays chosen when QQ Mail gets one: {one}, {tall(p)}", one == tall(p) == full(1))
    click(*chip(p, 0), 1.2); p = panel(420); say(f"all of them again: {tall(p)}", tall(p) == full(3))
    move((p[0] + p[2]) // 2, line(p, 1)); time.sleep(1); picture("mail-pointed")
    click(*knob(p, 0), 1.5); p = panel(420); picture("mail-gear"); say(f"the gear shows its settings: {tall(p)}", tall(p) == full(3) + 30)
    click(p[2] - 35, p[1] + 7 + 38 + 15, 1.5); click(*knob(p, 0), 1.5); p = panel(420); click(*knob(p, 1), 1.5); p = panel(420); picture("mail-hidden")
    say(f"pinned and hidden are written down: {setting('x mail pinned')} {setting('x mail count only')}, and the gear closes: {tall(p)}", setting("x mail pinned") == "on" and setting("x mail count only") == "on" and tall(p) == full(3))
    web(CHROME, "mail.google.com", "Secret", "Subject"); p = panel(420); say("pinned it stayed open meanwhile", p is not None); p = p or mail(); click(*knob(p, 1), 1.2); click(*knob(p, 0), 1.2); p = panel(420); click(p[2] - 35, p[1] + 7 + 38 + 15, 1.2); p = look("mail-four"); say(f"four are there: {tall(p)}", tall(p) == full(4))
    say(f"neither is on any more: {setting('x mail pinned')} {setting('x mail count only')}", setting("x mail pinned") == "off" and setting("x mail count only") == "off")
    click(p[2] - 18 - 12, line(p, 0), 2); p = panel(420); say(f"the cross takes one away: {tall(p)}", tall(p) == full(3))
    subprocess.run([exe, "--quit"]); time.sleep(4); subprocess.Popen([exe, "--try"]); time.sleep(18); clear(); p = look("mail-after-restart"); say(f"after a restart the rest is still there: {tall(p)}", tall(p) == full(3))
    click(p[0] + 150, line(p, 0), 3); say("a press on a mail opens it and closes the panel", panel(420) is None); time.sleep(6); closed(); p = look("mail-seen"); say(f"and it counts as seen: {tall(p)}", tall(p) == full(2))
    click(*knob(p, 2), 2); p = panel(420); picture("mail-cleared"); say(f"clear all takes the rest, and it needs no advice now: {tall(p)}", tall(p) == 14 + 38 + 104)
closed(); srv.kill(); key(27)

print("---- limits")
begin("x mail = on\n"); found = None
row = islands(); k = min(range(len(row)), key=lambda k: abs(row[k][2] - c[2])); q = row[k - 1]; click((q[0] + q[2]) // 2, (q[1] + q[3]) // 2, 1.8)
if panel(296): found = q
say(f"the limits open: {found}", found is not None)
if found:
    p = panel(296); picture("limits"); click(p[2] - 26, p[1] + 7 + 15, 1.5); p = panel(296) or p; picture("limits-edit"); rows = p[1] + 7 + 30
    three = rows + 32 * 3 + 30 * 2 + 15; wide = p[2] - p[0] - 36 - 66
    click(p[0] + 18 + 66 + wide / 3 * 1.5, three, 1); s1 = setting("limits shown"); picture("limits-short"); say(f"on the bar: short is saved: {s1}", s1 != "all")
    click(p[2] - 18 - 42 - 80 + 19, rows + 32 + 16, 1); s2 = setting("limits shown"); picture("limits-pill"); say(f"the 5h button of Gemini hides that one: {setting('x win Gemini 5h')}", setting("x win Gemini 5h") == "off"); say(f"and leaves the choice below alone: {s1} -> {s2}", s1 == s2)
    click(p[2] - 35, rows + 32 + 16, 1); say(f"the switch takes Gemini off the bar: {setting('x seat Gemini')}", setting("x seat Gemini") == "panel"); picture("limits-off")
    key(27); time.sleep(1); q = islands()[k - 1]; move(q[0] + 24, (q[1] + q[3]) // 2 - 1); move(q[0] + 24, (q[1] + q[3]) // 2); time.sleep(1.5); picture("limits-tip")

print("---- grok")
# What the Grok CLI writes at every prompt, among much else. First off, then on, then a newer line while the bar runs.
logs = os.path.join(os.environ["USERPROFILE"], ".grok", "logs"); os.makedirs(logs, exist_ok=True); log = os.path.join(logs, "unified.jsonl")
def grok(used): open(log, "a", encoding="utf-8").write(json.dumps({"ts": iso(0), "src": "shell", "pid": 1, "lvl": "info", "msg": "billing: fetched credits config", "ctx": {"config": {"creditUsagePercent": used, "currentPeriod": {"type": "USAGE_PERIOD_TYPE_WEEKLY", "start": iso(-300000), "end": iso(304800)}, "historyLen": 0}}}, separators=(",", ":")) + "\n" + json.dumps({"msg": "x" * 900}) * 1 + "\n")
grok(64.0); begin(""); none_ = islands(); begin("x grok = on\n"); with_ = islands(); picture("grok"); far = lambda l: max(q[2] - q[0] for q in l[-2:]); print("    ", none_, with_)
say(f"Grok is on the bar only when switched on: {far(none_)} -> {far(with_)}", far(with_) - far(none_) > 50)
q = with_[-2]; click((q[0] + q[2]) // 2, (q[1] + q[3]) // 2, 1.8); picture("grok-panel"); p = panel(296); say(f"and in the panel: {p}", p is not None); key(27); grok(65.0); time.sleep(24); picture("grok-later")

print("---- microphone")
try:
    from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume
    from comtypes import CLSCTX_ALL
    d = AudioUtilities.GetMicrophone(); v = d.EndpointVolume if hasattr(d, "EndpointVolume") else C.cast(d.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None), C.POINTER(IAudioEndpointVolume))
    mic = lambda: (round(v.GetMasterVolumeLevelScalar(), 2), v.GetMute()); s = AudioUtilities.GetSpeakers(); loud = s.EndpointVolume if hasattr(s, "EndpointVolume") else C.cast(s.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None), C.POINTER(IAudioEndpointVolume))
    v.SetMasterVolumeLevelScalar(.8, None); v.SetMute(0, None); print("    microphone", mic())
except Exception as x: print("no microphone here, nothing tried:", repr(x)[:160]); d = None
if d:
    time.sleep(3); i = [q for q in islands() if q[2] - q[0] == 126]; say(f"network, microphone, speaker and quick settings: {i}", len(i) == 1)
    if i:
        i = i[0]; y = (i[1] + i[3]) // 2; click(i[0] + 48, y, 2); p = panel(360); picture("mic"); say(f"the microphone opens its panel: {p}", p is not None)
        if p:
            x0, x1, ry = p[0] + 56, p[2] - 96, p[1] + 7 + 30 + 34; at = lambda k: int(x0 + (x1 - x0) * k)
            def drag(a_, b_):
                move(at(a_), ry); time.sleep(.2); send(2); time.sleep(.15)
                for k in range(9): move(at(a_ + (b_ - a_) * k / 8), ry); time.sleep(.05)
                time.sleep(.2); send(4); time.sleep(1)
            drag(.8, .7); say(f"its slider sets the microphone: {mic()}", abs(mic()[0] - .7) < .04)
            drag(.7, -.1); say(f"dragged to nothing it is muted: {mic()}", mic()[1] == 1 and mic()[0] < .01)
            click(p[2] - 28, ry, 1); picture("mic-back"); say(f"its sign brings back the 70 percent of before: {mic()}", mic()[1] == 0 and abs(mic()[0] - .7) < .04)
        if panel(360): key(27)
        v.SetMute(0, None); time.sleep(1); right(i[0] + 48, y); say(f"a middle click mutes the microphone: {mic()}", mic()[1] == 1); picture("mic-muted"); right(i[0] + 48, y); say(f"and back: {mic()}", mic()[1] == 0)
        right(i[0] + 78, y); say("a middle click mutes the speaker", loud.GetMute() == 1); right(i[0] + 78, y); say("and back", loud.GetMute() == 0)
say("the bar still runs", "bloodbar.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
