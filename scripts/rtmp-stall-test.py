#!/usr/bin/env python3
"""Disposable, bounded localhost TCP listener that never completes RTMP."""
import argparse
import socket
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--port", type=int, default=19355)
parser.add_argument("--hold", type=float, default=15.0)
args = parser.parse_args()
if not 1024 <= args.port <= 65535 or not 1 <= args.hold <= 30:
    parser.error("port must be 1024–65535 and hold must be 1–30 seconds")

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(("127.0.0.1", args.port))
    server.listen(1)
    server.settimeout(60)
    print(f"Listening on 127.0.0.1:{args.port} (one connection, 60-second accept limit)", flush=True)
    try:
        client, _ = server.accept()
    except TimeoutError:
        print("No connection received; test not executed.", flush=True)
        raise SystemExit(1)
    with client:
        print(f"Accepted; withholding RTMP handshake for {args.hold:g}s.", flush=True)
        # No payload is read, stored, or logged. This is not an RTMP server.
        time.sleep(args.hold)
    print("Connection closed.", flush=True)
