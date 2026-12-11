"""Run the touchscreen demo on desktop or Raspberry Pi."""
import argparse
import os
from pathlib import Path
import sys

from .model import demo_profile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--fullscreen", action="store_true")
    parser.add_argument("--smoke-test", action="store_true")
    parser.add_argument("--screenshot", type=Path, help="Save an offscreen preview and exit")
    args = parser.parse_args()
    if args.smoke_test or args.screenshot:
        os.environ["QT_QPA_PLATFORM"] = "offscreen"
        os.environ["QT_QUICK_BACKEND"] = "software"
    from PySide6.QtCore import QObject, Property, Slot, QTimer, QUrl
    from PySide6.QtGui import QFontDatabase, QGuiApplication
    from PySide6.QtQml import QQmlApplicationEngine
    from PySide6.QtQuick import QQuickWindow

    app = QGuiApplication([sys.argv[0]])
    if sys.platform == "win32":
        font_path = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts" / "segoeui.ttf"
        if font_path.exists():
            QFontDatabase.addApplicationFont(str(font_path))
    QQuickWindow.setTextRenderType(QQuickWindow.TextRenderType.QtTextRendering)
    class DemoDashboard(QObject):
        """Legacy preview host; production application state lives in C++."""
        @Property("QVariantMap", constant=True)
        def profile(self):
            return demo_profile()

        @Property(str, constant=True)
        def status(self):
            return "Legacy Python preview · simulated data · use the C++ app for PSN"

        @Property(bool, constant=True)
        def busy(self):
            return False

        @Property(bool, constant=True)
        def live(self):
            return False

        @Property(bool, constant=True)
        def demo(self):
            return True

        @Property(bool, constant=True)
        def native(self):
            return False

        @Property(str, constant=True)
        def lastUpdated(self):
            return ""

        @Property("QVariantMap", constant=True)
        def notification(self):
            return {}

        @Property(bool, constant=True)
        def notificationVisible(self):
            return False

        @Slot(str)
        def connectPsn(self, _token):
            pass

        @Slot()
        def disconnectPsn(self):
            pass

        @Slot()
        def openLoginHelp(self):
            pass

    dashboard = DemoDashboard()
    engine = QQmlApplicationEngine()
    engine.rootContext().setContextProperty("dashboard", dashboard)
    engine.load(QUrl.fromLocalFile(str(Path(__file__).parent / "qml" / "Main.qml")))
    if not engine.rootObjects():
        return 1
    window = engine.rootObjects()[0]
    if args.fullscreen:
        window.showFullScreen()
    if args.smoke_test:
        QTimer.singleShot(500, app.quit)
    if args.screenshot:
        def capture():
            try:
                args.screenshot.parent.mkdir(parents=True, exist_ok=True)
                success = window.grabWindow().save(str(args.screenshot))
            except Exception:
                app.exit(1)
                return
            app.exit(0 if success else 1)
        QTimer.singleShot(800, capture)
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())
