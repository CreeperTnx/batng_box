#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

class QApplication;
class QPainter;

// 统一的配色、字体与图标绘制。图标全部用 QPainter 现场绘制，
// 不依赖 SVG / 图片插件，方便三种平台打包时零额外依赖。
// 主题为亮色、蓝色字面、纯平（无渐变、无阴影）。
namespace Theme {

inline QColor bg() { return QColor(0xf4, 0xf8, 0xfd); }
inline QColor panel() { return QColor(0xff, 0xff, 0xff); }
inline QColor base() { return QColor(0xff, 0xff, 0xff); }
inline QColor border() { return QColor(0xd8, 0xe4, 0xf3); }
inline QColor text() { return QColor(0x15, 0x45, 0x8c); }
inline QColor muted() { return QColor(0x5c, 0x7f, 0xae); }
inline QColor accent() { return QColor(0x1f, 0x6f, 0xeb); }
inline QColor violet() { return QColor(0x3a, 0x5f, 0xa8); }
inline QColor success() { return QColor(0x0f, 0x8a, 0x5f); }
inline QColor warning() { return QColor(0xa8, 0x6a, 0x00); }
inline QColor danger() { return QColor(0xc0, 0x36, 0x2c); }

void apply(QApplication &app);

QPixmap glyphPixmap(const QString &kind, const QColor &color, int size, qreal dpr = 2.0);
QIcon icon(const QString &kind, const QColor &color = accent(), int size = 20);
QIcon appIcon();
QPixmap appPixmap(int size);

void paintGlyph(QPainter &painter, const QString &kind, const QColor &color);

} // namespace Theme
