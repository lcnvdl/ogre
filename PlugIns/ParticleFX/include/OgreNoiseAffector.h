// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __NoiseAffector_H__
#define __NoiseAffector_H__

#include "OgreParticleFXPrerequisites.h"
#include "OgreParticleAffector.h"
#include "OgreVector.h"

namespace Ogre {
    /** \addtogroup Plugins
    *  @{
    */
    /** \addtogroup ParticleFX
    *  @{
    */
    /** This affector moves the particles along a smooth, divergence-free noise field (curl noise).

        Unlike DirectionRandomiser, the movement changes continuously, so particles drift and
        swirl instead of jittering, and they do not gather in clumps. Like the Noise module of
        Unity, it offsets the position every frame and leaves the direction untouched.

        Parameters: strength (units per second), frequency (field features per unit) and
        scroll_speed (how fast the field changes over time).
    */
    class NoiseAffector : public ParticleAffector
    {
    public:
        NoiseAffector(ParticleSystem* psys);

        void _affectParticles(ParticleSystem* pSystem, Real timeElapsed) override;

        void setStrength(Real strength) { mStrength = strength; }
        Real getStrength() const { return mStrength; }
        void setFrequency(Real frequency) { mFrequency = frequency; }
        Real getFrequency() const { return mFrequency; }
        void setScrollSpeed(Real scrollSpeed) { mScrollSpeed = scrollSpeed; }
        Real getScrollSpeed() const { return mScrollSpeed; }

        /// Curl of the noise potential at a point of the noise space, with components roughly in [-1, 1].
        static Vector3 curl(const Vector3& point);

    private:
        Real mStrength;
        Real mFrequency;
        Real mScrollSpeed;
        Real mElapsedTime;
    };
    /** @} */
    /** @} */
}

#endif
