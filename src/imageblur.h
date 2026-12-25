#ifndef IMAGEBLUR_H_
#define IMAGEBLUR_H_

#include <QImage>

class QColor;

//! Blurs the alpha channel of source with a box of 2 * radius + 1 and paints it in the given color.
//! The result must be larger than the source by radius on every side.
void blurImage(const QImage &source, QImage &result, int radius, const QColor &color);

//! Returns the blurred image, 2 * radius wider and higher than the source.
QImage blurredImage(const QImage &source, int radius, const QColor &color);

#endif /* IMAGEBLUR_H_ */
