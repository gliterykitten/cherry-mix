// SPDX-License-Identifier: GPL-3.0-or-later
// Cherry — application entry point.
#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQml/qqml.h>
#include <QQuickWindow>
#include <QDir>
#include <QFile>
#include <QSGRendererInterface>
#include <QThread>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>

#include "controller.h"
#include "mic_visualizer.h"
#include "core/instance_lock.h"

namespace {
/// Tells the controller whether anyone can see the window. Hidden, minimised
/// or (on Wayland) no longer receiving frame callbacks => not exposed.
class ExposureWatch : public QObject {
 public:
  ExposureWatch(QQuickWindow* w, Controller* c) : QObject(w), win_(w), ctl_(c) {
    w->installEventFilter(this);
    connect(w, &QWindow::visibilityChanged, this, [this] { update(); });
    update();
  }
  bool eventFilter(QObject*, QEvent* e) override {
    switch (e->type()) {
      case QEvent::Expose:
      case QEvent::Show:
      case QEvent::Hide:
      case QEvent::WindowStateChange:
        QTimer::singleShot(0, this, [this] { update(); });
        break;
      default:
        break;
    }
    return false;
  }

 private:
  void update() {
    const auto v = win_->visibility();
    ctl_->setUiActive(win_->isExposed() && v != QWindow::Minimized && v != QWindow::Hidden);
  }
  QQuickWindow* win_;
  Controller* ctl_;
};
}  // namespace

