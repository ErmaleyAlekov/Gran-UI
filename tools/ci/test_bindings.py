"""Проверка обёрток на одной сборке C ABI / Test all wrappers against one C ABI build."""

import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def main():
    root = Path(__file__).resolve().parents[2]
    windows = os.name == "nt"
    library = (root / "bin" / ("gran_c.dll" if windows else "libgran_c.so")).resolve(strict=True)
    env = dict(os.environ, GRAN_UI_LIBRARY=str(library))
    search = "PATH" if windows else "LD_LIBRARY_PATH"
    env[search] = os.pathsep.join(filter(None, [str(root / "bin"), env.get(search)]))

    def run(*args):
        subprocess.run(args, cwd=root, env=env, check=True, timeout=180)

    run(sys.executable, "-B", "bindings/tests/test_python.py", "-v")
    run("dotnet", "build", "bindings/tests/csharp/Smoke.csproj", "--disable-build-servers", "-m:1")
    run("dotnet", "bindings/tests/csharp/bin/Debug/net9.0/Smoke.dll")
    with TemporaryDirectory() as classes:
        run("javac", "-encoding", "UTF-8", "-d", classes,
            "bindings/java/src/granui/Application.java", "bindings/tests/java/Smoke.java")
        run("java", "--enable-native-access=ALL-UNNAMED", "-cp", classes, "Smoke", str(library))


if __name__ == "__main__":
    main()
