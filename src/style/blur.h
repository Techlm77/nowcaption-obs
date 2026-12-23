// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a soft drop shadow: three box blurs in a row look like a Gaussian blur, at a cost that
// does not grow with the radius.
#pragma once

class QImage;

// Blur a premultiplied ARGB32 image in place; radius in pixels (0: nothing).
void box_blur(QImage &image, int radius);
