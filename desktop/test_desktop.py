"""No audio device needed: test the actual packaged Base HTTP controller."""
import base64
import json
from pathlib import Path
import sys
import tempfile
import threading
import urllib.request
import urllib.error

root = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(root / "desktop"))
from ton3k import make_server

with tempfile.TemporaryDirectory() as td:
    server = make_server(Path(td)/"data", port=0)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    url = f"http://127.0.0.1:{server.server_port}"
    auth = "Basic " + base64.b64encode(f"{server.username}:{server.password}".encode()).decode()
    def request(path, body=None, authorized=True):
        headers = {"Authorization": auth} if authorized else {}
        if body is not None:
            headers.update({"Content-Type":"application/json", "X-TON3K-Request":"1"})
        req = urllib.request.Request(url+path, data=None if body is None else json.dumps(body).encode(), headers=headers)
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.read()
    try:
        try:
            request("/api/status", authorized=False)
            raise AssertionError("Unauthenticated request accepted")
        except urllib.error.HTTPError as e:
            assert e.code == 401, e.code
        assert request("/") == (root/"rpi/web.html").read_bytes()
        status = json.loads(request("/api/status"))
        assert status["running"] is False and status["active"] is None
        assert set(status["presets"]) == {"1","2","3","4"}
        assert status["settings"]["reference_dbu"] is None
        assert status["poweroff_enabled"] is False
        assert json.loads(request("/api/update/check"))["available"] is False
        assert json.loads(request("/api/version"))["edition"] == "Desktop Linux"
        print("Base UI equality, authenticated API, startup mute, presets and platform boundaries passed")
    finally:
        server.shutdown()
        server.server_close()
        with server.controller.lock:
            server.controller.stop()
        thread.join(timeout=3)
