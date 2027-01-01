#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

class QApplication;
class QPainter;

// 统一的配色、字体与图标绘制。图标全部用 QPainter 现场绘制，
// 不依赖 SVG / 图片插件，方便三种平台打包时零额外依赖。
namespace Theme {

inline QColor bg() { return QColor(0x0d, 0x11, 0x18); }
inline QColor panel() { return QColor(0x14, 0x1b, 0x26); }
inline QColor border() { return QColor(0x20, 0x2b, 0x3b); }
inline QColor text() { return QColor(0xe6, 0xed, 0xf7); }
inline QColor muted() { return QColor(0x8b, 0x9a, 0xb3); }
inline QColor accent() { return QColor(0x4c, 0xc2, 0xff); }
inline QColor violet() { return QColor(0x8b, 0x7b, 0xff); }
inline QColor success() { return QColor(0x3d, 0xdc, 0x97); }
inline QColor warning() { return QColor(0xff, 0xb4, 0x54); }
inline QColor danger() { return QColor(0xff, 0x6b, 0x81); }

void apply(QApplication &app);

QPixmap glyphPixmap(const QString &kind, const QColor &color, int size, qreal dpr = 2.0);
QIcon icon(const QString &kind, const QColor &color = accent(), int size = 20);
QIcon appIcon();
QPixmap appPixmap(int size);

void paintGlyph(QPainter &painter, const QString &kind, const QColor &color);

} // namespace Theme
