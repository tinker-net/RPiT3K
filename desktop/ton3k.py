#!/usr/bin/env python3
"""Desktop shell for the unmodified TON3K Base controller and web application."""
import argparse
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

class DesktopHandler(Handler):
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
    server = ThreadingHTTPServer(("127.0.0.1", port), DesktopHandler)
    server.controller = controller
    server.maintenance_condition = threading.Lock()
    server.maintenance = False
    server.requests_active = 0
    server.username = "ton3k"
    server.password = secrets.token_urlsafe(32)
    return server

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--device", default="default", help="ALSA PCM on Linux; inputIndex:outputIndex on Windows/macOS")
    parser.add_argument("--data", type=Path, default=Path(os.getenv("LOCALAPPDATA", str(Path.home()/"Library/Application Support" if sys.platform=="darwin" else Path.home()/".local/share")))/"ton3k-standalone")
    parser.add_argument("--port", type=int, default=18765)
    args = parser.parse_args()
    from PyQt6.QtCore import QUrl
    from PyQt6.QtGui import QDesktopServices
    from PyQt6.QtWidgets import QApplication, QMainWindow, QFileDialog, QMessageBox
    from PyQt6.QtWebEngineCore import QWebEngineProfile, QWebEnginePage, QWebEngineSettings
    from PyQt6.QtWebEngineWidgets import QWebEngineView
    app = QApplication(sys.argv[:1])
    app.setApplicationName("TON3K")
    args.data = args.data.expanduser().resolve()
    try:
        server = make_server(args.data, args.device, args.port)
    except (OSError, RuntimeError, ValueError) as e:
        QMessageBox.critical(None, "TON3K", str(e))
        return 1
    origin = QUrl(f"http://127.0.0.1:{server.server_port}/")
    def local(url):
        return (url.scheme() == "http" and url.host() == "127.0.0.1"
                and url.port() == server.server_port)
    class Page(QWebEnginePage):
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

    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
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
    window.setCentralWidget(view)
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
