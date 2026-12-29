"""A film fills the screen while a window on another one is clicked. For throwaway computers only: python tools/try-full-screen.py bloodbar.exe pictures
The computer has one screen, so the other window lies beside it, where a second one would be."""
import ctypes as C, os, subprocess, sys, time
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3]); os.makedirs(out, exist_ok=True)
u = C.WinDLL("user32"); u.SetProcessDPIAware()
u.FindWindowW.restype = u.GetForegroundWindow.restype = W.HWND
u.FindWindowW.argtypes = [W.LPCWSTR, W.LPCWSTR]
for f in (u.IsWindowVisible, u.SetForegroundWindow, u.BringWindowToTop): f.argtypes = [W.HWND]
u.ShowWindow.argtypes = [W.HWND, C.c_int]; u.SetWindowPos.argtypes = [W.HWND, W.HWND] + [C.c_int] * 4 + [W.UINT]
bad = 0


def say(what, good):
    global bad; bad += not good; print("ok  " if good else "BAD ", what, flush=True)


def bar(): h = u.FindWindowW("BloodBarInput", None); return bool(h and u.IsWindowVisible(h))
def title(): b = C.create_unicode_buffer(200); u.GetWindowTextW(u.GetForegroundWindow(), b, 200); return b.value
def front(h):
    # Windows' own Search opens by itself on a fresh computer and holds the front.
    subprocess.run(["taskkill", "/F", "/IM", "SearchHost.exe"], capture_output=True)
    # Alt lets a program that is not in front change what is.
    u.keybd_event(0x12, 0, 0, 0); u.SetForegroundWindow(h); u.keybd_event(0x12, 0, 2, 0); time.sleep(2.5)


code = "import tkinter as t;r=t.Tk();r.title('{0}');r.configure(bg='{1}');{2};r.mainloop()"
def window(name, colour, how):
    subprocess.Popen([sys.executable, "-c", code.format(name, colour, how)])
    for _ in range(40):
        time.sleep(.25); h = u.FindWindowW(None, name)
        if h: return h
    sys.exit(f"no window {name}")


# The first pages of a new Windows lie over everything.
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost, UserOOBEBroker, WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force -ErrorAction Ignore"]); time.sleep(2)
subprocess.Popen([exe, "--try"]); time.sleep(16)
w, h = u.GetSystemMetrics(0), u.GetSystemMetrics(1); print("screen", w, h)
say("the bar is there", bar())
film = window("Film", "#204060", "r.overrideredirect(0);r.attributes('-fullscreen',1)")
beside = window("Beside", "#604020", f"r.geometry('500x400+{w + 200}+200')")
here = window("Here", "#206040", "r.geometry('500x400+200+200')"); u.ShowWindow(here, 6); time.sleep(1)
front(film); say(f"it goes away for the film ({title()})", title() == "Film" and not bar())
front(beside); time.sleep(2); say(f"and stays away when another screen is clicked ({title()})", title() == "Beside" and not bar())
u.ShowWindow(here, 9); front(here); say(f"a window on this screen brings it back ({title()})", title() == "Here" and bar())
front(film); say(f"the film again ({title()})", title() == "Film" and not bar())
front(beside); say(f"beside again ({title()})", not bar())
u.ShowWindow(film, 6); time.sleep(3); say("the film is put away: it comes back", bar())
u.ShowWindow(film, 9); front(film); front(beside); say("away once more", not bar())
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-CimInstance Win32_Process | ? { $_.CommandLine -match \"title\\('Film'\\)\" } | % { Stop-Process -Id $_.ProcessId -Force }"]); time.sleep(3)
say("the film ends: it comes back", bar())
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
