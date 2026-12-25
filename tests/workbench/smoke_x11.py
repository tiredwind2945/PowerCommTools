"""Run under Xvfb with an explicit suite bin directory. No device traffic."""
import ctypes as c
import os
from pathlib import Path
import re
import signal
import socket
import shutil
import subprocess
import sys
import tempfile
import time

X11 = c.CDLL("libX11.so.6")
Xtst = c.CDLL("libXtst.so.6")
display_type = c.c_void_p
window_type = c.c_ulong


def bind(lib, name, result, *args):
    function = getattr(lib, name)
    function.restype = result
    function.argtypes = list(args)
    return function


class ClientMessage(c.Structure):
    _fields_ = [
        ("type", c.c_int), ("serial", c.c_ulong), ("send_event", c.c_int),
        ("display", display_type), ("window", window_type), ("message_type", c.c_ulong),
        ("format", c.c_int), ("data", c.c_long * 5)
    ]


class Event(c.Union):
    _fields_ = [("client", ClientMessage), ("padding", c.c_long * 24)]


get_image = bind(X11, "XGetImage", c.c_void_p, display_type, window_type,
                 c.c_int, c.c_int, c.c_uint, c.c_uint, c.c_ulong, c.c_int)
get_pixel = bind(X11, "XGetPixel", c.c_ulong, c.c_void_p, c.c_int, c.c_int)
destroy_image = bind(X11, "XDestroyImage", c.c_int, c.c_void_p)
open_display = bind(X11, "XOpenDisplay", display_type, c.c_char_p)
intern_atom = bind(X11, "XInternAtom", c.c_ulong, display_type, c.c_char_p, c.c_int)
send_event = bind(X11, "XSendEvent", c.c_int, display_type, window_type, c.c_int, c.c_long, c.POINTER(Event))
sync = bind(X11, "XSync", c.c_int, display_type, c.c_int)
raise_window = bind(X11, "XRaiseWindow", c.c_int, display_type, window_type)
set_focus = bind(X11, "XSetInputFocus", c.c_int, display_type, window_type, c.c_int, c.c_ulong)
keysym = bind(X11, "XStringToKeysym", c.c_ulong, c.c_char_p)
keycode = bind(X11, "XKeysymToKeycode", c.c_uint, display_type, c.c_ulong)
motion = bind(Xtst, "XTestFakeMotionEvent", c.c_int, display_type, c.c_int, c.c_int, c.c_int, c.c_ulong)
button = bind(Xtst, "XTestFakeButtonEvent", c.c_int, display_type, c.c_uint, c.c_int, c.c_ulong)
fake_key = bind(Xtst, "XTestFakeKeyEvent", c.c_int, display_type, c.c_uint, c.c_int, c.c_ulong)
display = open_display(None)
assert display, "Run this smoke test inside an isolated Xvfb display"


def wait_for(predicate, description):
    deadline = time.monotonic() + 12
    while time.monotonic() < deadline:
        result = predicate()
        if result:
            return result
        time.sleep(0.10)
    raise AssertionError(description)


def windows(prefix, allow_equivalent=True):
    # Keep the check valid when a system translation is active.
    equivalents = {
        "PowerCommTools 工作台": "PowerCommTools Workbench",
        "PowerCommTools · 文件浏览": "PowerCommTools · File Browser",
        "PowerCommTools · 网络调试": "PowerCommTools · Network Diagnostics",
        "PowerComm103 · 选择工作模式": "PowerComm103 · Choose workspace",
        "PowerComm103 · 主站调试": "PowerComm103 · Master Diagnostics",
        "PowerComm103 · 装置模拟": "PowerComm103 · Station Simulator",
    }
    prefixes = (prefix, equivalents.get(prefix, prefix)) if allow_equivalent else (prefix,)
    tree = subprocess.check_output(["xwininfo", "-root", "-tree"], text=True)
    result = []
    for id_, title, width, height in re.findall(r'\b(0x[\da-f]+) "([^"]+)": .*?\s+(\d+)x(\d+)\+', tree):
        if title.startswith(prefixes) and int(width) > 200 and int(height) > 200:
            info = subprocess.run(["xwininfo", "-id", id_], capture_output=True, text=True)
            if info.returncode == 0 and "Map State: IsViewable" in info.stdout:
                result.append(int(id_, 16))
    return result


