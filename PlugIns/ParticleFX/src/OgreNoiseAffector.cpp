// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#include "OgreNoiseAffector.h"
#include "OgreParticleSystem.h"
#include "OgreParticle.h"
#include "OgreStringConverter.h"

namespace Ogre {

    namespace
    {
        SimpleParamCommand<NoiseAffector, Real, &NoiseAffector::getStrength, &NoiseAffector::setStrength> msStrengthCmd;
        SimpleParamCommand<NoiseAffector, Real, &NoiseAffector::getFrequency, &NoiseAffector::setFrequency> msFrequencyCmd;
        SimpleParamCommand<NoiseAffector, Real, &NoiseAffector::getScrollSpeed, &NoiseAffector::setScrollSpeed> msScrollSpeedCmd;

        const uint32 POTENTIAL_SEEDS[3] = {0x9E3779B9u, 0x85EBCA6Bu, 0xC2B2AE35u};
        const Vector3 SCROLL_DIRECTION(0.57735f, 0.57735f, 0.57735f);

        /// Pseudo-random value in [-1, 1] for a lattice point.
        float latticeValue(int32 x, int32 y, int32 z, uint32 seed)
        {
            uint32 hash = seed;
            hash ^= static_cast<uint32>(x) * 0x8DA6B343u;
            hash ^= static_cast<uint32>(y) * 0xD8163841u;
            hash ^= static_cast<uint32>(z) * 0xCB1AB31Fu;
            hash = (hash ^ (hash >> 16)) * 0x7FEB352Du;
            hash = (hash ^ (hash >> 15)) * 0x846CA68Bu;
            hash ^= hash >> 16;
            return static_cast<float>(hash & 0xFFFFFFu) * (2.0f / 16777215.0f) - 1.0f;
        }

        /// Gradient of quintic value noise (analytic derivatives, see Inigo Quilez, "Value Noise Derivatives").
        Vector3 valueNoiseGradient(const Vector3& point, uint32 seed)
        {
            const float floorX = std::floor(point.x);
            const float floorY = std::floor(point.y);
            const float floorZ = std::floor(point.z);
            const int32 x = static_cast<int32>(floorX);
            const int32 y = static_cast<int32>(floorY);
            const int32 z = static_cast<int32>(floorZ);
            const float fx = point.x - floorX;
            const float fy = point.y - floorY;
            const float fz = point.z - floorZ;

            const float ux = fx * fx * fx * (fx * (fx * 6.0f - 15.0f) + 10.0f);
            const float uy = fy * fy * fy * (fy * (fy * 6.0f - 15.0f) + 10.0f);
            const float uz = fz * fz * fz * (fz * (fz * 6.0f - 15.0f) + 10.0f);
            const float dux = 30.0f * fx * fx * (fx * (fx - 2.0f) + 1.0f);
            const float duy = 30.0f * fy * fy * (fy * (fy - 2.0f) + 1.0f);
            const float duz = 30.0f * fz * fz * (fz * (fz - 2.0f) + 1.0f);

            const float a = latticeValue(x, y, z, seed);
            const float b = latticeValue(x + 1, y, z, seed);
            const float c = latticeValue(x, y + 1, z, seed);
            const float d = latticeValue(x + 1, y + 1, z, seed);
            const float e = latticeValue(x, y, z + 1, seed);
            const float f = latticeValue(x + 1, y, z + 1, seed);
            const float g = latticeValue(x, y + 1, z + 1, seed);
            const float h = latticeValue(x + 1, y + 1, z + 1, seed);

            const float k1 = b - a;
            const float k2 = c - a;
            const float k3 = e - a;
            const float k4 = a - b - c + d;
            const float k5 = a - c - e + g;
            const float k6 = a - b - e + f;
            const float k7 = -a + b + c - d + e - f - g + h;

            return Vector3(dux * (k1 + k4 * uy + k6 * uz + k7 * uy * uz),
                           duy * (k2 + k5 * uz + k4 * ux + k7 * uz * ux),
                           duz * (k3 + k6 * ux + k5 * uy + k7 * ux * uy));
        }
    }

    //-----------------------------------------------------------------------
    NoiseAffector::NoiseAffector(ParticleSystem* psys)
        : ParticleAffector(psys), mStrength(1), mFrequency(0.5f), mScrollSpeed(0), mElapsedTime(0)
    {
        mType = "Noise";

        if (createParamDictionary("NoiseAffector"))
        {
            addBaseParameters();
            ParamDictionary* dictionary = getParamDictionary();
            dictionary->addParameter(ParameterDef("strength", "Speed of the movement caused by the noise, in units per second.", PT_REAL), &msStrengthCmd);
            dictionary->addParameter(ParameterDef("frequency", "Features of the noise field per unit; lower values give wider swirls.", PT_REAL), &msFrequencyCmd);
            dictionary->addParameter(ParameterDef("scroll_speed", "How fast the noise field changes over time.", PT_REAL), &msScrollSpeedCmd);
        }
    }
    //-----------------------------------------------------------------------
    void NoiseAffector::_affectParticles(ParticleSystem* pSystem, Real timeElapsed)
    {
        mElapsedTime += timeElapsed;
        if (mStrength == 0)
        {
            return;
        }

        const Vector3 scroll = SCROLL_DIRECTION * (mElapsedTime * mScrollSpeed);
        const Real displacement = mStrength * timeElapsed;
        for (auto particle : pSystem->_getActiveParticles())
        {
            particle->mPosition += curl(particle->mPosition * mFrequency + scroll) * displacement;
        }
    }
    //-----------------------------------------------------------------------
    Vector3 NoiseAffector::curl(const Vector3& point)
    {
        const Vector3 first = valueNoiseGradient(point, POTENTIAL_SEEDS[0]);
        const Vector3 second = valueNoiseGradient(point, POTENTIAL_SEEDS[1]);
        const Vector3 third = valueNoiseGradient(point, POTENTIAL_SEEDS[2]);
        return Vector3(third.y - second.z, first.z - third.x, second.x - first.y) * 0.5f;
    }
}
