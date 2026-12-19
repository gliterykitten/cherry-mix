// SPDX-License-Identifier: GPL-3.0-or-later
#include "mic_visualizer.h"

#include <QLinearGradient>
#include <QPainter>
#include <QTransform>
#include <vector>
#include <algorithm>
#include <cmath>

#include "controller.h"

MicVisualizer::MicVisualizer(QQuickItem* parent) : QQuickPaintedItem(parent) {
  setAntialiasing(true);
  setOpaquePainting(false);
}

QObject* MicVisualizer::source() const { return src_; }

void MicVisualizer::setSource(QObject* s) {
  auto* c = qobject_cast<Controller*>(s);
  if (c == src_) return;
  if (src_) disconnect(src_, nullptr, this, nullptr);
  src_ = c;
  if (src_) {
    connect(src_, &Controller::scopeChanged, this, [this] { update(); });
    connect(src_, &Controller::micStripChanged, this, [this] { update(); });
  }
  emit sourceChanged();
  update();
}

void MicVisualizer::setMode(const QString& m) {
  if (m == mode_) return;
  mode_ = m;
  emit modeChanged();
  update();
}

void MicVisualizer::paint(QPainter* p) {
  const qreal w = width(), h = height();
  if (w < 4 || h < 4) return;
  const qreal mid = h / 2, maxH = h - 4;
  QColor oldC = colorOld_, newC = colorNew_;
  if (dimmed_) {
    oldC.setAlphaF(0.45);
    newC.setAlphaF(0.45);
  }
  const bm::MicScope* sc = src_ ? &src_->scope() : nullptr;

  // A smooth hairline through the middle: all you see when the room is quiet.
  p->setPen(QPen(restColor_, 1.5, Qt::SolidLine, Qt::RoundCap));
  p->drawLine(QPointF(1, mid), QPointF(w - 1, mid));
  p->setPen(Qt::NoPen);

  if (mode_ == QLatin1String("spectrum")) {
    // Bands, low to high frequency, mirrored around the centre line. Quiet
    // bands are not drawn at all: a band shorter than 1.5 times its width
    // would look like a dot, so only the hairline shows there.
    const int n = bm::MicScope::kBands;
    const qreal step = w / n, bw = std::max<qreal>(3.0, std::min<qreal>(9.0, step * 0.62));
    QLinearGradient g(0, 0, w, 0);
    g.setColorAt(0, newC);
    g.setColorAt(1, oldC);
    p->setBrush(g);
    for (int b = 0; b < n; ++b) {
      const float v = sc ? sc->bands()[b] : 0.0f;
      const qreal bh = v * maxH;
      if (bh < bw * 1.5) continue;
      p->drawRoundedRect(QRectF(b * step + (step - bw) / 2, mid - bh / 2, bw, bh), bw / 2, bw / 2);
    }
    return;
  }

  // Scrolling envelope, newest at the right edge, drawn as one smooth
  // mirrored shape (a soft ribbon), fading out towards the left. Each device
  // pixel column is interpolated between history points and written straight
  // into an image with exact antialiased coverage at its top and bottom
  // edges, then blitted once. The same smooth outline as filling one-pixel
  // rectangles through QPainter, without its path rasteriser: measured about
  // 0.1 ms against 0.9 ms a frame for a 760 x 56 bar in software.
  // One history point per frame, spaced so the ribbon scrolls 90 px a second
  // at any frame rate (3 px apart at 30 frames a second, 1.5 px at 60).
  const int hz = sc ? sc->frameRate() : 30;
  const int n = std::min<int>(sc ? sc->historyFrames() : bm::MicScope::kHistory, std::max(8, int(w * hz / 90.0)));
  const qreal step = (w - 2) / (n - 1);
  std::vector<float> v(n);
  bool any = false;
  for (int i = 0; i < n; ++i) {
    v[i] = sc ? sc->history(n - 1 - i) : 0.0f;
    any = any || v[i] > 0.0f;
  }
  if (!any) return;

  // Device pixels per item unit (the painter is scaled for HiDPI).
  const QTransform xf = p->transform();
  const qreal s = std::max<qreal>(0.25, std::hypot(xf.m11(), xf.m12()));
  const int iw = int(std::ceil(w * s)), ih = int(std::ceil(h * s));
  if (wave_.width() != iw || wave_.height() != ih) wave_ = QImage(iw, ih, QImage::Format_ARGB32_Premultiplied);
  wave_.fill(Qt::transparent);

  // Colour of every column: the same three-stop gradient as before,
  // interpolated in premultiplied ARGB like QPainter's gradient tables.
  QColor fade = oldC;
  fade.setAlphaF(oldC.alphaF() * 0.15);
  const QRgb c0 = qPremultiply(fade.rgba()), c1 = qPremultiply(oldC.rgba()), c2 = qPremultiply(newC.rgba());
  auto mix = [](QRgb a, QRgb b, qreal t) {
    auto ch = [t](int x, int y) { return int(std::lround(x + (y - x) * t)); };
    return qRgba(ch(qRed(a), qRed(b)), ch(qGreen(a), qGreen(b)), ch(qBlue(a), qBlue(b)), ch(qAlpha(a), qAlpha(b)));
  };

  const int x0 = int(std::floor(1 * s)), x1 = std::min(iw, int(std::ceil((w - 1) * s)));
  for (int dx = x0; dx < x1; ++dx) {
    const qreal xl = (dx + 0.5) / s;  // column centre in item units
    const qreal fi = (xl - 1) / step;
    const int i = std::clamp(int(fi), 0, n - 2);
    const qreal t = std::clamp(fi - i, 0.0, 1.0);
    const qreal a = v[i] * (1 - t) + v[i + 1] * t;
    if (a <= 0.0) continue;
    const qreal hh = std::max<qreal>(0.75, a * maxH / 2);
    const qreal top = std::max<qreal>(0, (mid - hh) * s), bot = std::min<qreal>(ih, (mid + hh) * s);
    const qreal gx = std::clamp(xl / w, 0.0, 1.0);
    const QRgb col = gx < 0.4 ? mix(c0, c1, gx / 0.4) : mix(c1, c2, (gx - 0.4) / 0.6);
    for (int y = int(top); y < int(std::ceil(bot)); ++y) {
      const qreal cov = std::min<qreal>(y + 1, bot) - std::max<qreal>(y, top);
      if (cov <= 0) continue;
      QRgb* px = reinterpret_cast<QRgb*>(wave_.scanLine(y)) + dx;
      if (cov >= 1) {
        *px = col;
      } else {
        const int k = int(cov * 256 + 0.5);
        *px = qRgba(qRed(col) * k >> 8, qGreen(col) * k >> 8, qBlue(col) * k >> 8, qAlpha(col) * k >> 8);
      }
    }
  }
  p->save();
  p->resetTransform();
  p->translate(xf.dx(), xf.dy());
  p->drawImage(QPointF(0, 0), wave_);
  p->restore();
}
