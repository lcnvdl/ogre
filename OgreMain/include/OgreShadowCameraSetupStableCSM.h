// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
/*  Copyright 2010-2012 Matthew Paul Reid
 */
#ifndef __ShadowCameraSetupStableCSM_H__
#define __ShadowCameraSetupStableCSM_H__

#include "OgrePrerequisites.h"
#include "OgreShadowCameraSetupPSSM.h"
#include "OgreHeaderPrefix.h"

namespace Ogre
{
    /** \addtogroup Core
    *  @{
    */
    /** \addtogroup Scene
    *  @{
    */
    /** Stable cascaded shadow maps for directional lights.

        Each split is fitted to the bounding sphere of its slice of the view frustum and
        snapped to the texel grid, so the shadow map does not depend on what is visible and
        its edges do not shimmer when the camera moves or turns. Moved from the CSMShadows
        sample; it derives from PSSMShadowCameraSetup so the RTSS and the terrain read its
        split points. Other light types use the DefaultShadowCameraSetup projection.
    */
    class _OgreExport StableCSMShadowCameraSetup : public PSSMShadowCameraSetup
    {
    public:
        /// Constructor, defaults to 3 splits
        static ShadowCameraSetupPtr create()
        {
            return std::make_shared<StableCSMShadowCameraSetup>();
        }

        /// Returns a stable shadow camera for the split of the given iteration
        void getShadowCamera(const SceneManager* sm, const Camera* cam, const Viewport* vp,
                             const Light* light, Camera* texCam, size_t iteration) const override;

        /** Extends the culling camera of each split this distance further towards the light, so the casters
            beyond the near plane of the shadow camera still cast into it (the long shadows of a low sun).
            Their depth must be clamped to the near plane, by the depth clamp of the render system or by the
            caster vertex program ("pancaking"), or they are clipped. The projection does not change, so the
            depth precision does not either, but every split draws more casters. Defaults to 0.
        */
        void setCasterExtrusion(Real distance) { mCasterExtrusion = distance; }
        Real getCasterExtrusion() const { return mCasterExtrusion; }

    private:
        Real mCasterExtrusion = 0;

        void getShadowCameraForCascade(const SceneManager* sm, const Camera* cam, const Viewport* vp,
                                       const Light* light, Camera* texCam, size_t iteration, Real nearSplit,
                                       Real farSplit) const;
    };
    /** @} */
    /** @} */
}

#include "OgreHeaderSuffix.h"

#endif
