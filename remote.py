# Run in Termux:  python remote.py <DS_IP>
# Then open http://localhost:8080 in your phone browser.
import io, socket, struct, sys, time
from http.server import BaseHTTPRequestHandler, HTTPServer
from PIL import Image, ImageOps

DS_IP = sys.argv[1]
PORT = 4444
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

PAGE = b"""<!doctype html><meta name=viewport content="width=device-width,initial-scale=1">
<body style="font-family:sans-serif;text-align:center;padding:20px">
<h2>DS Remote</h2>
<input id=c type=color value="#ff0000" style="width:100%;height:120px">
<button style="width:100%;padding:20px;margin:10px 0" onclick="sendColor()">Show color</button>
<input id=f type=file accept="image/*" style="width:100%">
<button style="width:100%;padding:20px;margin:10px 0" onclick="sendImg()">Show image</button>
<p id=s></p>
<script>
const s=document.getElementById('s');
async function sendColor(){
  const v=document.getElementById('c').value;
  await fetch('/color',{method:'POST',body:v}); s.textContent='color sent';
}
async function sendImg(){
  const f=document.getElementById('f').files[0]; if(!f) return;
  s.textContent='sending...';
  await fetch('/image',{method:'POST',body:f}); s.textContent='image sent';
}
</script>"""

def send_color(hexstr):
    h = hexstr.lstrip('#')
    r, g, b = int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)
    for _ in range(3):  # UDP can drop, repeat
        sock.sendto(b'C' + bytes([r, g, b]), (DS_IP, PORT))
        time.sleep(0.01)

def send_image(data):
    img = Image.open(io.BytesIO(data)).convert('RGB')
    img = ImageOps.fit(img, (256, 192))
    px = img.load()
    for row in range(192):
        out = bytearray()
        for x in range(256):
            r, g, b = px[x, row]
            out += struct.pack('<H', (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | 0x8000)
        sock.sendto(b'P' + bytes([row]) + bytes(out), (DS_IP, PORT))
        time.sleep(0.004)

class H(BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200); self.send_header('Content-Type', 'text/html'); self.end_headers()
        self.wfile.write(PAGE)
    def do_POST(self):
        body = self.rfile.read(int(self.headers['Content-Length']))
        if self.path == '/color': send_color(body.decode())
        elif self.path == '/image': send_image(body)
        self.send_response(200); self.end_headers(); self.wfile.write(b'ok')

HTTPServer(('0.0.0.0', 8080), H).serve_forever()
