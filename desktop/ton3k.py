#!/usr/bin/env python3
"""Desktop shell for the unmodified TON3K Base controller and web application."""
import argparse
import base64
import logging
from logging.handlers import RotatingFileHandler
import urllib.request
import urllib.error
import json
import os
from pathlib import Path
import secrets
import sys
import threading
from types import SimpleNamespace

ROOT = Path(getattr(sys, "_MEIPASS", Path(__file__).resolve().parent.parent))
os.environ["PATH"] = str(ROOT / "bin") + os.pathsep + os.environ.get("PATH", "")
sys.path.insert(0, str(ROOT / "rpi"))
import server as base_server
base_server.ROOT = ROOT
from server import Controller, Handler, ThreadingHTTPServer
from urllib.parse import urlsplit

def setup_logging(data):
    data.mkdir(parents=True, exist_ok=True)
    path = data / "desktop.log"
    handler = RotatingFileHandler(path, maxBytes=2_000_000, backupCount=2, encoding="utf-8")
    logging.basicConfig(level=logging.INFO, handlers=[handler], force=True)
    # Windowed PyInstaller on Windows has no stderr by default.
    if sys.stderr is None or sys.stdout is None:
        stream = open(data / "desktop-console.log", "a", encoding="utf-8", buffering=1)
        if sys.stderr is None: sys.stderr = stream
        if sys.stdout is None: sys.stdout = stream
    return path

class DesktopHTTPServer(ThreadingHTTPServer):
    def handle_error(self, request, client_address):
        logging.exception("HTTP request failed from %s", client_address)

class DesktopHandler(Handler):
    def log_message(self, fmt, *args):
        logging.info("HTTP %s - %s", self.client_address[0], fmt % args)

    def handle_get(self):
        path = urlsplit(self.path).path
        if path in ('/api/update/check', '/api/update/status'):
            if self.authorized():
                self.send(200, dict(available=False, phase='idle', message='Install desktop updates using your package manager or a new desktop release.'))
            return
        super().handle_get()

    def handle_post(self):
        if urlsplit(self.path).path in ('/api/update/install', '/api/poweroff', '/api/reboot'):
            if self.authorized():
                self.send(403, dict(error='System service operations are not available in the desktop application.'))
            return
        super().handle_post()

def make_server(data, device="default", port=18765):
    # System power and package updates are not desktop privileges.
    os.environ.pop("RPIT3K_ENABLE_POWEROFF", None)
    args = SimpleNamespace(data=str(data), device=device, disable_cloud=False)
    controller = Controller(args)
    if not controller.settingsfile.exists():
        controller.settings.update(reference_dbu=None, buffer=256, periods=3)
    server = DesktopHTTPServer(("127.0.0.1", port), DesktopHandler)
    server.controller = controller
    server.maintenance_condition = threading.Lock()
    server.maintenance = False
    server.requests_active = 0
    server.username = "ton3k"
    server.password = secrets.token_urlsafe(32)
    return server

