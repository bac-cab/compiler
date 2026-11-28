from pathlib import Path
import subprocess

import pytest


ROOT = Path(__file__).resolve().parents[1]
PROGRAMS = ROOT / "tests" / "mylang"

# Each case is (stdin, expected stdout, expected exit status).
CASES = {
    "smoke.myl": [("", "", 14)],
    "sum.myl": [("2\n3\n", "5\n", 0), ("-4\n4\n", "0\n", 0)],
    "factorial.myl": [("0\n", "1\n", 0), ("5\n", "120\n", 0)],
}


@pytest.mark.parametrize("source", sorted(PROGRAMS.glob("*.myl")), ids=lambda path: path.name)
def test_native_program(source, tmp_path):
    assert source.name in CASES, f"Add expected results for {source.name} to CASES"
    executable = tmp_path / source.stem
    build = subprocess.run(
        [ROOT / "bin" / "compiler", source, executable],
        capture_output=True,
        text=True,
        timeout=15,
    )
    assert build.returncode == 0, build.stderr

    for stdin, stdout, status in CASES[source.name]:
        result = subprocess.run(
            [executable], input=stdin, capture_output=True, text=True, timeout=5
        )
        assert result.returncode == status, f"stdin={stdin!r}, stderr={result.stderr!r}"
        assert result.stdout == stdout, f"stdin={stdin!r}"
        assert result.stderr == "", f"stdin={stdin!r}"
