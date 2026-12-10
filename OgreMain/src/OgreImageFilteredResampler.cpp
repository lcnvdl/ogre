// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
#include "OgreStableHeaders.h"
#include "OgreImageFilteredResampler.h"

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wcast-qual"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wundef"
#pragma GCC diagnostic ignored "-Wmissing-declarations"
#endif

#define STB_IMAGE_RESIZE_STATIC
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

namespace Ogre
{
namespace
{
stbir_filter getStbFilter(Image::Filter filter)
{
    switch (filter)
    {
    case Image::FILTER_BOX:
        return STBIR_FILTER_BOX;
    case Image::FILTER_TRIANGLE:
        return STBIR_FILTER_TRIANGLE;
    case Image::FILTER_CATMULL_ROM:
        return STBIR_FILTER_CATMULLROM;
    default:
        return STBIR_FILTER_MITCHELL;
    }
}

/// layouts with alpha weight the colours by it, so transparent pixels do not bleed into the silhouette
bool getByteLayout(PixelFormat format, stbir_pixel_layout& layout)
{
    switch (format)
    {
    case PF_L8:
    case PF_R8:
    case PF_A8:
        layout = STBIR_1CHANNEL;
        return true;
    case PF_RG8:
        layout = STBIR_2CHANNEL;
        return true;
    case PF_BYTE_LA:
        layout = STBIR_RA;
        return true;
    case PF_R8G8B8:
    case PF_B8G8R8:
        layout = STBIR_RGB;
        return true;
    case PF_BYTE_RGBA:
    case PF_BYTE_BGRA:
        layout = STBIR_RGBA;
        return true;
    default:
        return false;
    }
}

void resizePixels(const PixelBox& src, const PixelBox& dst, stbir_pixel_layout layout, stbir_datatype type,
                  Image::Filter filter)
{
    size_t pixelSize = PixelUtil::getNumElemBytes(src.format);
    void* result = stbir_resize(src.getTopLeftFrontPixelPtr(), src.getWidth(), src.getHeight(), src.rowPitch * pixelSize,
                                dst.getTopLeftFrontPixelPtr(), dst.getWidth(), dst.getHeight(), dst.rowPitch * pixelSize,
                                layout, type, STBIR_EDGE_CLAMP, getStbFilter(filter));
    OgreAssert(result, "image resize failed");
}
} // namespace

void scaleFiltered(const PixelBox& src, const PixelBox& dst, Image::Filter filter)
{
    OgreAssert(src.getDepth() == 1 && dst.getDepth() == 1, "only 2D formats supported");

    stbir_pixel_layout layout;
    if (src.format == dst.format && getByteLayout(src.format, layout))
    {
        resizePixels(src, dst, layout, STBIR_TYPE_UINT8, filter);
        return;
    }

    Image source(PF_FLOAT32_RGBA, src.getWidth(), src.getHeight());
    Image scaled(PF_FLOAT32_RGBA, dst.getWidth(), dst.getHeight());
    PixelUtil::bulkPixelConversion(src, source.getPixelBox());
    resizePixels(source.getPixelBox(), scaled.getPixelBox(), STBIR_RGBA, STBIR_TYPE_FLOAT, filter);
    PixelUtil::bulkPixelConversion(scaled.getPixelBox(), dst);
}
} // namespace Ogre
