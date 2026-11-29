#!/usr/bin/env python3
"""Ein Durchgang des HelMiner-Archivdienstes. Aufruf per systemd-Timer."""
import json
import os
import re
import sqlite3
import subprocess
import sys
from pathlib import Path
from urllib.request import Request, urlopen

TARGETS = {1: "SFTP", 2: "FTP", 3: "DRIVE"}


def collect(db, snapshot):
    device = snapshot["device"].replace(":", "").lower()
    boot = snapshot["boot"]
    if not re.fullmatch(r"[0-9a-f]{12}", device) or not re.fullmatch(r"[0-9a-f]{16}", boot):
        raise ValueError("Ungültige Gerätekennung")
    events = snapshot["events"]
    if len(events) > 32:
        raise ValueError("Ungültiger Ereignispuffer")
    with db:
        row = db.execute("SELECT boot, last FROM cursor WHERE device=?", (device,)).fetchone()
        last = row[1] if row and row[0] == boot else 0
        groups = {}
        for event in events:
            seq = event["id"]
            if seq <= last:
                continue
            if seq != last + 1:
                print(f"Audit-Lücke auf {device}: IDs {last+1} bis {seq-1}", file=sys.stderr)
            last = seq
            dest = event["dest"]
            if dest in TARGETS:
                groups.setdefault(dest, []).append(dict(event, device=device, boot=boot))
        for dest, group in groups.items():
            name = f"{device}-{boot}-{group[0]['id']:010d}-{group[-1]['id']:010d}.jsonl"
            body = ''.join(json.dumps(e, ensure_ascii=False) + '\n' for e in group)
            db.execute("INSERT OR IGNORE INTO queue VALUES(?,?,?)", (name, dest, body))
        db.execute("INSERT OR REPLACE INTO cursor VALUES(?,?,?)", (device, boot, last))


def deliver(db):
    failed = False
    for dest, key in TARGETS.items():
        batches = db.execute("SELECT name,body FROM queue WHERE dest=? ORDER BY rowid LIMIT 32", (dest,)).fetchall()
        remote = os.environ.get("ARCHIV_" + key, "").strip().rstrip("/")
        if batches and (not remote or remote.startswith("-") or ":" not in remote):
            print(f"ARCHIV_{key} fehlt oder ist ungültig. Daten bleiben in der Warteschlange.", file=sys.stderr)
            failed = True
            continue
        for name, body in batches:
            try:
                destination = remote + "/" + name
                subprocess.run(["rclone", "rcat", destination], input=body.encode(),
                               check=True, timeout=45, stdout=subprocess.DEVNULL)
            except (OSError, subprocess.SubprocessError):
                print(f"Upload zu {key} fehlgeschlagen. Wiederholung beim nächsten Lauf.", file=sys.stderr)
                failed = True
                break
            with db:
                db.execute("DELETE FROM queue WHERE name=?", (name,))
    return not failed


def main():
    directory = Path(os.environ.get("STATE_DIRECTORY", str(Path.home() / ".local/state/helminer")))
    directory.mkdir(mode=0o700, parents=True, exist_ok=True)
    with sqlite3.connect(directory / "archiv.sqlite") as db:
        db.execute("CREATE TABLE IF NOT EXISTS cursor(device TEXT PRIMARY KEY,boot TEXT,last INTEGER)")
        db.execute("CREATE TABLE IF NOT EXISTS queue(name TEXT PRIMARY KEY,dest INTEGER,body TEXT)")
        ok = True
        try:
            url = os.environ["MINER_URL"].rstrip("/") + "/api/audit"
            with urlopen(Request(url, headers={"Accept": "application/json"}), timeout=5) as r:
                data = r.read(32769)
            if len(data) > 32768:
                raise ValueError("Antwort zu groß")
            collect(db, json.loads(data))
        except (ValueError, KeyError, TypeError, OSError) as e:
            print("Miner nicht lesbar:", type(e).__name__, file=sys.stderr)
            ok = False
        return 0 if deliver(db) and ok else 1


if __name__ == "__main__":
    os.umask(0o077)
    sys.exit(main())
