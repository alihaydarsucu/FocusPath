"""Writes website/data.json: the latest release, its download links and the
contributors, so the site shows them without each visitor calling the GitHub
API. Run by .github/workflows/pages.yml on every deploy.

    GITHUB_TOKEN=... python3 .github/scripts/site_data.py owner/repo website/data.json
"""
import json
import os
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


release = get(f"repos/{repo}/releases/latest")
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
