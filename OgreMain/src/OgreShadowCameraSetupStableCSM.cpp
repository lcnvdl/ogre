// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
/*  Copyright 2010-2012 Matthew Paul Reid
 */
#include "OgreStableHeaders.h"
#include "OgreShadowCameraSetupStableCSM.h"
#include "OgreViewport.h"

namespace Ogre
{
    //---------------------------------------------------------------------
    void StableCSMShadowCameraSetup::getShadowCamera(const SceneManager* sm, const Camera* cam,
                                                     const Viewport* vp, const Light* light, Camera* texCam,
                                                     size_t iteration) const
    {
        if (light->getType() != Light::LT_DIRECTIONAL)
        {
            DefaultShadowCameraSetup::getShadowCamera(sm, cam, vp, light, texCam, iteration);
            return;
        }

        texCam->setLodBias(0.25);

        const SplitPointList& splitPoints = getSplitPoints();
        Real nearDist = splitPoints[iteration];
        Real farDist = splitPoints[iteration + 1];

        // Add a padding factor to internal distances so that the connecting split point will not have bad artifacts.
        if (iteration > 0)
        {
            nearDist -= getSplitPadding();
        }
        if (iteration < getSplitCount() - 1)
        {
            farDist += getSplitPadding();
        }

        getShadowCameraForCascade(sm, cam, vp, light, texCam, iteration, nearDist, farDist);
    }
    //---------------------------------------------------------------------
    void StableCSMShadowCameraSetup::getShadowCameraForCascade(const SceneManager* sm, const Camera* cam,
                                                               const Viewport* vp, const Light* light,
                                                               Camera* texCam, size_t iteration, Real nearSplit,
                                                               Real farSplit) const
    {
        // reset custom view / projection matrix in case already set
        texCam->setCustomViewMatrix(false);
        texCam->setCustomProjectionMatrix(false);

        texCam->setProjectionType(PT_ORTHOGRAPHIC);
        texCam->setFOVy(Degree(90));

        Real nearClip = light->_deriveShadowNearClipDistance(cam);
        Real farClip = light->_deriveShadowFarClipDistance();

        // need an actual farClip, so make one up
        if (farClip == 0)
            farClip = nearClip * 3000;

        texCam->setNearClipDistance(nearClip);
        texCam->setFarClipDistance(farClip);

        // texCam looks down -z, so its direction is the opposite of the light direction
        Vector3 dir = -light->getDerivedDirection();
        dir.normalise();

        Vector3 up = Vector3::UNIT_Y;
        if (Math::Abs(up.dotProduct(dir)) >= 1.0f)
        {
            up = Vector3::UNIT_Z;
        }
        Matrix3 rot = Math::lookRotation(dir, up);

        // Find minimum enclosing sphere for view frustum
        // We do this in local space so that we don't have slight precision variation between frames
        Real vertical = Math::Tan(cam->getFOVy() * 0.5f);
        Real horizontal = vertical * cam->getAspectRatio();

        Vector3 topLeftFar(horizontal * farSplit, vertical * farSplit, farSplit);
        Vector3 bottomRightNear(horizontal * nearSplit, vertical * nearSplit, nearSplit);

        Real dist = (topLeftFar.squaredLength() - bottomRightNear.squaredLength()) /
                    (2 * (topLeftFar.z - bottomRightNear.z));
        if (dist > farSplit)
        {
            dist = farSplit;
        }

        // the point along the frustum center which is equidistant to the opposing corner positions
        Vector3 localPos(0, 0, -dist);

        Real diameter = 2.0f * topLeftFar.distance(-localPos);
        Vector3 pos = cam->getDerivedPosition() + cam->getDerivedOrientation() * localPos;

        diameter *= (Real)1.01; // allow some boundary pixels for filtering

        // The depth range is the clip range of the light, or the sphere of the split if it is wider (a wide field of
        // view), so the receivers on its far side are not beyond the far plane.
        Real lightClipRange = farClip - nearClip;
        Real depthRange = std::max(lightClipRange, diameter);
        texCam->setFarClipDistance(nearClip + depthRange);
        pos += dir * 0.5 * depthRange; // pull light back so we can see the scene

        texCam->setOrthoWindowWidth(diameter);

        // Round local x/y position based on a world-space texel; this helps to reduce
        // jittering caused by the projection moving with the camera
        Real worldTexelSize = texCam->getOrthoWindowWidth() / texCam->getViewport()->getActualWidth();

        Vector3 lightSpacePos = rot.transpose() * pos;
        lightSpacePos.x -= std::fmod(lightSpacePos.x, worldTexelSize);
        lightSpacePos.y -= std::fmod(lightSpacePos.y, worldTexelSize);
        pos = rot * lightSpacePos;

        texCam->getParentNode()->setPosition(pos);
        texCam->getParentNode()->setOrientation(rot);

        // The shadow renderer culls the casters with its own camera, which covers twice the shadow far distance
        // for every cascade, so each cascade drew the casters of all the others. That camera hangs from the same
        // node, so giving it the box of the cascade culls each cascade to what it can draw.
        // With a caster extrusion the culling box also reaches that far towards the light (setCasterExtrusion).
        if (auto cullCam = dynamic_cast<Camera*>(texCam->getCullingFrustum()))
        {
            if (mCasterExtrusion > 0)
            {
                Vector3 cullPosition = pos + dir * mCasterExtrusion;
                cullCam->setCustomViewMatrix(true, Math::makeViewMatrix(cullPosition, Quaternion(rot)));
            }
            else
            {
                cullCam->setCustomViewMatrix(false);
            }
            cullCam->setCustomProjectionMatrix(false);
            cullCam->setProjectionType(PT_ORTHOGRAPHIC);
            cullCam->setOrthoWindow(texCam->getOrthoWindowWidth(), texCam->getOrthoWindowHeight());
            cullCam->setNearClipDistance(nearClip);
            cullCam->setFarClipDistance(nearClip + depthRange + mCasterExtrusion);
        }
    }
}
