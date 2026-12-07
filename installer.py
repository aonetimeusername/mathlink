#!/usr/bin/env python3
"""Install MathLink / ChemLink on a Mac and a Casio fx-CG50.

Run it from the unpacked release folder with the system Python:

    /usr/bin/python3 installer.py --check            # check files, tools and your AI sign-in; changes nothing
    /usr/bin/python3 installer.py                    # build + install the Mac app, then the calculator add-in
    /usr/bin/python3 installer.py --app-only         # only the Mac app
    /usr/bin/python3 installer.py --calculator-only  # only the .g3a (calculator in USB Flash mode)
    /usr/bin/python3 installer.py --backend codex    # answer through Codex CLI instead of Claude Code

What it does:
  * checks MANIFEST.json, macOS 13+, Apple Command Line Tools (python3, swiftc);
  * builds the Mac app from host/*.swift on THIS Mac (nothing prebuilt for the Mac
    is shipped), adds the Python bridge and the USB library, signs it ad hoc;
  * installs it to ~/Applications (an older copy with the same bundle id is kept
    as a dated backup) and writes a small "Open ....command" launcher next to it;
  * copies the calculator add-in (.g3a) to the calculator's USB Flash drive after
    checking that the drive really is an fx-CG50 (USB, FAT, @MainMem), keeps a
    backup of a different older copy, verifies the bytes and ejects the drive.

It never reads or copies login tokens or API keys. It uses your own Claude Code or
Codex CLI sign-in; you sign in yourself.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import platform
import plistlib
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

PACKAGE = Path(__file__).resolve().parent
BACKENDS = ("claude", "codex")
HOST_FILES = ("bridge.py", "chat.py", "service.py", "topics.txt")


class InstallError(Exception):
    pass


def load_release(package=PACKAGE):
    try:
        info = json.loads((package / "release.json").read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        raise InstallError("release.json is missing or broken: " + str(error))
    for key in ("name", "version", "bundle", "executable", "bundle_id", "swift", "g3a", "support"):
        if key not in info:
            raise InstallError("release.json has no '" + key + "'")
    return info


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as file:
        for block in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def verify_payload(package=PACKAGE):
    manifest = json.loads((package / "MANIFEST.json").read_text(encoding="utf-8"))
    bad = []
    for relative, expected in manifest["sha256"].items():
        relative_path = Path(relative)
        if relative_path.is_absolute() or ".." in relative_path.parts:
            raise InstallError("Unexpected path in MANIFEST.json: " + relative)
        path = package / relative_path
        if not path.is_file() or path.is_symlink() or sha256(path) != expected:
            bad.append(relative)
    if bad:
        raise InstallError("Missing or changed files (download the zip again): " + ", ".join(bad[:5]))
    return len(manifest["sha256"])


def check_platform():
    if platform.system() != "Darwin":
        raise InstallError("This installer is for macOS.")
    release = platform.mac_ver()[0]
    if not release or int(release.split(".")[0]) < 13:
        raise InstallError("macOS 13 or newer is required (found " + (release or "unknown") + ").")
    machine = platform.machine()
    if machine not in ("arm64", "x86_64"):
        raise InstallError("Unsupported Mac architecture: " + machine)
    return release, machine


def find_swiftc():
    for candidate in (shutil.which("swiftc"), "/usr/bin/swiftc"):
        if candidate and Path(candidate).is_file() and os.access(candidate, os.X_OK):
            probe = subprocess.run([candidate, "--version"], stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True, timeout=60)
            if probe.returncode == 0:
                return candidate, probe.stdout.strip().splitlines()[0]
    raise InstallError("swiftc not found. Install Apple Command Line Tools: run  xcode-select --install"
                       "  and confirm the system dialog, then run this installer again.")


def set_backend(bridge_text, backend):
    """Return bridge.py text with BACKEND set; the line must exist exactly once."""
    if backend not in BACKENDS:
        raise InstallError("--backend must be one of: " + ", ".join(BACKENDS))
    pattern = re.compile(r'^BACKEND = "(claude|codex)"$', re.M)
    if len(pattern.findall(bridge_text)) != 1:
        raise InstallError("bridge.py: could not find the BACKEND line")
    return pattern.sub('BACKEND = "' + backend + '"', bridge_text)


def default_backend(package=PACKAGE):
    match = re.search(r'^BACKEND = "(claude|codex)"$', (package / "host/bridge.py").read_text(encoding="utf-8"), re.M)
    return match.group(1) if match else "claude"


def stage_host(target, backend, package=PACKAGE):
    """Copy the Python bridge, topics and USB library into target (a Resources folder)."""
    target.mkdir(parents=True, exist_ok=True)
    for name in HOST_FILES:
        shutil.copy2(package / "host" / name, target / name)
    bridge = target / "bridge.py"
    bridge.write_text(set_backend(bridge.read_text(encoding="utf-8"), backend), encoding="utf-8")
    shutil.copytree(package / "host/lib", target / "lib", copy_function=shutil.copy2,
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc", ".DS_Store"))
    shutil.copytree(package / "licenses", target / "licenses", copy_function=shutil.copy2)
    shutil.copy2(package / "LICENSE", target / "licenses" / "LICENSE")


def check_backend(backend, package=PACKAGE):
    """Run the bridge's own --check (finds the CLI, checks sign-in and the USB library)."""
    with tempfile.TemporaryDirectory(prefix="link-check-") as temp:
        resources = Path(temp) / "Resources"
        stage_host(resources, backend, package)
        env = os.environ.copy()
        for key in ("ANTHROPIC_API_KEY", "OPENAI_API_KEY", "CODEX_API_KEY"):
            env.pop(key, None)
        env["PYTHONPATH"] = str(resources / "lib")
        env["PYTHONDONTWRITEBYTECODE"] = "1"
        try:
            result = subprocess.run([sys.executable, "-u", str(resources / "bridge.py"), "--check"],
                                    cwd=str(resources), env=env, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, timeout=90)
        except subprocess.TimeoutExpired:
            return False, "the " + backend + " check took longer than 90 s"
    output = result.stdout.strip()
    last = output.splitlines()[-1] if output else ""
    if result.returncode == 0:
        return True, output
    if "not found" in output:
        hint = ("Install Claude Code and sign in (run  claude  once in Terminal)." if backend == "claude"
                else "Install the Codex CLI and sign in (run  codex login  in Terminal).")
        return False, last + "\n" + hint
    return False, last or ("exit code " + str(result.returncode))


