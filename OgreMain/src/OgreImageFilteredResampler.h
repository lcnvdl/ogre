// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
#ifndef OGREIMAGEFILTEREDRESAMPLER_H
#define OGREIMAGEFILTEREDRESAMPLER_H

#include "OgreImage.h"

namespace Ogre
{
/// Image::scale for the filters of stb_image_resize2 (FILTER_BOX and above). 2D only.
void scaleFiltered(const PixelBox& src, const PixelBox& dst, Image::Filter filter);
}

#endif
