"""Minimal IPP printer: stores the document of each Print-Job in a file."""
import http.server
import struct
import sys


class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        request_id = body[4:8]
        pos = 8
        while body[pos] != 0x03:            # skip to end-of-attributes
            if body[pos] < 0x10:            # group delimiter
                pos += 1
                continue
            name_len = struct.unpack_from(">H", body, pos + 1)[0]
            pos += 3 + name_len
            pos += 2 + struct.unpack_from(">H", body, pos)[0]
        with open(sys.argv[2], "wb") as out:
            out.write(body[pos + 1:])
        answer = b"\x01\x01\x00\x00" + request_id + b"\x03"
        self.send_response(200)
        self.send_header("Content-Type", "application/ipp")
        self.send_header("Content-Length", str(len(answer)))
        self.end_headers()
        self.wfile.write(answer)

    def log_message(self, *args):
        pass


http.server.HTTPServer(("127.0.0.1", int(sys.argv[1])), Handler).serve_forever()