def find_cli(backend):
    """Path of the CLI the bridge will use, for the Finder launcher (Finder apps get a short PATH)."""
    env_name = "MATHLINK_CLAUDE" if backend == "claude" else "MATHLINK_CODEX"
    home = Path.home()
    if backend == "claude":
        candidates = [os.environ.get(env_name), shutil.which("claude"), "/opt/homebrew/bin/claude",
                      "/usr/local/bin/claude", str(home / ".local/bin/claude"), str(home / ".claude/local/claude")]
    else:
        candidates = [os.environ.get(env_name), shutil.which("codex"), "/opt/homebrew/bin/codex", "/usr/local/bin/codex"]
        for folder in (Path("/Applications"), home / "Applications"):
            candidates += [str(folder / "ChatGPT.app/Contents/Resources/codex-cli/CodexCLI.app/Contents/MacOS/codex"),
                           str(folder / "Codex.app/Contents/Resources/codex")]
    for candidate in candidates:
        if candidate and Path(candidate).is_file() and os.access(candidate, os.X_OK):
            # Keep the link itself (e.g. ~/.local/bin/claude): its target is a versioned
            # folder that changes when the CLI updates itself.
            return env_name, str(Path(candidate).absolute())
    return env_name, None


def build_app(info, backend, out_dir, package=PACKAGE):
    """Compile the Swift app for this Mac and assemble a signed .app in out_dir."""
    swiftc, _ = find_swiftc()
    app = Path(out_dir) / info["bundle"]
    macos = app / "Contents/MacOS"
    macos.mkdir(parents=True)
    arch = platform.machine()
    sources = [str(package / "host" / name) for name in info["swift"]]
    command = [swiftc, "-O", "-parse-as-library", "-target", arch + "-apple-macosx13.0", *sources,
               "-o", str(macos / info["executable"])]
    print("Building the Mac app (about a minute)...")
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        raise InstallError("Swift build failed:\n" + result.stdout[-2000:])
    shutil.copy2(package / "host/Info.plist", app / "Contents/Info.plist")
    stage_host(app / "Contents/Resources", backend, package)
    subprocess.run(["/usr/bin/codesign", "--force", "--deep", "--sign", "-", str(app)], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run(["/usr/bin/codesign", "--verify", "--deep", "--strict", str(app)], check=True)
    return app


def install_app(info, backend, destination=None, package=PACKAGE):
    bundle = info["bundle"]
    destination = Path(destination) if destination else Path.home() / "Applications" / bundle
    destination = destination.expanduser().absolute()
    if destination.name != bundle or destination.is_symlink():
        raise InstallError("The destination must end with " + bundle + " and must not be a link.")
    destination.parent.mkdir(parents=True, exist_ok=True)
    backup = None
    with tempfile.TemporaryDirectory(prefix="link-install-", dir=str(destination.parent)) as temp:
        staged = build_app(info, backend, temp, package)
        if destination.exists():
            try:
                existing = plistlib.loads((destination / "Contents/Info.plist").read_bytes())
            except Exception as error:
                raise InstallError("An unknown app is already at " + str(destination) + "; it was not changed.") from error
            if existing.get("CFBundleIdentifier") != info["bundle_id"]:
                raise InstallError("A different app is already at " + str(destination) + "; it was not changed.")
            stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
            backup = destination.with_name(destination.stem + " - backup " + stamp + ".app")
            destination.rename(backup)
            print("Previous version kept as:", backup)
        try:
            staged.rename(destination)
        except Exception:
            if backup and not destination.exists():
                backup.rename(destination)
            raise
    env_name, cli = find_cli(backend)
    launcher = destination.parent / ("Open " + info["name"] + ".command")
    content = "#!/bin/zsh\n# Starts " + bundle + " with the path of your " + backend + " CLI.\nopen"
    if cli:
        content += " --env " + shlex.quote(env_name + "=" + cli)
    content += " " + shlex.quote(str(destination)) + "\n"
    launcher.write_text(content)
    launcher.chmod(0o755)
    print("Mac app installed:", destination)
    print("Start it with:", launcher)
    return destination, launcher


def disk_info(volume):
    result = subprocess.run(["/usr/sbin/diskutil", "info", "-plist", str(volume)],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=20)
    if result.returncode:
        raise InstallError("Could not read the calculator drive information.")
    return plistlib.loads(result.stdout)


def validate_volume(volume, info=None):
    volume = Path(volume).resolve()
    if not volume.is_dir() or volume.parent != Path("/Volumes"):
        raise InstallError("Give the root of a mounted drive inside /Volumes.")
    info = disk_info(volume) if info is None else info
    size = info.get("VolumeTotalSpace", info.get("TotalSize", 0))
    if (info.get("Internal", True) or str(info.get("BusProtocol", "")).upper() != "USB"
            or info.get("FilesystemType") != "msdos" or not 0 < size <= 64 * 1024 * 1024
            or info.get("MountPoint") != str(volume) or not (volume / "@MainMem").is_dir()):
        raise InstallError("This drive does not look like an fx-CG50 in USB Flash mode. Nothing was written.")
    if info.get("ReadOnlyVolume", False):
        raise InstallError("The calculator drive is read-only.")
    return volume


def find_volumes():
    found = []
    for candidate in Path("/Volumes").iterdir():
        if not candidate.is_dir() or candidate.is_symlink():
            continue
        try:
            found.append(validate_volume(candidate))
        except (InstallError, OSError, subprocess.SubprocessError, ValueError):
            pass
    return found


def install_calculator(info, volume, backup_root=None, package=PACKAGE, validator=validate_volume):
    volume = validator(volume)
    source = package / "calculator" / info["g3a"]
    destination = volume / info["g3a"]
    if destination.is_symlink():
        raise InstallError("Unexpected link instead of the add-in on the calculator.")
    data = source.read_bytes()
    if destination.exists():
        if destination.read_bytes() == data:
            print("The calculator already has this version of", info["name"] + ".")
            return destination
        backup_root = Path(backup_root) if backup_root else Path.home() / "Library/Application Support" / info["support"] / "Backups"
        backup_root.mkdir(parents=True, exist_ok=True)
        stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
        backup = backup_root / (Path(info["g3a"]).stem + "-" + stamp + ".g3a")
        shutil.copy2(destination, backup)
        print("Old add-in from the calculator saved to:", backup)
    with tempfile.NamedTemporaryFile(prefix="LK", suffix=".tmp", dir=str(volume), delete=False) as file:
        temp = Path(file.name)
        try:
            file.write(data)
            file.flush()
            os.fsync(file.fileno())
        except Exception:
            temp.unlink()
            raise
    try:
        if temp.read_bytes() != data:
            raise InstallError("Write check failed.")
        os.replace(str(temp), str(destination))
        if destination.read_bytes() != data:
            raise InstallError("Final file check failed; do not eject, run the installer again.")
    finally:
        if temp.exists():
            temp.unlink()
    print(info["g3a"], "written and verified:", destination)
    return destination


def main(argv=None):
    info = load_release()
    parser = argparse.ArgumentParser(description="Install " + info["name"] + " " + info["version"] +
                                     " on this Mac and a Casio fx-CG50")
    parser.add_argument("--check", action="store_true", help="check everything, change nothing")
    parser.add_argument("--app-only", action="store_true", help="install only the Mac app")
    parser.add_argument("--calculator-only", action="store_true", help="install only the calculator add-in")
    parser.add_argument("--backend", choices=BACKENDS, help="AI CLI that answers (default: as in host/bridge.py)")
    parser.add_argument("--volume", type=Path, help="calculator drive root inside /Volumes")
    parser.add_argument("--destination", type=Path, help="another path for " + info["bundle"])
    parser.add_argument("--no-eject", action="store_true", help="leave the calculator drive mounted")
    parser.add_argument("--launch", action="store_true", help="open the Mac app after installing")
    args = parser.parse_args(argv)
    if args.app_only and args.calculator_only:
        raise InstallError("Choose only one of --app-only and --calculator-only.")
    backend = args.backend or default_backend()

    release, machine = check_platform()
    print(info["name"], info["version"], "| macOS", release, machine)
    count = verify_payload()
    print("Files: OK (" + str(count) + " checked against MANIFEST.json)")
    print("Python:", sys.executable, platform.python_version())
    problems = []
    if not args.calculator_only:
        try:
            print("Swift:", find_swiftc()[1])
        except InstallError as error:
            problems.append(str(error))
            print("Swift: MISSING")
        ok, report = check_backend(backend)
        print("AI backend (" + backend + "):", "OK" if ok else "NOT READY")
        for line in report.splitlines():
            print("  " + line)
        if not ok:
            problems.append("The " + backend + " CLI is not ready; the app will install, but answers need it.")
    if args.check:
        volumes = find_volumes()
        print("Calculator drive:", ", ".join(map(str, volumes)) if volumes else "not connected (that is fine for --check)")
        for problem in problems:
            print("! " + problem)
        print("Check finished." + ("" if not problems else " Fix the items marked ! first."))
        return 0 if not problems else 1
    if problems and any("swiftc" in p for p in problems):
        raise InstallError(problems[0])

    launcher = None
    if not args.calculator_only:
        _, launcher = install_app(info, backend, args.destination)
    if not args.app_only:
        candidates = [args.volume] if args.volume else find_volumes()
        if len(candidates) != 1:
            print("Connect the fx-CG50 by USB and press F1 (USB Flash) on the calculator.")
            print("Then run:  /usr/bin/python3 installer.py --calculator-only")
            if len(candidates) > 1:
                print("More than one candidate drive; choose one with --volume.")
            return 2
        volume = validate_volume(candidates[0])
        install_calculator(info, volume)
        if not args.no_eject:
            subprocess.run(["/usr/sbin/diskutil", "eject", str(volume)], check=True)
            print("Drive ejected. Unplug USB; on the calculator press EXIT, then MENU ->", info["name"] + ".")
    if args.launch and launcher:
        subprocess.run(["/bin/zsh", str(launcher)], check=True)
    print("Daily use: start the Mac app first, open", info["name"], "on the calculator WITHOUT the cable,")
    print("then plug the cable in. F1/EXE sends, F4 phrases, F6 dictation.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (InstallError, OSError, ValueError, subprocess.SubprocessError) as error:
        print("Installer stopped:", error, file=sys.stderr)
        sys.exit(1)