def check_server(server):
    origin = f"http://127.0.0.1:{server.server_port}"
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    auth = "Basic " + base64.b64encode(f"{server.username}:{server.password}".encode()).decode()
    try:
        opener.open(origin + "/", timeout=10)
    except urllib.error.HTTPError as e:
        if e.code != 401: raise
        e.close()
    else:
        raise RuntimeError("Local server accepted an unauthenticated request")
    def get(path):
        req = urllib.request.Request(origin + path, headers={"Authorization": auth})
        with opener.open(req, timeout=10) as response:
            return response.read()
    if get("/") != (ROOT / "rpi/web.html").read_bytes():
        raise RuntimeError("Local UI content mismatch")
    status = json.loads(get("/api/status"))
    if status.get("running") is not False:
        raise RuntimeError("Audio must start disabled")
    logging.info("Local HTTP and startup status verified")
    return origin

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--device", default="default", help="ALSA PCM on Linux; inputIndex:outputIndex on Windows/macOS")
    parser.add_argument("--data", type=Path, default=Path(os.getenv("LOCALAPPDATA", str(Path.home()/"Library/Application Support" if sys.platform=="darwin" else Path.home()/".local/share")))/"ton3k-standalone")
    parser.add_argument("--port", type=int, default=0)
    parser.add_argument("--smoke-test", action="store_true")
    parser.add_argument("--software-rendering", action="store_true", help="Diagnostic: disable Chromium GPU compositing")
    parser.add_argument("--gpu-backend", choices=("default", "d3d11", "d3d9", "gl"), default="default", help="Diagnostic: select Chromium ANGLE backend")
    args = parser.parse_args()
    if sys.platform == "win32" and args.gpu_backend != "default" and not args.software_rendering:
        os.environ["QTWEBENGINE_CHROMIUM_FLAGS"] = (os.environ.get("QTWEBENGINE_CHROMIUM_FLAGS", "") + " --use-angle=" + args.gpu_backend).strip()
    if args.software_rendering:
        os.environ["QTWEBENGINE_CHROMIUM_FLAGS"] = (os.environ.get("QTWEBENGINE_CHROMIUM_FLAGS", "") + " --disable-gpu").strip()
    from PyQt6.QtCore import QUrl, QTimer
    from PyQt6.QtGui import QDesktopServices
    from PyQt6.QtWidgets import QApplication, QMainWindow, QFileDialog, QMessageBox
    from PyQt6.QtWebEngineCore import QWebEngineProfile, QWebEnginePage, QWebEngineSettings
    from PyQt6.QtWebEngineWidgets import QWebEngineView
    app = QApplication(sys.argv[:1])
    app.setApplicationName("TON3K")
    args.data = args.data.expanduser().resolve()
    log_path = setup_logging(args.data)
    logging.info("Desktop startup: %s; software rendering=%s; GPU backend=%s", sys.platform, args.software_rendering, args.gpu_backend)
    try:
        server = make_server(args.data, args.device, args.port)
    except Exception as e:
        logging.exception("Server initialization failed")
        if not args.smoke_test: QMessageBox.critical(None, "TON3K", f"{e}\nLog: {log_path}")
        return 1
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        origin = QUrl(check_server(server) + "/")
    except Exception as e:
        logging.exception("Local server readiness failed")
        server.shutdown()
        server.server_close()
        with server.controller.lock:
            server.controller.stop()
        if not args.smoke_test: QMessageBox.critical(None, "TON3K", f"{e}\nLog: {log_path}")
        return 1
    def local(url):
        return (url.scheme() == "http" and url.host() == "127.0.0.1"
                and url.port() == server.server_port)
    class Page(QWebEnginePage):
        def javaScriptConsoleMessage(self, level, message, line, source):
            if level != QWebEnginePage.JavaScriptConsoleMessageLevel.InfoMessageLevel:
                logging.warning("Web UI %s line %s: %s", level.name, line, message)

        def chooseFiles(self, mode, oldFiles, acceptedMimeTypes):
            if not local(self.url()):
                return []
            start = getattr(self, "_last_directory", str(Path.home()))
            modes = QWebEnginePage.FileSelectionMode
            if mode == modes.FileSelectUploadFolder:
                folder = QFileDialog.getExistingDirectory(window, "Choose folder", start)
                if folder:
                    self._last_directory = folder
                    return [folder]
                return []
            # Let the OS provide local drives, network shares and standard navigation.
            filters = "All files (*)"
            patterns = [x for x in acceptedMimeTypes if x.startswith(".") and "/" not in x]
            if patterns:
                filters = "Supported files (" + " ".join("*" + x for x in patterns) + ");;All files (*)"
            if mode == modes.FileSelectOpenMultiple:
                files, _ = QFileDialog.getOpenFileNames(window, "Choose files", start, filters)
            else:
                file, _ = QFileDialog.getOpenFileName(window, "Choose file", start, filters)
                files = [file] if file else []
            if files:
                self._last_directory = str(Path(files[0]).parent)
            return files

        def acceptNavigationRequest(self, url, kind, is_main):
            if local(url) or url.scheme() in ("about", "blob", "data"):
                return True
            if is_main and url.scheme() in ("https", "http"):
                QDesktopServices.openUrl(url)
            return False
        def createWindow(self, kind):
            # Route popup navigation outside the privileged local page.
            popup = Page(profile, self)
            popups.append(popup)
            return popup

    window = QMainWindow()
    window.setWindowTitle("TON3K")
    window.resize(1280, 820)
    profile = QWebEngineProfile("TON3K", window)
    profile.setPersistentStoragePath(str(args.data.with_name(args.data.name + "-browser")))
    profile.setCachePath(str(args.data.with_name(args.data.name + "-cache")))
    popups = []
    page = Page(profile, window)
    def authenticate(url, auth):
        if local(url):
            auth.setUser(server.username)
            auth.setPassword(server.password)
    page.authenticationRequired.connect(authenticate)
    page.settings().setAttribute(QWebEngineSettings.WebAttribute.JavascriptCanOpenWindows, True)
    def download(item):
        suggested = Path(item.suggestedFileName()).name or "ton3k-download"
        target, _ = QFileDialog.getSaveFileName(window, "Save file", str(Path.home()/suggested))
        if not target:
            item.cancel()
            return
        p = Path(target)
        item.setDownloadDirectory(str(p.parent))
        item.setDownloadFileName(p.name)
        item.accept()
    profile.downloadRequested.connect(download)
    view = QWebEngineView(window)
    view.setPage(page)
    page.renderProcessTerminated.connect(lambda status, code: logging.error("Web renderer terminated: %s (%s)", status.name, code))
    window.setCentralWidget(view)
    def loaded(ok):
        if not ok:
            logging.error("WebEngine failed to load local UI")
            if args.smoke_test:
                app.exit(1)
            else:
                QMessageBox.critical(window, "TON3K", f"Local UI failed to load.\nLog: {log_path}")
            return
        if args.smoke_test:
            page.runJavaScript("document.body && document.body.innerText.length > 0 && location.hostname === '127.0.0.1'", lambda result: app.exit(0 if result else 1))
    view.loadFinished.connect(loaded)
    if args.smoke_test:
        QTimer.singleShot(30000, lambda: app.exit(1))
    view.load(origin)
    window.show()
    try:
        return app.exec()
    finally:
        server.shutdown()
        server.server_close()
        with server.controller.lock:
            server.controller.stop()
        thread.join(timeout=3)

if __name__ == "__main__":
    raise SystemExit(main())
