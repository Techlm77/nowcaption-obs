#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""A local http server for the download tests (test-download.sh), on 127.0.0.1 only:
    /<file>            the file from DIR
    /redirect/<file>   a redirect to the plain http address of the file (must be refused: https only)
    /short/<file>      the first half of the file, then the connection closes
    /corrupt/<file>    the file with one byte changed
    /missing/<file>    404
Prints the port it listens on, then serves until killed.

    python3 -I http_test_server.py DIR
"""
import http.server
import os
import sys

ROOT = sys.argv[1]


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        parts = self.path.strip('/').split('/')
        kind, name = (parts[0], parts[-1]) if len(parts) > 1 else ('', parts[0])
        path = os.path.join(ROOT, os.path.basename(name))
        if kind == 'missing' or not os.path.isfile(path):
            self.send_error(404)
            return
        if kind == 'redirect':
            self.send_response(302)
            self.send_header('Location', f'http://127.0.0.1:{self.server.server_port}/{name}')
            self.end_headers()
            return
        size = os.path.getsize(path)
        self.send_response(200)
        self.send_header('Content-Length', str(size))
        self.end_headers()
        with open(path, 'rb') as f:
            if kind == 'short':
                self.wfile.write(f.read(size // 2))
                return
            first = True
            while chunk := f.read(1 << 20):
                if kind == 'corrupt' and first:
                    chunk = bytes([chunk[0] ^ 1]) + chunk[1:]
                first = False
                self.wfile.write(chunk)


server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
print(server.server_port, flush=True)
server.serve_forever()
