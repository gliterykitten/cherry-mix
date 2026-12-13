// SPDX-License-Identifier: GPL-3.0-or-later
#include "mic_visualizer.h"

#include <QLinearGradient>
#include <QPainter>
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
  // mirrored shape (a soft ribbon), fading out towards the left. It is filled
  // as one-pixel columns interpolated between history points: the same smooth
  // outline as a curved path, at under half the raster cost (measured: about
  // 0.4 ms against 0.93 ms a frame for a 760 x 56 bar in software).
  const int n = std::min<int>(bm::MicScope::kHistory, std::max(8, int(w / 3.0)));
  const qreal step = (w - 2) / (n - 1);
  std::vector<float> v(n);
  bool any = false;
  for (int i = 0; i < n; ++i) {
    v[i] = sc ? sc->history(n - 1 - i) : 0.0f;
    any = any || v[i] > 0.0f;
  }
  if (!any) return;
  QLinearGradient g(0, 0, w, 0);
  QColor fade = oldC;
  fade.setAlphaF(oldC.alphaF() * 0.15);
  g.setColorAt(0.0, fade);
  g.setColorAt(0.4, oldC);
  g.setColorAt(1.0, newC);
  const QBrush brush(g);
  for (int x = 1; x < int(w) - 1; ++x) {
    const qreal fi = (x + 0.5 - 1) / step;
    const int i = std::clamp(int(fi), 0, n - 2);
    const qreal t = std::clamp(fi - i, 0.0, 1.0);
    const qreal a = v[i] * (1 - t) + v[i + 1] * t;
    if (a <= 0.0) continue;
    const qreal hh = std::max<qreal>(0.75, a * maxH / 2);
    p->fillRect(QRectF(x, mid - hh, 1, 2 * hh), brush);
  }
}
