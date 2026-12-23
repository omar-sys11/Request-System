"""Exercise TCP stream framing and broadcast ordering against a running relay."""

import json
import socket
import sys
import time


host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = int(sys.argv[2]) if len(sys.argv) > 2 else 12345


def connect():
    for attempt in range(30):
        try:
            return socket.create_connection((host, port), timeout=2)
        except OSError:
            if attempt == 29:
                raise
            time.sleep(0.2)


def frame(event):
    return json.dumps(event).encode() + b"\n"


with connect() as receiver, connect() as sender, receiver.makefile("rb") as stream:
    first = {"type": "new_request", "request_id": "test-1"}
    second = {"type": "accept_request", "request_id": "test-1"}
    third = {"type": "close_request", "request_id": "test-1"}
    payload = frame(first)
    sender.sendall(payload[:8])
    sender.sendall(payload[8:] + frame(second) + frame(third))
    assert [json.loads(stream.readline()) for _ in range(3)] == [first, second, third]

print("TCP relay smoke test passed")
