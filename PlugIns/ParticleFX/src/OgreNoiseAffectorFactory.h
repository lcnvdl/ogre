// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __NoiseAffectorFactory_H__
#define __NoiseAffectorFactory_H__

#include "OgreParticleFXPrerequisites.h"
#include "OgreParticleAffectorFactory.h"
#include "OgreNoiseAffector.h"

namespace Ogre {

    /** Factory class for NoiseAffector. */
    class NoiseAffectorFactory : public ParticleAffectorFactory
    {
        String getName() const override { return "Noise"; }

        ParticleAffector* createAffector(ParticleSystem* psys) override
        {
            return new NoiseAffector(psys);
        }
    };

}

#endif