def focus(w):
    raise_window(display, w)
    set_focus(display, w, 2, 0)
    sync(display, 0)


def click(w, relative_x, relative_y, double=False):
    focus(w)
    text = subprocess.check_output(["xwininfo", "-id", str(w)], text=True)
    x = int(re.search(r"Absolute upper-left X:\s*(-?\d+)", text)[1])
    y = int(re.search(r"Absolute upper-left Y:\s*(-?\d+)", text)[1])
    motion(display, -1, x + relative_x, y + relative_y, 0)
    for _ in range(2 if double else 1):
        button(display, 1, 1, 0)
        button(display, 1, 0, 0)
        sync(display, 0)
        time.sleep(0.08)


def dimensions(w):
    info = subprocess.check_output(["xwininfo", "-id", str(w)], text=True)
    return (int(re.search(r"Width:\s*(\d+)", info)[1]),
            int(re.search(r"Height:\s*(\d+)", info)[1]))


def title_surface(w):
    # Compare the palette's visible effect, without imposing a particular RGB value.
    focus(w)
    image = get_image(display, w, 5, 19, 1, 1, c.c_ulong(-1).value, 2)
    assert image
    try:
        return get_pixel(image, 0, 0) & 0xffffff
    finally:
        destroy_image(image)


def select_theme(w, index):
    width, _ = dimensions(w)
    x = width - 150
    click(w, x, 22)
    click(w, x, 90 + 42 * index)


def expect_theme(windows_to_check, color):
    for w in windows_to_check:
        try:
            wait_for(lambda: title_surface(w) == color, "Window did not follow the workbench theme")
        except AssertionError:
            screenshot(w, "theme-child-failure.png")
            print("Theme mismatch", hex(w), hex(title_surface(w)), hex(color), flush=True)
            raise


def press(w, name):
    focus(w)
    code = keycode(display, keysym(name.encode()))
    fake_key(display, code, 1, 0)
    fake_key(display, code, 0, 0)
    sync(display, 0)


def close(w):
    event = Event()
    event.client = ClientMessage(33, 0, 1, display, w, intern_atom(display, b"WM_PROTOCOLS", 0),
                                  32, (c.c_long * 5)(intern_atom(display, b"WM_DELETE_WINDOW", 0)))
    assert send_event(display, w, 0, 0, c.byref(event))
    sync(display, 0)


def screenshot(w, name):
    output = os.environ.get("POWERCOMM_WORKBENCH_EVIDENCE")
    if output:
        subprocess.run(["ffmpeg", "-nostdin", "-y", "-v", "error", "-f", "x11grab", "-window_id", hex(w),
                        "-i", os.environ["DISPLAY"], "-frames:v", "1", str(Path(output) / name)], check=True)


def process_id(window_id):
    result = subprocess.check_output(["xprop", "-id", hex(window_id), "_NET_WM_PID"], text=True)
    return int(result.split("=")[1])


