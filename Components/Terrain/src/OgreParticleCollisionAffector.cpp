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
#include "OgreParticleCollisionAffector.h"
#include "OgreTerrain.h"
#include "OgreParticle.h"
#include "OgreParticleSystem.h"
#include "OgreParticleSystemManager.h"
#include "OgreParticleAffectorFactory.h"
#include "OgreNode.h"
#include "OgreStringConverter.h"
#include "OgreQuaternion.h"

#include <algorithm>

namespace Ogre
{
    namespace
    {
        // Speeds away from the surface below this, in units per second, are removed after a collision
        // so that a particle resting on the surface under gravity does not keep jittering.
        const Real RESTING_SPEED = 0.1f;

        std::vector<Terrain*>& getTerrains()
        {
            static std::vector<Terrain*> terrains;
            return terrains;
        }

        // Only terrains aligned to X/Z (the default, and the only one Argon uses) are sampled.
        bool sampleTerrainHeight(const Vector3& worldPosition, Real& height)
        {
            for (Terrain* terrain : getTerrains())
            {
                if (!terrain->isLoaded() || terrain->getAlignment() != Terrain::ALIGN_X_Z)
                {
                    continue;
                }

                Vector3 terrainPosition;
                terrain->getTerrainPosition(worldPosition, &terrainPosition);
                if (terrainPosition.x < 0 || terrainPosition.x > 1 || terrainPosition.y < 0 || terrainPosition.y > 1)
                {
                    continue;
                }

                height = terrain->getPosition().y + terrain->getHeightAtTerrainPosition(terrainPosition.x, terrainPosition.y);
                return true;
            }

            return false;
        }

        Real sampleTerrainHeightOr(const Vector3& worldPosition, Real fallbackHeight)
        {
            Real height;
            return sampleTerrainHeight(worldPosition, height) ? height : fallbackHeight;
        }

        Vector3 sampleTerrainNormal(const Vector3& worldPosition, Real centerHeight)
        {
            Real step = 0.5f;
            for (Terrain* terrain : getTerrains())
            {
                if (terrain->isLoaded() && terrain->getSize() > 1)
                {
                    step = terrain->getWorldSize() / (terrain->getSize() - 1);
                    break;
                }
            }

            Real left = sampleTerrainHeightOr(worldPosition - Vector3(step, 0, 0), centerHeight);
            Real right = sampleTerrainHeightOr(worldPosition + Vector3(step, 0, 0), centerHeight);
            Real back = sampleTerrainHeightOr(worldPosition - Vector3(0, 0, step), centerHeight);
            Real front = sampleTerrainHeightOr(worldPosition + Vector3(0, 0, step), centerHeight);
            return Vector3(left - right, 2 * step, back - front).normalisedCopy();
        }

