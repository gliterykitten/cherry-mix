// SPDX-License-Identifier: GPL-3.0-or-later
// Line icons in the theme's icon colour: "image://icon/<name>/<rrggbb>".
// The icons are drawn with one stroke colour (#96446f); this swaps it for
// the one asked for and renders the SVG at the size the Image wants. QML
// caches the result, so an icon is drawn once per colour and size.
#pragma once

#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QQuickImageProvider>
#include <QRegularExpression>

class IconProvider : public QQuickImageProvider {
 public:
  IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

  QImage requestImage(const QString& id, QSize* size, const QSize& requested) override {
    static const QRegularExpression ok(QStringLiteral("^([a-z0-9-]+)/([0-9a-f]{6})$"));
    const auto m = ok.match(id);
    QImage img;
    if (m.hasMatch()) {
      QFile f(QStringLiteral(":/assets/icons/") + m.captured(1) + QStringLiteral(".svg"));
      if (f.open(QIODevice::ReadOnly)) {
        QByteArray svg = f.readAll();
        svg.replace("#96446f", "#" + m.captured(2).toLatin1());
        QBuffer buf(&svg);
        QImageReader r(&buf, "svg");
        if (requested.isValid()) r.setScaledSize(requested);
        img = r.read();
      }
    }
    if (size) *size = img.size();
    return img;
  }
};
