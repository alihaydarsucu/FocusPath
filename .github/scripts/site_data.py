"""Writes website/data.json: the latest complete release, its download links and the
contributors, so the site shows them without each visitor calling the GitHub
API. Run by .github/workflows/pages.yml on every deploy.

    GITHUB_TOKEN=... python3 .github/scripts/site_data.py owner/repo website/data.json
"""
import json
import os
import re
import sys
import urllib.request

repo, out = sys.argv[1], sys.argv[2]


def get(path):
    req = urllib.request.Request("https://api.github.com/" + path, headers={
        "Accept": "application/vnd.github+json",
        "Authorization": "Bearer " + os.environ["GITHUB_TOKEN"],
    })
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.load(r)


# One file per download on the website. The package workflows upload separately,
# so a release that lacks any of these is still being built (or a build failed).
REQUIRED = [r"x86_64\.AppImage$", r"_amd64\.deb$", r"x86_64\.tar\.gz$",
            r"windows-x64-setup\.exe$", r"windows-x64\.zip$", r"macos\.dmg$"]


def complete(r):
    return not (r["draft"] or r["prerelease"]) and all(
        any(re.search(p, a["name"]) for a in r["assets"]) for p in REQUIRED)


release = next((r for r in get(f"repos/{repo}/releases") if complete(r)), None)
assert release, "no release has files for every platform"
people = []
for c in get(f"repos/{repo}/contributors?per_page=100"):
    if c["type"] != "User" or c["login"].endswith("[bot]"):
        continue
    user = get(f"users/{c['login']}")
    people.append({"login": c["login"], "name": user.get("name") or c["login"], "url": c["html_url"]})

data = {
    "version": release["tag_name"],
    "release_url": release["html_url"],
    "assets": {a["name"]: a["browser_download_url"] for a in release["assets"]},
    "contributors": people,
}
assert data["version"] and people, data
with open(out, "w", encoding="utf-8") as f:
    json.dump(data, f, ensure_ascii=False, indent=1)
print(f"{out}: {data['version']}, {len(data['assets'])} files, {len(people)} contributors")
