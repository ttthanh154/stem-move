"""Build and run a local MJPEG stream test with Python 3 and a C++20 compiler."""
from base64 import b64decode
from pathlib import Path
from socketserver import BaseRequestHandler, ThreadingTCPServer
import subprocess
import tempfile
import threading
import time

# 32x16, red on the left and blue on the right. Include SOI and EOI markers
# inside an APP1 segment, as can happen with embedded EXIF thumbnails.
jpeg = b64decode(
    '/9j/4AAQSkZJRgABAgAAAQABAAD//gAQTGF2YzYxLjE5LjEwMQD/2wBDAAgEBAQEBAUFBQUF'
    'BQYGBgYGBgYGBgYGBgYHBwcICAgHBwcGBgcHCAgICAkJCQgICAgJCQoKCgwMCwsODg4RERT/'
    'xABaAAEBAAAAAAAAAAAAAAAAAAAABgEBAAMBAQAAAAAAAAAAAAAAAAIDCAYHEAEAAAAAAAAAA'
    'AAAAAAAAAAAEQABAwUBAQAAAAAAAAAAAAAAAwQ0dHOzAbICEf/AABEIABAAIAMBEgACEgADEgD/'
    '2gAMAwEAAhEDEQA/AIscoD38ASQlNKlvl8hCU0qW+XyVu4q9pTnYdxV7SnOyQGpGcNvZS40G'
    'cNvZS40ZxWkuahfJ6C0lzUL5PQFgIj4f/9k=')
jpeg = jpeg[:2] + bytes.fromhex('ffe10006ffd8ffd9') + jpeg[2:]
header = b'HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\n'
part = b'--frame\r\nContent-Type: image/jpeg\r\n\r\n' + jpeg + b'\r\n'


class Mock(BaseRequestHandler):
    def handle(self):
        start = self.request.makefile('rb').readline()
        path = start.split()[1]
        send = self.request.sendall
        if path == b'/stall':
            time.sleep(1)
        elif path == b'/redirect':
            send(b'HTTP/1.1 302 Found\r\nLocation: /plain\r\n\r\n' + part)
        elif path == b'/html':
            send(b'HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n' + part)
        elif path == b'/bad-chunk':
            send(header + b'Transfer-Encoding: chunked\r\n\r\nxyz\r\n' + part)
        elif path == b'/oversize':
            send(header + b'\r\n' + part.replace(bytes.fromhex('00100020'), bytes.fromhex('70007000')))
        elif path == b'/headers':
            send(header + b'X-Large: ' + b'a' * 16384 + b'\r\n\r\n' + part)
        elif path == b'/plain':
            send(header + b'\r\n' + part)
            time.sleep(.16)
            send(part)
        elif path == b'/chunked':
            send(header + b'Transfer-Encoding: Chunked\r\n\r\n')
            for _ in range(2):
                # Each payload byte is a separate chunk.
                send(b''.join(b'1;x=y\r\n' + bytes([b]) + b'\r\n' for b in part))
                time.sleep(.16)
            send(b'0\r\n\r\n')


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as work, ThreadingTCPServer(('127.0.0.1', 0), Mock) as server:
        server.daemon_threads = True
        threading.Thread(target=server.serve_forever, daemon=True).start()
        exe = str(Path(work) / 'test-phone')
        subprocess.run(['g++', '-std=c++20', '-O2', '-pthread', '-Isrc', '-Ivendor', 'tests/phone.cpp',
                        'src/phone.cpp', '-o', exe], cwd=root, check=True)
        subprocess.run([exe, f'http://127.0.0.1:{server.server_address[1]}'], check=True, timeout=25)
        server.shutdown()
