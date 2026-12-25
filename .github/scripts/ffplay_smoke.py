"""Bounded FFplay smoke test for Windows CI; reports error dialogs on timeout."""
import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import subprocess
import sys

ctypes.windll.kernel32.SetErrorMode(0x8003)
env = os.environ.copy()
root = os.environ["SystemRoot"]
env["PATH"] = os.path.join(root, "System32") + os.pathsep + root
env["FFREPORT"] = "file=ffplay-report.log:level=48"
if sys.argv[1] == "version":
    args = ["./ffplay.exe", "-report", "-version"]
else:
    env["SDL_AUDIODRIVER"] = "dummy"
    args = ["./ffplay.exe", "-nodisp", "-autoexit", "-t", "2", "-v", "info", sys.argv[2]]

p = subprocess.Popen(args, env=env)
try:
    rc = p.wait(timeout=20)
except subprocess.TimeoutExpired:
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user32.EnumWindows.argtypes = [callback, wintypes.LPARAM]
    user32.EnumChildWindows.argtypes = [wintypes.HWND, callback, wintypes.LPARAM]
    user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user32.SendMessageTimeoutW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM, wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t)]
    def describe(hwnd, child=False):
        buf = ctypes.create_unicode_buffer(2048)
        if child:
            result = ctypes.c_size_t()
            user32.SendMessageTimeoutW(hwnd, 0x000D, len(buf), ctypes.addressof(buf), 2, 500, ctypes.byref(result))
        else:
            user32.GetWindowTextW(hwnd, buf, len(buf))
        print("window", hex(hwnd or 0), repr(buf.value), flush=True)
    @callback
    def child(hwnd, _):
        describe(hwnd, True)
        return True
    @callback
    def top(hwnd, _):
        pid = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value == p.pid:
            describe(hwnd)
            user32.EnumChildWindows(hwnd, child, 0)
        return True
    user32.EnumWindows(top, 0)
    report = Path("ffplay-report.log")
    print(report.read_text(errors="replace") if report.exists() else "No FFplay report created", flush=True)
    p.kill()
    p.wait()
    raise
if rc:
    raise SystemExit(rc)
