#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Serve a folder with caching off (so the browser always gets the latest build):
    python3 tools/serve.py DIR PORT [PATH_TO_OPEN]     then open http://localhost:PORT/PATH_TO_OPEN. Stop with Ctrl+C."""
import functools, http.server, os, sys

d = os.path.abspath(sys.argv[1])
port = int(sys.argv[2])
path = sys.argv[3] if len(sys.argv) > 3 else ""


class NoCache(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store, max-age=0")
        super().end_headers()

    def do_GET(self):
        if self.path == "/favicon.ico":
            self.send_response(204)
            self.end_headers()
            return
        super().do_GET()


print(f"serving {d} (no caching): open  http://localhost:{port}/{path}", flush=True)
http.server.ThreadingHTTPServer(("0.0.0.0", port), functools.partial(NoCache, directory=d)).serve_forever()
