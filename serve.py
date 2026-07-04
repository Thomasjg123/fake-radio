#!/usr/bin/env python3
import http.server
import socketserver
import os

PORT = 8000
DIR = os.path.dirname(os.path.abspath(__file__))

class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=DIR, **kwargs)

with socketserver.TCPServer(("", PORT), Handler) as httpd:
    print(f"Radio Sim serving at http://localhost:{PORT}/radio-web/")
    print("Press Ctrl+C to stop")
    httpd.serve_forever()
