"""Where a C++ name is defined, who uses it and who calls it, as the compiler sees it: clangd asked over its own protocol.

    python tools/cxx.py refs SetHang            every use, the line each is on
    python tools/cxx.py def PartInHand          where it is declared and defined
    python tools/cxx.py callers skin::SetHang   the functions that call it

Plain search finds the text; this tells `skin::SetHang` from another SetHang, and leaves comments and strings out. Needs clangd (winget install
LLVM.clangd) and a build (build.bat once: the compile commands come from its ninja file). The first run indexes src\\ and takes a while; the index stays
in build\\clangd\\.cache. tools\\ is left out unless --tools is given.
"""
import argparse
import json
import pathlib
import re
import shutil
import subprocess
import sys
import threading
import time
import urllib.parse
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"


def compile_commands(tools):
    """build\\clangd\\compile_commands.json from build\\build.ninja, the mod's own sources (and the tools' with --tools)."""
    ninja = shutil.which("ninja")
    if not ninja:
        sys.exit("ninja is not on the PATH")
    if not (BUILD / "build.ninja").exists():
        sys.exit("no build\\build.ninja: run build.bat once")
    out = subprocess.run([ninja, "-C", str(BUILD), "-t", "compdb"], capture_output=True, text=True, check=True).stdout
    keep = []
    seen = set()
    for entry in json.loads(out):
        path = pathlib.Path(entry["directory"], entry["file"]).resolve()
        if path.suffix != ".cpp" or path in seen or not path.is_relative_to(ROOT):
            continue
        top = path.relative_to(ROOT).parts[0]
        if top not in (("src", "injector", "tools") if tools else ("src", "injector")):
            continue
        seen.add(path)
        entry["command"] += " -m32"
        keep.append(entry)
    folder = BUILD / "clangd"
    folder.mkdir(exist_ok=True)
    target = folder / "compile_commands.json"
    text = json.dumps(keep, indent=1)
    if not target.exists() or target.read_text() != text:
        target.write_text(text)
    return folder, keep