namespace {
/// "auto" is Qt's software renderer. Cherry's window is flat 2D, and the
/// software renderer only repaints what changed (see docs/PERFORMANCE.md).
/// It also works the same on every machine: Qt's OpenGL path left some
/// setups (GPU drivers on Wayland) with a blank white window. "gpu" stays
/// available as an explicit choice. QT_QUICK_BACKEND, if set, always wins.
QString pickRenderer(const QString& requested) {
  if (!qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND") || !qEnvironmentVariableIsEmpty("QSG_RHI_BACKEND"))
    return QStringLiteral("environment");
  if (requested == QLatin1String("gpu")) return requested;
  return QStringLiteral("software");
}
}  // namespace

namespace {
/// The "Interface size" pref, read from the saved state before Qt starts:
/// QT_SCALE_FACTOR only takes effect when set before QGuiApplication.
std::string savedUiSize() {
  std::ifstream f(bm::statePath());
  if (!f) return "large";
  const auto j = nlohmann::json::parse(f, nullptr, false);
  if (j.is_discarded()) return "large";
  const auto* ui = j.contains("ui") ? &j["ui"] : nullptr;
  if (!ui || !ui->contains("prefs") || !(*ui)["prefs"].contains("uiSize")) return "large";
  const auto& v = (*ui)["prefs"]["uiSize"];
  return v.is_string() ? v.get<std::string>() : "large";
}
const char* uiScaleFor(const std::string& size) {
  if (size == "normal") return "1";
  if (size == "larger") return "1.5";
  if (size == "largest") return "1.75";
  return "1.25";   // "large", the default
}
}  // namespace

int main(int argc, char** argv) {
  // X11 window class "cherry" (as StartupWMClass in cherry.desktop), whatever the
  // binary is called: bunnymix, the cherry link, or AppRun inside the AppImage.
  if (qEnvironmentVariableIsEmpty("RESOURCE_NAME")) qputenv("RESOURCE_NAME", "cherry");
  // Interface size: scale the whole UI (text, controls and spacing together, so
  // nothing gets clipped). A QT_SCALE_FACTOR set by the user wins; one we set
  // ourselves (BM_UI_SCALE marks it, e.g. inherited across "Restart Cherry")
  // is recomputed from the pref.
  const std::string uiSize = savedUiSize();
  if (qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR") || !qEnvironmentVariableIsEmpty("BM_UI_SCALE")) {
    qputenv("QT_SCALE_FACTOR", uiScaleFor(uiSize));
    qputenv("BM_UI_SCALE", "1");
  }
  QGuiApplication app(argc, argv);
  // The app is called Cherry; "bunnymix" stays as the internal name (binary,
  // config folder, PipeWire node names), so existing setups keep working.
  QGuiApplication::setApplicationName("Cherry");
  QGuiApplication::setApplicationDisplayName("Cherry");
  QGuiApplication::setOrganizationName("bunnymix");
  QGuiApplication::setDesktopFileName("cherry");    // Wayland app id: matches cherry.desktop
  QGuiApplication::setApplicationVersion(BM_VERSION);
  QGuiApplication::setWindowIcon(QIcon(":/assets/icons/cherry.svg"));

  QCommandLineParser cli;
  cli.setApplicationDescription("Cherry — PipeWire mixer & voice studio");
  cli.addHelpOption();
  cli.addVersionOption();
  QCommandLineOption shot("screenshot", "Render the window to FILE after a delay and quit (docs/tests).", "file");
  QCommandLineOption delay("delay", "Screenshot delay in ms (default 2500).", "ms", "2500");
  QCommandLineOption size("size", "Window size WxH.", "size");
  QCommandLineOption page("page",
                          "Open a page: welcome | overview | general | appearance | theme | devices | microphone | "
                          "processing | noise | equalizer | effects | mixer | channels | outputs | routing | sliders | "
                          "performance | notifications | about, or a group: audio | application.",
                          "page");
  QCommandLineOption select("select", "Select strip N (1-based) on the voice pages.", "n");
  QCommandLineOption settingsPage("settings-page", "Same as --page (kept for older scripts).", "page");
  QCommandLineOption minimized("minimized", "Start minimised (used by \"Launch at login\").");
  QCommandLineOption renderer("renderer",
                              "Renderer: auto | gpu | software (default: the Performance setting, or $BM_RENDERER).",
                              "name");
  QCommandLineOption menuEntry("install-menu-entry",
                               "Add Cherry to the app menu (for the AppImage: the entry starts this file) and quit.");
  cli.addOptions({shot, delay, size, page, select, settingsPage, minimized, renderer, menuEntry});
  cli.process(app);

  if (cli.isSet(menuEntry)) {
    QString err;
    if (!Controller::writeMenuEntry(&err)) {
      std::fprintf(stderr, "cherry: could not write %s\n", qPrintable(err));
      return 1;
    }
    std::printf("Cherry is in the app menu: %s\n", qPrintable(Controller::menuEntryPath()));
    return 0;
  }
  // An AppImage moved since it added itself to the menu: point the entry at it again.
  if (Controller::appImage()) {
    QFile f(Controller::menuEntryPath());
    if (f.open(QIODevice::ReadOnly)) {
      const QString text = QString::fromUtf8(f.readAll());
      f.close();
      if (text.contains(QStringLiteral("X-Cherry-Generated=true")) &&
          !text.contains(QStringLiteral("Exec=") + qEnvironmentVariable("APPIMAGE")))
        Controller::writeMenuEntry();
    }
  }

  for (const char* f : {"Rubik-Regular.ttf", "Rubik-Medium.ttf", "Rubik-SemiBold.ttf", "Rubik-Bold.ttf"})
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/") + f);
  QFont base(QStringLiteral("Rubik"));
  base.setPixelSize(13);
  base.setHintingPreference(QFont::PreferNoHinting);
  QGuiApplication::setFont(base);

  // A second instance (or the bunnymix-engine service) would fight over the
  // same virtual devices; the UI then explains instead of starting an engine.
  bm::InstanceLock lock;
  bool another = !lock.acquire();
  // "Restart now" (settings window): the old process is still quitting.
  if (another && qEnvironmentVariableIsSet("BM_WAIT_FOR_LOCK")) {
    for (int i = 0; i < 50 && another; ++i) {
      QThread::msleep(100);
      another = !lock.acquire();
    }
  }
  qunsetenv("BM_WAIT_FOR_LOCK");

  Controller controller(another);
  if (cli.isSet(select)) controller.setSelectedStrip(cli.value(select).toInt() - 1);

  // Renderer: --renderer, else $BM_RENDERER, else the Performance setting.
  QString wanted = cli.value(renderer);
  if (wanted.isEmpty()) wanted = qEnvironmentVariable("BM_RENDERER");
  if (wanted.isEmpty()) wanted = controller.pref(QStringLiteral("renderer")).toString();
  const QString rend = pickRenderer(wanted);
  if (rend == QLatin1String("software")) QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
  controller.setRenderer(rend, controller.pref(QStringLiteral("renderer")).toString());
  controller.setUiSizeAtStart(QString::fromStdString(uiSize));
  qInfo("cherry: renderer %s", qPrintable(rend));

  // Start page: --page (or --settings-page), else General > Open on.
  // "last" is the page that was open when Cherry was closed.
  QString start = cli.isSet(page) ? cli.value(page) : cli.value(settingsPage);
  if (start.isEmpty()) start = controller.pref(QStringLiteral("startPage")).toString();
  if (start == QLatin1String("last")) start = controller.pref(QStringLiteral("settingsPage")).toString();
  // A fixed size (--size, screenshots) is not overridden by the saved one.
  const bool keepGeometry = cli.isSet(size) || cli.isSet(shot);

  qmlRegisterType<MicVisualizer>("BunnyMix", 1, 0, "MicVisualizer");
  QQmlApplicationEngine engine;
  engine.rootContext()->setContextProperty("bm", &controller);
  engine.rootContext()->setContextProperty("startPage", start);
  engine.rootContext()->setContextProperty("keepGeometry", keepGeometry);
  engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
  if (engine.rootObjects().isEmpty()) return 1;
  auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
  if (win && !cli.isSet(shot)) new ExposureWatch(win, &controller);
  if (win && cli.isSet(minimized) && !cli.isSet(shot)) win->showMinimized();

  if (win && cli.isSet(size)) {
    const auto parts = cli.value(size).split('x');
    if (parts.size() == 2) win->resize(parts[0].toInt(), parts[1].toInt());
  }
  if (win && cli.isSet(shot)) {
    const QString file = cli.value(shot);
    QTimer::singleShot(cli.value(delay).toInt(), win, [win, file] {
      win->grabWindow().save(file);
      QGuiApplication::quit();
    });
  }
  return app.exec();
}
