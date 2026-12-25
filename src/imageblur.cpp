#include "imageblur.h"
#include <QColor>

QImage blurredImage(const QImage &source, int radius, const QColor &color)
{
    QImage result(source.width() + radius * 2, source.height() + radius * 2, QImage::Format_ARGB32);
    blurImage(source, result, radius, color);
    return result;
}

void blurImage(const QImage &source, QImage &result, int radius, const QColor &color)
{
    const QSize size = result.size();
    const int width = size.width();
    const int height = size.height();
    QImage horizontal(size, QImage::Format_ARGB32);

    const float red = color.redF();
    const float green = color.greenF();
    const float blue = color.blueF();
    const int boxSize = radius * 2 + 1;
    const float scale = 1.0f / boxSize;

    for (int y = 0; y < height; y++) {
        QRgb *line = reinterpret_cast<QRgb *>(horizontal.scanLine(y));
        if (y < radius || y >= height - radius) {
            for (int x = 0; x < width; x++) {
                line[x] = 0;
            }
        } else {
            int sum = 0;
            for (int x = 0; x < width; x++) {
                if (x < source.size().width()) {
                    sum += qAlpha(source.pixel(x, y - radius));
                }
                if (x >= boxSize) {
                    sum -= qAlpha(source.pixel(x - boxSize, y - radius));
                }
                line[x] = qRgba(0, 0, 0, int(sum * scale));
            }
        }
    }

    for (int x = 0; x < width; x++) {
        int sum = 0;
        for (int y = 0; y < height; y++) {
            if (y + radius < height) {
                sum += qAlpha(horizontal.pixel(x, y + radius));
            }
            if (y - radius - 1 >= 0) {
                sum -= qAlpha(horizontal.pixel(x, y - radius - 1));
            }
            const int alpha = sum * scale;
            reinterpret_cast<QRgb *>(result.scanLine(y))[x] =
                qRgba(qMin(int(red * alpha), 255), qMin(int(green * alpha), 255),
                      qMin(int(blue * alpha), 255), qMin(alpha, 255));
        }
    }
}