class Clangd:
    def __init__(self, folder):
        exe = shutil.which("clangd")
        if not exe:
            links = pathlib.Path.home() / "AppData/Local/Microsoft/WinGet/Links/clangd.exe"  # (a shell opened before the install)
            exe = str(links) if links.exists() else sys.exit("clangd is not installed: winget install LLVM.clangd")
        self.p = subprocess.Popen([exe, f"--compile-commands-dir={folder}", "--background-index", "--limit-references=0", "--limit-results=0", "--log=error"],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.next = 0
        self.answers = {}
        self.cv = threading.Condition()
        self.indexing = None  # None: not begun; True: under way; False: done
        threading.Thread(target=self._read, daemon=True).start()

    def _send(self, message):
        body = json.dumps({"jsonrpc": "2.0", **message}).encode()
        self.p.stdin.write(b"Content-Length: %d\r\n\r\n" % len(body) + body)
        self.p.stdin.flush()

    def _read(self):
        while True:
            length = 0
            while (line := self.p.stdout.readline()) not in (b"\r\n", b""):
                if line.lower().startswith(b"content-length:"):
                    length = int(line.split(b":")[1])
            if not length:
                return
            m = json.loads(self.p.stdout.read(length))
            with self.cv:
                if "method" in m and "id" in m:
                    self._send({"id": m["id"], "result": None})
                elif m.get("method") == "$/progress":
                    kind = m["params"]["value"]["kind"]
                    self.indexing = kind != "end"
                elif "id" in m:
                    self.answers[m["id"]] = m
                self.cv.notify_all()

    def ask(self, method, params):
        with self.cv:
            self.next += 1
            me = self.next
            self._send({"id": me, "method": method, "params": params})
            if not self.cv.wait_for(lambda: me in self.answers, 300):
                sys.exit(f"clangd gave no answer to {method} in 5 minutes")
            m = self.answers.pop(me)
        if "error" in m:
            sys.exit(f"clangd: {m['error'].get('message')}")
        return m["result"]

    def tell(self, method, params):
        with self.cv:
            self._send({"method": method, "params": params})

    def wait_for_index(self):
        with self.cv:
            self.cv.wait_for(lambda: self.indexing is not None, 10)  # (nothing new to index: it may never begin)
            if self.indexing and not self.cv.wait_for(lambda: self.indexing is False, 1500):
                sys.exit("the index did not finish in 25 minutes")


def local(uri):
    return pathlib.Path(urllib.request.url2pathname(urllib.parse.urlparse(uri).path))


def where(uri, rng, lines={}):
    path = local(uri)
    if path not in lines:
        lines[path] = path.read_text(encoding="utf-8", errors="replace").splitlines()
    n = rng["start"]["line"]
    try:
        name = path.relative_to(ROOT).as_posix()
    except ValueError:
        name = str(path)
    return f"{name}:{n + 1}: {lines[path][n].strip()[:150]}"


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=["refs", "def", "callers"])
    a.add_argument("name", help="a function, type or variable; with its namespace to tell it from others")
    a.add_argument("--tools", action="store_true", help="tools\\ too (the tests; a longer index)")
    args = a.parse_args()
    folder, commands = compile_commands(args.tools)
    c = Clangd(folder)
    began = time.time()
    c.ask("initialize", {"processId": None, "rootUri": ROOT.as_uri(), "capabilities": {"window": {"workDoneProgress": True}}})
    c.tell("initialized", {})
    # (a file opened starts the index; the smallest of them)
    first = min((pathlib.Path(e["directory"], e["file"]).resolve() for e in commands), key=lambda p: p.stat().st_size)
    c.tell("textDocument/didOpen", {"textDocument": {"uri": first.as_uri(), "languageId": "cpp", "version": 1, "text": first.read_text(encoding="utf-8", errors="replace")}})
    c.wait_for_index()
    if time.time() - began > 20:
        print(f"(indexed in {time.time() - began:.0f} s)", file=sys.stderr)
    bare = args.name.split("::")[-1]
    scope = args.name[: -len(bare)].rstrip(":")
    found = [s for s in c.ask("workspace/symbol", {"query": args.name, "limit": 0}) if s["name"] == bare and (s.get("containerName") or "").endswith(scope)]
    if not found:
        # (clangd keeps no name from an unnamed namespace in an included file: src\\*_*.inl, parts of hands.cpp and skin.cpp. Those by text, comments left out.)
        hits = []
        for path in sorted(p for p in (ROOT / "src").rglob("*") if p.suffix in (".cpp", ".h", ".inl")):
            for n, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                if re.search(rf"\b{re.escape(bare)}\b", line.split("//")[0]):
                    hits.append(f"  {path.relative_to(ROOT).as_posix()}:{n}: {line.strip()[:150]}")
        if not any(".inl:" in h for h in hits):
            sys.exit(f"no '{args.name}' in the index")
        print(f"== {args.name}, by text (clangd doesn't index an .inl's unnamed namespace)")
        print("\n".join(hits))
        sys.exit(0)
    opened = {first}
    for s in found:
        at = s["location"]
        path = local(at["uri"])
        if path not in opened:
            opened.add(path)
            c.tell("textDocument/didOpen", {"textDocument": {"uri": at["uri"], "languageId": "cpp", "version": 1, "text": path.read_text(encoding="utf-8", errors="replace")}})
        spot = {"textDocument": {"uri": at["uri"]}, "position": at["range"]["start"]}
        print(f"== {(s.get('containerName') or '') + '::' if s.get('containerName') else ''}{s['name']}")
        if args.what == "refs":
            for r in sorted({where(r["uri"], r["range"]) for r in c.ask("textDocument/references", {**spot, "context": {"includeDeclaration": True}}) or []}):
                print("  " + r)
        elif args.what == "def":
            for ask in ("textDocument/declaration", "textDocument/definition"):
                for r in c.ask(ask, spot) or []:
                    print(f"  {ask.split('/')[1]} {where(r['uri'], r['range'])}")
        else:
            for item in c.ask("textDocument/prepareCallHierarchy", spot) or []:
                for call in c.ask("callHierarchy/incomingCalls", {"item": item}) or []:
                    for r in call["fromRanges"]:
                        print(f"  {call['from']['name']}  {where(call['from']['uri'], r)}")
    c.p.kill()


if __name__ == "__main__":
    main()
