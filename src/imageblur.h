#ifndef IMAGEBLUR_H_
#define IMAGEBLUR_H_

#include <QtGlobal>

class QColor;
class QImage;

// guess: function name. Returns an image with the shadow of the given image, larger by the radius on every side.
QImage createShadow(const QImage &image, int radius, const QColor &color);

#endif /* IMAGEBLUR_H_ */
