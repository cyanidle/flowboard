#!/usr/bin/env python3
"""End-to-end check of flowboard sync: server <-> client pull/push round trip."""

import json
import os
import socket
import subprocess
import sys
import tempfile
import time
import urllib.request

TOKEN = "test-token"


def free_port():
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def request(url, data=None):
    body = None if data is None else json.dumps(data).encode()
    req = urllib.request.Request(url, data=body, headers={
        "X-Flow-Token": TOKEN,
        "Content-Type": "application/json",
    })
    with urllib.request.urlopen(req, timeout=10) as response:
        return json.loads(response.read())


def run(binary, *args):
    result = subprocess.run([binary, *args], capture_output=True, text=True, timeout=60)
    if result.returncode != 0:
        raise AssertionError(f"{args} failed: {result.stdout}{result.stderr}")
    return result.stdout


def main():
    binary = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "build/flowboard")
    workdir = tempfile.mkdtemp(prefix="flowboard-sync-")
    server_db = os.path.join(workdir, "server.db")
    client_db = os.path.join(workdir, "client.db")
    port = free_port()
    base = f"http://127.0.0.1:{port}"

    server = subprocess.Popen(
        [binary, "--serve", "--db", server_db, "--port", str(port), "--token", TOKEN],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        for _ in range(50):
            try:
                request(base + "/api/health")
                break
            except OSError:
                time.sleep(0.1)
        else:
            raise AssertionError("server did not start")

        request(base + "/api/changes", {
            "zones": [{"id": "z1", "title": "Сейчас", "x": 0, "y": 0, "w": 300, "h": 400,
                       "color": "#4c8dff", "sort": 0, "updated_at": 1000}],
            "cards": [{"id": "c1", "zone_id": "z1", "title": "с сервера", "sort": 0,
                       "created_at": 1000, "updated_at": 1000}],
        })

        run(binary, "--db", client_db, "--sync", "--server", base, "--token", TOKEN)
        board = json.loads(run(binary, "--db", client_db, "--dump"))
        titles = [card["title"] for card in board["cards"]]
        assert "с сервера" in titles, f"pull failed: {titles}"

        run(binary, "--db", client_db, "--add-card", "локальная", "--zone-id", "z1")
        run(binary, "--db", client_db, "--sync", "--server", base, "--token", TOKEN)
        changes = request(base + "/api/changes?since=0")
        server_titles = [card["title"] for card in changes["cards"]]
        assert "локальная" in server_titles, f"push failed: {server_titles}"

        stale = request(base + "/api/changes", {
            "cards": [{"id": "c1", "zone_id": "z1", "title": "древняя", "sort": 0,
                       "created_at": 1000, "updated_at": 1}],
        })
        assert stale["cards"][0]["title"] == "с сервера", "last-write-wins broken"

        print("sync round trip: ok")
        return 0
    finally:
        server.terminate()
        server.wait(timeout=10)


if __name__ == "__main__":
    sys.exit(main())