        class CmdPlaneEnabled : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getPlaneEnabled());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setPlaneEnabled(StringConverter::parseBool(value));
            }
        };

        class CmdPlanePoint : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getPlanePoint());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setPlanePoint(StringConverter::parseVector3(value));
            }
        };

        class CmdPlaneNormal : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getPlaneNormal());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setPlaneNormal(StringConverter::parseVector3(value));
            }
        };

        class CmdTerrainEnabled : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getTerrainEnabled());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setTerrainEnabled(StringConverter::parseBool(value));
            }
        };

        class CmdBounce : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getBounce());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setBounce(StringConverter::parseReal(value));
            }
        };

        class CmdDampen : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getDampen());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setDampen(StringConverter::parseReal(value));
            }
        };

        class CmdBounceMin : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getBounceMin());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setBounceMin(StringConverter::parseReal(value));
            }
        };

        class CmdBounceMax : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getBounceMax());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setBounceMax(StringConverter::parseReal(value));
            }
        };

        class CmdDampenMin : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getDampenMin());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setDampenMin(StringConverter::parseReal(value));
            }
        };

        class CmdDampenMax : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getDampenMax());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setDampenMax(StringConverter::parseReal(value));
            }
        };

        class CmdScatter : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getScatter().valueDegrees());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setScatter(Degree(StringConverter::parseReal(value)));
            }
        };

        class CmdLifetimeLoss : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getLifetimeLoss());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setLifetimeLoss(StringConverter::parseReal(value));
            }
        };

        class CmdMinKillSpeed : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getMinKillSpeed());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setMinKillSpeed(StringConverter::parseReal(value));
            }
        };

        class CmdRadius : public ParamCommand
        {
        public:
            String doGet(const void* target) const override
            {
                return StringConverter::toString(static_cast<const ParticleCollisionAffector*>(target)->getRadius());
            }
            void doSet(void* target, const String& value) override
            {
                static_cast<ParticleCollisionAffector*>(target)->setRadius(StringConverter::parseReal(value));
            }
        };

        CmdPlaneEnabled msPlaneEnabledCmd;
        CmdPlanePoint msPlanePointCmd;
        CmdPlaneNormal msPlaneNormalCmd;
        CmdTerrainEnabled msTerrainEnabledCmd;
        CmdBounce msBounceCmd;
        CmdDampen msDampenCmd;
        CmdBounceMin msBounceMinCmd;
        CmdBounceMax msBounceMaxCmd;
        CmdDampenMin msDampenMinCmd;
        CmdDampenMax msDampenMaxCmd;
        CmdScatter msScatterCmd;
        CmdLifetimeLoss msLifetimeLossCmd;
        CmdMinKillSpeed msMinKillSpeedCmd;
        CmdRadius msRadiusCmd;

        class ParticleCollisionAffectorFactory : public ParticleAffectorFactory
        {
        public:
            String getName() const override { return "Collision"; }

            ParticleAffector* createAffector(ParticleSystem* psys) override
            {
                return OGRE_NEW ParticleCollisionAffector(psys);
            }
        };

        // Static so that it outlives every particle system: the ParticleSystemManager does not own its factories.
        ParticleCollisionAffectorFactory msFactory;
        bool msFactoryRegistered = false;
    }

    ParticleCollisionAffector::ParticleCollisionAffector(ParticleSystem* psys)
        : ParticleAffector(psys)
        , mPlaneEnabled(true)
        , mPlanePoint(Vector3::ZERO)
        , mPlaneNormal(Vector3::UNIT_Y)
        , mTerrainEnabled(false)
        , mBounceMin(0.5f)
        , mBounceMax(0.5f)
        , mDampenMin(0)
        , mDampenMax(0)
        , mScatter(0)
        , mLifetimeLoss(0)
        , mMinKillSpeed(0)
        , mRadius(0)
    {
        mType = "Collision";

        if (createParamDictionary("ParticleCollisionAffector"))
        {
            addBaseParameters();
            ParamDictionary* dictionary = getParamDictionary();
            dictionary->addParameter(ParameterDef("plane_enabled", "Whether particles collide with the plane.", PT_BOOL), &msPlaneEnabledCmd);
            dictionary->addParameter(ParameterDef("plane_point", "A point on the plane, in the space of the parent node.", PT_VECTOR3), &msPlanePointCmd);
            dictionary->addParameter(ParameterDef("plane_normal", "The normal of the plane, in the space of the parent node.", PT_VECTOR3), &msPlaneNormalCmd);
            dictionary->addParameter(ParameterDef("terrain_enabled", "Whether particles collide with the loaded terrains.", PT_BOOL), &msTerrainEnabledCmd);
            dictionary->addParameter(ParameterDef("bounce", "Fraction of the speed into the surface that is reflected.", PT_REAL), &msBounceCmd);
            dictionary->addParameter(ParameterDef("dampen", "Fraction of the speed lost on each collision.", PT_REAL), &msDampenCmd);
            dictionary->addParameter(ParameterDef("bounce_min", "Minimum bounce, picked at random on each collision.", PT_REAL), &msBounceMinCmd);
            dictionary->addParameter(ParameterDef("bounce_max", "Maximum bounce, picked at random on each collision.", PT_REAL), &msBounceMaxCmd);
            dictionary->addParameter(ParameterDef("dampen_min", "Minimum dampen, picked at random on each collision.", PT_REAL), &msDampenMinCmd);
            dictionary->addParameter(ParameterDef("dampen_max", "Maximum dampen, picked at random on each collision.", PT_REAL), &msDampenMaxCmd);
            dictionary->addParameter(ParameterDef("scatter", "Maximum angle, in degrees, that each bounce turns the velocity around the surface normal.", PT_REAL), &msScatterCmd);
            dictionary->addParameter(ParameterDef("lifetime_loss", "Fraction of the total lifetime lost on each collision.", PT_REAL), &msLifetimeLossCmd);
            dictionary->addParameter(ParameterDef("min_kill_speed", "Particles slower than this after a collision are removed.", PT_REAL), &msMinKillSpeedCmd);
            dictionary->addParameter(ParameterDef("radius", "Distance to the surface at which a particle collides.", PT_REAL), &msRadiusCmd);
        }
    }

    void ParticleCollisionAffector::_affectParticles(ParticleSystem* pSystem, Real timeElapsed)
    {
        if (timeElapsed <= 0)
        {
            return;
        }

        if (mPlaneEnabled)
        {
            collideWithPlane(pSystem, timeElapsed);
        }

        if (mTerrainEnabled && !getTerrains().empty())
        {
            collideWithTerrain(pSystem, timeElapsed);
        }
    }

    // Affectors run before ParticleSystem::_applyMotion, so each particle is tested where it will be after
    // this frame's motion, and its position is set so that the motion leaves it on the right side.
    void ParticleCollisionAffector::collideWithPlane(ParticleSystem* pSystem, Real timeElapsed)
    {
        Vector3 planePoint = mPlanePoint;
        Vector3 planeNormal = mPlaneNormal;
        Node* parentNode = pSystem->getParentNode();
        if (parentNode && !pSystem->getKeepParticlesInLocalSpace())
        {
            planePoint = parentNode->_getFullTransform() * mPlanePoint;
            planeNormal = parentNode->_getDerivedOrientation() * mPlaneNormal;
        }

        if (planeNormal.isZeroLength())
        {
            return;
        }

        planeNormal.normalise();
        Real planeOffset = planeNormal.dotProduct(planePoint) + mRadius;
        for (Particle* particle : pSystem->_getActiveParticles())
        {
            Vector3 motion = particle->mDirection * timeElapsed;
            Real currentDistance = planeNormal.dotProduct(particle->mPosition) - planeOffset;
            Real nextDistance = currentDistance + planeNormal.dotProduct(motion);
            if (nextDistance >= 0)
            {
                continue;
            }

            if (currentDistance > 0)
            {
                Real contactFraction = currentDistance / (currentDistance - nextDistance);
                respond(particle, particle->mPosition + motion * contactFraction, planeNormal, contactFraction, timeElapsed);
            }
            else
            {
                respond(particle, particle->mPosition - planeNormal * currentDistance, planeNormal, 0, timeElapsed);
            }
        }
    }

    void ParticleCollisionAffector::collideWithTerrain(ParticleSystem* pSystem, Real timeElapsed)
    {
        Node* parentNode = pSystem->getParentNode();
        bool localSpace = parentNode && pSystem->getKeepParticlesInLocalSpace();
        Affine3 toWorld = localSpace ? parentNode->_getFullTransform() : Affine3::IDENTITY;
        Affine3 toSystem = localSpace ? toWorld.inverse() : Affine3::IDENTITY;

        for (Particle* particle : pSystem->_getActiveParticles())
        {
            Vector3 position = toWorld * particle->mPosition;
            Vector3 next = toWorld * (particle->mPosition + particle->mDirection * timeElapsed);
            Real nextHeight;
            if (!sampleTerrainHeight(next, nextHeight))
            {
                continue;
            }

            Real nextDistance = next.y - nextHeight - mRadius;
            if (nextDistance >= 0)
            {
                continue;
            }

            Real currentHeight = sampleTerrainHeightOr(position, nextHeight);
            Real currentDistance = position.y - currentHeight - mRadius;
            Real contactFraction = 0;
            Vector3 contact = position;
            if (currentDistance > 0)
            {
                contactFraction = currentDistance / (currentDistance - nextDistance);
                contact = position + (next - position) * contactFraction;
            }

            Real contactHeight = sampleTerrainHeightOr(contact, currentHeight);
            contact.y = contactHeight + mRadius;
            Vector3 normal = sampleTerrainNormal(contact, contactHeight);

            Vector3 systemContact = toSystem * contact;
            Vector3 systemNormal = (toSystem * (contact + normal) - systemContact).normalisedCopy();
            respond(particle, systemContact, systemNormal, contactFraction, timeElapsed);
        }
    }

    void ParticleCollisionAffector::respond(Particle* particle, const Vector3& contact, const Vector3& normal, Real contactFraction, Real timeElapsed) const
    {
        Vector3 velocity = particle->mDirection;
        Real normalSpeed = velocity.dotProduct(normal);
        if (normalSpeed < 0)
        {
            Real bounce = pickInRange(mBounceMin, mBounceMax);
            Real dampen = pickInRange(mDampenMin, mDampenMax);
            Vector3 normalVelocity = normal * normalSpeed;
            velocity = (velocity - normalVelocity * (1 + bounce)) * (1 - dampen);
            Real outwardSpeed = velocity.dotProduct(normal);
            if (outwardSpeed < RESTING_SPEED)
            {
                velocity -= normal * outwardSpeed;
            }
            // Only real bounces scatter: a particle resting or sliding on the surface collides on every
            // frame, and turning it each time would make it wander.
            else if (mScatter.valueDegrees() > 0)
            {
                Degree angle(Math::RangeRandom(-mScatter.valueDegrees(), mScatter.valueDegrees()));
                velocity = Quaternion(angle, normal) * velocity;
            }

            if (mLifetimeLoss > 0)
            {
                particle->mTimeToLive = std::max(0.0f, particle->mTimeToLive - mLifetimeLoss * particle->mTotalTimeToLive);
            }

            if (mMinKillSpeed > 0 && velocity.squaredLength() < mMinKillSpeed * mMinKillSpeed)
            {
                particle->mTimeToLive = 0;
            }
        }

        particle->mDirection = velocity;
        particle->mPosition = contact - velocity * (timeElapsed * contactFraction);
    }

    Real ParticleCollisionAffector::pickInRange(Real minimum, Real maximum)
    {
        return minimum < maximum ? Math::RangeRandom(minimum, maximum) : minimum;
    }

    void ParticleCollisionAffector::registerFactory()
    {
        if (msFactoryRegistered)
        {
            return;
        }

        ParticleSystemManager::getSingleton().addAffectorFactory(&msFactory);
        msFactoryRegistered = true;
    }

    void ParticleCollisionAffector::_addTerrain(Terrain* terrain)
    {
        getTerrains().push_back(terrain);
    }

    void ParticleCollisionAffector::_removeTerrain(Terrain* terrain)
    {
        std::vector<Terrain*>& terrains = getTerrains();
        terrains.erase(std::remove(terrains.begin(), terrains.end(), terrain), terrains.end());
    }
}
