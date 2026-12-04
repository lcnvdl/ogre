/*
-----------------------------------------------------------------------------
This source file is part of OGRE
    (Object-oriented Graphics Rendering Engine)
For the latest info, see http://www.ogre3d.org/

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
-----------------------------------------------------------------------------
*/
#ifndef __Ogre_ParticleCollisionAffector_H__
#define __Ogre_ParticleCollisionAffector_H__

#include "OgreTerrainPrerequisites.h"
#include "OgreParticleAffector.h"
#include "OgreVector.h"

namespace Ogre
{
    /** \addtogroup Optional
    *  @{
    */
    /** \addtogroup Terrain
    *  @{
    */
    /** Affector of type "Collision": particles collide with a plane and with the loaded terrains.

        Unlike DeflectorPlane, a particle resting on the surface never goes through it, the plane
        follows the parent node when the particles are kept in world space, and the response
        follows the Unity collision module (bounce, dampen, lifetime loss and minimum kill speed).

        Parameters: plane_enabled, plane_point, plane_normal (in the space of the parent node),
        terrain_enabled, bounce, dampen, lifetime_loss, min_kill_speed and radius.

        It lives in the Terrain component because it samples Ogre::Terrain; every Terrain registers
        itself while it exists. Call registerFactory once, after the Root is created, before using it.
    */
    class _OgreTerrainExport ParticleCollisionAffector : public ParticleAffector
    {
    public:
        ParticleCollisionAffector(ParticleSystem* psys);

        void _affectParticles(ParticleSystem* pSystem, Real timeElapsed) override;

        void setPlaneEnabled(bool enabled) { mPlaneEnabled = enabled; }
        bool getPlaneEnabled() const { return mPlaneEnabled; }
        void setPlanePoint(const Vector3& point) { mPlanePoint = point; }
        const Vector3& getPlanePoint() const { return mPlanePoint; }
        void setPlaneNormal(const Vector3& normal) { mPlaneNormal = normal; }
        const Vector3& getPlaneNormal() const { return mPlaneNormal; }
        void setTerrainEnabled(bool enabled) { mTerrainEnabled = enabled; }
        bool getTerrainEnabled() const { return mTerrainEnabled; }
        void setBounce(Real bounce) { mBounce = bounce; }
        Real getBounce() const { return mBounce; }
        void setDampen(Real dampen) { mDampen = dampen; }
        Real getDampen() const { return mDampen; }
        void setLifetimeLoss(Real lifetimeLoss) { mLifetimeLoss = lifetimeLoss; }
        Real getLifetimeLoss() const { return mLifetimeLoss; }
        void setMinKillSpeed(Real speed) { mMinKillSpeed = speed; }
        Real getMinKillSpeed() const { return mMinKillSpeed; }
        void setRadius(Real radius) { mRadius = radius; }
        Real getRadius() const { return mRadius; }

        /// Registers the "Collision" affector factory with the ParticleSystemManager. Safe to call more than once.
        static void registerFactory();
        /// Called by Terrain itself.
        static void _addTerrain(Terrain* terrain);
        /// Called by Terrain itself.
        static void _removeTerrain(Terrain* terrain);

    private:
        bool mPlaneEnabled;
        Vector3 mPlanePoint;
        Vector3 mPlaneNormal;
        bool mTerrainEnabled;
        Real mBounce;
        Real mDampen;
        Real mLifetimeLoss;
        Real mMinKillSpeed;
        Real mRadius;

        void collideWithPlane(ParticleSystem* pSystem, Real timeElapsed);
        void collideWithTerrain(ParticleSystem* pSystem, Real timeElapsed);
        void respond(Particle* particle, const Vector3& contact, const Vector3& normal, Real contactFraction, Real timeElapsed) const;
    };
    /** @} */
    /** @} */
}

#endif