def blocked_exit_fixture(bin_dir, env, root):
    # The two controlled helpers are isolated socket peers, not real tools.
    # One reports unsaved work, while the other would accept close if asked.
    stage = root / "fixture-bin"
    stage.mkdir()
    shutil.copy2(bin_dir / "PowerCommTools", stage / "PowerCommTools")
    events = root / "exit-requests"
    fixture = """#!/usr/bin/env python3
import os, pathlib, socket, sys
name = pathlib.Path(sys.argv[0]).name
peer = socket.socket(socket.AF_UNIX)
peer.connect(os.environ["POWERCOMM_WORKBENCH_SOCKET"])
peer.sendall(os.environ["POWERCOMM_WORKBENCH_TOKEN"].encode() + bytes([10]))
for message in peer.makefile("rb"):
    message = message.rstrip()
    if message.startswith(b"prepare "):
        with open(os.environ["PCT_TEST_EVENTS"], "a") as events:
            events.write(name + " prepare" + chr(10))
        answer = b"blocked " if name == "PowerComm61850" else b"ready "
        peer.sendall(answer + message.split()[1] + bytes([10]))
    elif message == b"close":
        with open(os.environ["PCT_TEST_EVENTS"], "a") as events:
            events.write(name + " close" + chr(10))
        break
"""
    for name in ("PowerComm104", "PowerComm61850"):
        executable = stage / name
        executable.write_text(fixture)
        executable.chmod(0o700)
    parent = subprocess.Popen([str(stage / "PowerCommTools")], env={**env, "PCT_TEST_EVENTS": str(events)},
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    try:
        workbench = wait_for(lambda: windows("PowerCommTools 工作台"), "Fixture launcher missing")[0]
        click(workbench, 220, 168, double=True)
        click(workbench, 620, 168, double=True)
        time.sleep(0.55)
        close(workbench)
        time.sleep(0.35)
        press(workbench, "Tab")
        press(workbench, "Return")
        wait_for(lambda: events.exists() and {"PowerComm104 prepare", "PowerComm61850 prepare"}
                 <= set(events.read_text().splitlines()), "Both tools must be checked before closing")
        time.sleep(0.40)
        assert parent.poll() is None and " close" not in events.read_text(), events.read_text()
        print("PASS: unsaved-state veto prevents closing either tool")
    finally:
        if parent.poll() is None:
            os.killpg(parent.pid, signal.SIGTERM)
            parent.wait(timeout=8)


def check_temporary_servers(bin_dir, env, root):
    # Give the regular window a non-default port and an explicitly cleared table.
    settings = Path(env["XDG_CONFIG_HOME"]) / "PowerComm/PowerComm104.conf"
    settings.parent.mkdir(parents=True, exist_ok=True)
    settings.write_text("[protocols]\niec104\\server\\port=2701\niec104\\server\\pointTablePath=\n")
    # A self-extracting package supplies a process list beside the executable.
    package = root / "104 临时目录"
    package.mkdir()
    executable = shutil.copy2(bin_dir / "PowerComm104", package)
    registered = package / "powercomm-detached.pids"
    registered.touch()
    primary = subprocess.Popen([executable], env=env)
    try:
        main = wait_for(lambda: windows("PowerComm104"), "Missing 104 mode selector")[0]
        click(main, 920, 410)
        click(main, 1115, 755)
        children = []
        for port in (2702, 2703):
            click(main, dimensions(main)[0] - 310, 22)
            child = wait_for(lambda: next((w for w in windows("PowerComm104")
                                           if w != main and w not in children), None),
                             "Missing temporary server window")
            children.append(child)
            wait_for(lambda: any(f"server\\port={port}\n" in p.read_text()
                                 and "iec104example.csv" in p.read_text()
                                 for p in root.rglob("PowerComm104.ini")),
                     "Temporary window did not load its own port and example")
        assert len({process_id(w) for w in [main, *children]}) == 3
        assert [int(pid) for pid in registered.read_text().splitlines()] == [
            process_id(w) for w in children]
        assert len(list(root.rglob("PowerComm104.ini"))) == 2
        close(main)
        assert primary.wait(timeout=6) == 0
        assert set(windows("PowerComm104")) == set(children)
        for child in children:
            close(child)
        wait_for(lambda: not list(root.rglob("PowerComm104.ini")), "Temporary settings survived exit")
        assert "server\\port=2701\n" in settings.read_text()
        assert "server\\pointTablePath=\n" in settings.read_text()
    finally:
        for window in windows("PowerComm104"):
            close(window)
        if primary.poll() is None:
            primary.terminate()
            primary.wait(timeout=5)


with tempfile.TemporaryDirectory(prefix="powercomm-workbench-smoke-") as tmp:
    root = Path(tmp)
    bin_dir = Path(sys.argv[1]).resolve()
    values = {key: str(root / key) for key in ("XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME", "XDG_RUNTIME_DIR")}
    Path(values["XDG_RUNTIME_DIR"]).mkdir(mode=0o700)
    env = {**os.environ, **values, "QT_QPA_PLATFORM": "xcb", "QT_QUICK_BACKEND": "software",
           "QT_IM_MODULE": "compose", "TMPDIR": tmp,
           "LANG": "C", "LC_ALL": "C", "LANGUAGE": "C"}
    if sys.argv[2:] == ["--temporary-servers"]:
        check_temporary_servers(bin_dir, env, root)
        sys.exit(0)
    blocked_exit_fixture(bin_dir, env, root)
    log = root / "startup.log"
    with log.open("wb") as stream:
        parent = subprocess.Popen([str(bin_dir / "PowerCommTools")], env=env, stdout=stream, stderr=stream,
                                  start_new_session=True)
    try:
        workbench = wait_for(lambda: windows("PowerCommTools 工作台"), "Missing launcher")[0]
        targets = [
            ("PowerComm104", 220, 168),
            ("PowerComm61850", 620, 168),
            ("PowerCommTools · 文件浏览", 220, 335),
            ("PowerCommTools · 网络调试", 620, 335),
        ]
        modbus_enabled = len(sys.argv) < 3 or sys.argv[2] == "1"
        if modbus_enabled:
            targets.insert(2, ("PowerCommModbus", 220, 236))
        else:
            click(workbench, 220, 236, double=True)
            assert not windows("PowerCommModbus")
        iec103_enabled = len(sys.argv) >= 4 and sys.argv[3] == "1"
        if iec103_enabled:
            targets.insert(2, ("PowerComm103", 620, 236))
        else:
            click(workbench, 620, 236, double=True)
            assert not windows("PowerComm103")
            print("PASS: disabled IEC 103 card does not launch a tool", flush=True)
        opened = {}
        for prefix, x, y in targets:
            click(workbench, x, y, double=True)
            opened[prefix] = wait_for(lambda: windows(prefix), f"Missing {prefix}")[0]
        assert len(set([parent.pid] + [process_id(w) for w in opened.values()])) == len(targets) + 1
        print(f"PASS: {len(targets)} real tools in independent processes", flush=True)
        original = title_surface(workbench)
        select_theme(workbench, 2)
        dark = wait_for(lambda: (current if (current := title_surface(workbench)) != original else None),
                        "Workbench palette menu did not apply the dark theme")
        expect_theme(opened.values(), dark)
        screenshot(workbench, "workbench-dark.png")
        print("PASS: all already-open tools follow the live theme change", flush=True)

        # The title bar button is immediately to the left of the existing theme button.
        # Use the native focus path (not a QML setter) and verify both process titles.
        language_x = dimensions(workbench)[0] - 197
        file_window = opened["PowerCommTools · 文件浏览"]
        assert windows("PowerCommTools Workbench", allow_equivalent=False) == [workbench]
        assert windows("PowerCommTools · File Browser", allow_equivalent=False) == [file_window]
        click(workbench, dimensions(workbench)[0] - 150, 22)
        screenshot(workbench, "workbench-theme-menu.png")
        press(workbench, "Escape")
        click(workbench, language_x, 22)
        screenshot(workbench, "workbench-language-menu.png")
        press(workbench, "Down")
        press(workbench, "Return")
        wait_for(lambda: windows("PowerCommTools 工作台", allow_equivalent=False) == [workbench],
                 "The selected language did not change the launcher title")
        wait_for(lambda: windows("PowerCommTools · 文件浏览", allow_equivalent=False) == [file_window],
                 "The already-open file browser did not follow the launcher language")
        click(workbench, language_x, 22)
        press(workbench, "Escape")
        click(workbench, language_x, 22)
        press(workbench, "Down")
        press(workbench, "Return")
        wait_for(lambda: windows("PowerCommTools Workbench", allow_equivalent=False) == [workbench],
                 "Escape did not dismiss the launcher language popup")
        wait_for(lambda: windows("PowerCommTools · File Browser", allow_equivalent=False) == [file_window],
                 "The already-open file browser did not return to English")
        print("PASS: keyboard language switch updates the existing launcher and file browser", flush=True)

        for prefix, x, y in targets:
            click(workbench, x, y, double=True)
            assert windows(prefix) == [opened[prefix]]
        print("PASS: repeated double-click reuses each original window", flush=True)

        if iec103_enabled:
            entry103 = opened["PowerComm103"]
            pid103 = process_id(entry103)
            entry_title = "PowerComm103 · 选择工作模式"
            master_title = "PowerComm103 · 主站调试"
            station_title = "PowerComm103 · 装置模拟"
            assert not windows(master_title) and not windows(station_title)

            def select_103(w, role):
                width, height = dimensions(w)
                click(w, int(width * (0.35 if role == "master" else 0.65)), height // 2)
                press(w, "Return")

            def open_103_entry(w):
                width, _ = dimensions(w)
                click(w, width - 294, 22)
                return wait_for(lambda: windows(entry_title), "Missing 103 mode entry")[0]

            select_103(entry103, "master")
            main103 = wait_for(lambda: windows(master_title), "Missing 103 master mode")[0]
            assert not windows(entry_title)
            entry103 = open_103_entry(main103)
            assert not windows(station_title), "A mode window opened another mode directly"
            select_103(entry103, "station")
            station103 = wait_for(lambda: windows(station_title), "Missing 103 station window")[0]
            assert process_id(station103) == process_id(main103) == pid103

            # Rapid back-and-forth requests can only raise the fixed entry and role windows.
            for idx in range(12):
                entry103 = open_103_entry(main103 if idx % 2 == 0 else station103)
                assert set(windows("PowerComm103")) == {entry103, main103, station103}
                select_103(entry103, "station" if idx % 2 == 0 else "master")
                wait_for(lambda: not windows(entry_title), "103 entry did not hide after choosing a mode")
                assert set(windows("PowerComm103")) == {main103, station103}

            close(main103)
            wait_for(lambda: not windows(master_title), "Master window did not close")
            assert windows(station_title) == [station103]
            click(workbench, 620, 236, double=True)
            entry103 = wait_for(lambda: windows(entry_title), "Workbench did not return to the fixed 103 entry")[0]
            assert windows(station_title) == [station103] and not windows(master_title)
            select_103(entry103, "master")
            main103 = wait_for(lambda: windows(master_title), "Master window did not reopen")[0]
            assert process_id(main103) == pid103
            assert windows(station_title) == [station103]
            print("PASS: 103 entry exclusively owns two role windows; alternating clicks do not duplicate them",
                  flush=True)
            expect_theme([main103, station103], dark)
        select_theme(workbench, 0)
        blue = wait_for(lambda: (current if (current := title_surface(workbench)) not in (original, dark) else None),
                        "Workbench palette menu did not apply the standard theme")
        expect_theme([w for prefix, w in opened.items() if prefix != "PowerComm103"]
                     + ([main103, station103] if iec103_enabled else []), blue)

        first_pid = process_id(opened[targets[0][0]])
        close(opened[targets[0][0]])
        # Mapping can disappear before the launcher receives QProcess::finished.
        wait_for(lambda: not windows(targets[0][0]) and not Path(f"/proc/{first_pid}").exists(),
                 "104 did not finish closing")
        assert all(windows(p) == [opened[p]] for p, _, _ in targets[1:] if p != "PowerComm103")
        if iec103_enabled:
            assert set(windows("PowerComm103")) == {main103, station103}
        click(workbench, targets[0][1], targets[0][2], double=True)
        reopened = wait_for(lambda: windows(targets[0][0]), "104 did not reopen")[0]
        expect_theme([reopened], blue)
        screenshot(workbench, "workbench-running.png")
        print("PASS: closing one tool is isolated and it can be reopened", flush=True)

        click(workbench, dimensions(workbench)[0] - 22, 22)
        time.sleep(0.45)
        screenshot(workbench, "workbench-exit.png")
        press(workbench, "Escape")
        assert parent.poll() is None
        assert all(windows(p) for p, _, _ in targets)
        print("PASS: cancel leaves all tools open", flush=True)

        click(workbench, dimensions(workbench)[0] - 22, 22)
        time.sleep(0.35)
        press(workbench, "Tab")
        press(workbench, "Return")
        wait_for(lambda: parent.poll() is not None, "Cooperative exit did not complete")
        assert parent.returncode == 0
        assert not any(windows(p) for p, _, _ in targets)
        print(f"PASS: confirmed close exits all {len(targets)} tools and the launcher normally", flush=True)
        parent = subprocess.Popen([str(bin_dir / "PowerCommTools")], env=env, stdout=subprocess.DEVNULL,
                                  stderr=subprocess.DEVNULL, start_new_session=True)
        workbench = wait_for(lambda: windows("PowerCommTools 工作台"), "Relaunched workbench missing")[0]
        expect_theme([workbench], blue)
        close(workbench)
        assert parent.wait(timeout=8) == 0
        print("PASS: theme survives launcher restart and applies when a tool reopens", flush=True)
        errors = log.read_text(errors="replace")
        assert not any(line.startswith(("qrc:", "QQmlApplicationEngine failed")) and
                       ("WorkbenchWindow" in line or "Window is not" in line)
                       for line in errors.splitlines()), errors
    except BaseException:
        print(log.read_text(errors="replace"), file=sys.stderr)
        if windows("PowerCommTools 工作台"):
            screenshot(windows("PowerCommTools 工作台")[0], "workbench-failure.png")
        raise
    finally:
        if parent.poll() is None:
            os.killpg(parent.pid, 15)
            parent.wait(timeout=8)
