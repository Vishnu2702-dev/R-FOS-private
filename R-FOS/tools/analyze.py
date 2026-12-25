"""Use the Clang Static Analyzer on every built C translation unit."""
import pathlib
import subprocess
import sys
import json

directory = pathlib.Path(sys.argv[1]).resolve()
db = json.loads((directory / "compile_commands.json").read_text())
if not db:
    raise SystemExit("Empty compilation database")
print(subprocess.check_output(["clang","--version"],text=True).splitlines()[0])
root = pathlib.Path(__file__).resolve().parents[1]
for item in db:
    name = pathlib.Path(item["file"]).relative_to(root).as_posix()
    cmd = ["clang", "--analyze", "-std=c11", "-Iinclude", "-Ikernel", "-DRF_INJECTION",
           "-Wall", "-Wextra", "-Werror", "-Xanalyzer", "-analyzer-output=text", name]
    r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if r.returncode or r.stderr.strip() or r.stdout.strip():
        sys.exit(name+"\n"+r.stdout+r.stderr)
    print("No diagnostics", name)
print(len(db), "translation units, host configuration")
