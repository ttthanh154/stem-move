"""Run the Xe đua “Thông thái” self-test against a private, looping MJPEG feed."""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import threading
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    parser.add_argument("single_person_jpg", type=Path)
    args = parser.parse_args()
    frame = args.single_person_jpg.read_bytes()
    if not frame.startswith(b"\xff\xd8"):
        parser.error("Expected a JPEG photograph of one person.")

    stop = threading.Event()
    header = (b"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: "
              + str(len(frame)).encode("ascii") + b"\r\n\r\n")

    class Stream(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path != "/video":
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            try:
                while not stop.is_set():
                    start = time.monotonic()
                    self.wfile.write(header)
                    self.wfile.write(frame)
                    self.wfile.write(b"\r\n")
                    self.wfile.flush()
                    stop.wait(max(0, start + 1 / 15 - time.monotonic()))
            except ConnectionError:
                pass  # The camera was closed by the test.

    with ThreadingHTTPServer(("127.0.0.1", 0), Stream) as server:
        url = f"http://127.0.0.1:{server.server_port}/video"
        env = dict(os.environ, STEM_STREAM_TEST=url,
                   SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        thread = threading.Thread(target=server.serve_forever, args=(0.05,), daemon=True)
        thread.start()
        try:
            return subprocess.run([str(args.exe.resolve()), "--self-test"], env=env).returncode
        finally:
            stop.set()
            server.shutdown()
            thread.join()


if __name__ == "__main__":
    raise SystemExit(main())
