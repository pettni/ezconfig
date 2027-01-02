"""Refresh a single test dependency, keeping its version and source metadata together."""

import json
import os
import re
import subprocess
import sys
from pathlib import Path


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def release(repo):
    return json.loads(output("gh", "api", f"repos/{repo}/releases/latest"))


def replace(pattern, value):
    global text
    if not revisions:
        match = re.search(pattern, text, flags=re.MULTILINE)
        if match:
            revisions.extend([match[0], value])
    text, count = re.subn(pattern, lambda _: value, text, flags=re.MULTILINE)
    if count != 1:
        raise ValueError(f"Expected one match for {pattern}, found {count}")


def version(tag):
    if not re.fullmatch(r"\d+\.\d+\.\d+", tag):
        raise ValueError(f"Unexpected release version: {tag}")
    return tag


revisions = []
name = sys.argv[1]
path = Path("cmake/CPM.cmake" if name == "CPM" else "tests/Dependencies.cmake")
text = path.read_text()
semver = r"\d+\.\d+\.\d+"

if name == "smooth":
    sha = output("gh", "api", "repos/pettni/smooth/commits/master", "--jq", ".sha")
    if not re.fullmatch("[0-9a-f]{40}", sha):
        raise ValueError("Invalid smooth revision")
    replace(r"(?<=GIT_REPOSITORY https://github\.com/pettni/smooth\.git\n  GIT_TAG )[0-9a-f]{40}$", sha)
elif name == "CPM":
    info = release("cpm-cmake/CPM.cmake")
    v = version(info["tag_name"].removeprefix("v"))
    asset, = [a for a in info["assets"] if a["name"] == "CPM.cmake"]
    digest = asset["digest"]
    if not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
        raise ValueError("Missing CPM release checksum")
    replace(r"(?<=set\(CPM_DOWNLOAD_VERSION )" + semver, v)
    replace(r'(?<=set\(CPM_HASH_SUM ")[0-9a-f]{64}', digest.split(":")[1])
elif name in ("Eigen", "Hana"):
    # Eigen 3 and Boost's Hana tags have independent release series.
    eigen = name == "Eigen"
    repo = "https://gitlab.com/libeigen/eigen.git" if eigen else "https://github.com/boostorg/hana.git"
    prefix = "" if eigen else "boost-"
    tags = output("git", "ls-remote", "--tags", "--refs", repo)
    versions = re.findall(r"refs/tags/" + prefix + r"(3\.\d+\.\d+|1\.\d+\.\d+)$", tags, re.M)
    major = "3." if eigen else "1."
    v = max((v for v in versions if v.startswith(major)), key=lambda v: tuple(map(int, v.split("."))))
    replace(rf"(?<=NAME {name}\n    VERSION )" + semver, v)
    if eigen:
        replace(r"(?<=/-/archive/)" + semver + "/eigen-" + semver, f"{v}/eigen-{v}")
    else:
        replace(r"(?<=GIT_TAG boost-)" + semver, v)
elif name == "magic_enum":
    tag = release("Neargye/magic_enum")["tag_name"]
    v = version(tag.removeprefix("v"))
    replace(r"(?<=NAME magic_enum\n  VERSION v)" + semver, v)
    replace(r"(?<=GIT_TAG v)" + semver, v)
else:
    repo = {"Catch2": "catchorg/Catch2", "json": "nlohmann/json", "yaml-cpp": "jbeder/yaml-cpp"}[name]
    tag = release(repo)["tag_name"]
    v = version(tag.removeprefix("yaml-cpp-").removeprefix("v"))
    spec = f"#{tag}@{v}" if name == "yaml-cpp" else f"@{v}"
    replace(r'(?<=gh:' + re.escape(repo) + r')[^"]+', spec)

path.write_text(text)

# The first substitution is the upstream version, before any derived metadata.
if "GITHUB_OUTPUT" in os.environ:
    upstream = {
        "smooth": "pettni/smooth",
        "CPM": "cpm-cmake/CPM.cmake",
        "Hana": "boostorg/hana",
        "magic_enum": "Neargye/magic_enum",
        "json": "nlohmann/json",
        "yaml-cpp": "jbeder/yaml-cpp",
        "Catch2": "catchorg/Catch2",
    }
    prefix = {"smooth": "", "Eigen": "", "Hana": "boost-", "yaml-cpp": "yaml-cpp-"}.get(name, "v")
    old, new = (prefix + ref.split("@")[-1] for ref in revisions)
    url = "https://gitlab.com/libeigen/eigen/-" if name == "Eigen" else f"https://github.com/{upstream[name]}"
    with open(os.environ["GITHUB_OUTPUT"], "a") as out:
        print(f"comparison=[{old} → {new}]({url}/compare/{old}...{new})", file=out)
