#ifdef SWIGPYTHON
%module(package="Ogre") Terrain
#else
%module OgreTerrain
#endif
%{
/* Includes the header in the wrapper code */
#include "Ogre.h"
#include "OgreDefaultDebugDrawer.h"
#include "OgreTerrainLayerBlendMap.h"
#include "OgreTerrainMaterialGeneratorA.h"
#include "OgreTerrain.h"
#include "OgreTerrainQuadTreeNode.h"
#include "OgreTerrainAutoUpdateLod.h"
#include "OgreTerrainGroup.h"
#include "OgreParticleCollisionAffector.h"
%}

%include std_string.i
%include std_vector.i
%include exception.i
%import "Ogre.i"

#define _OgreTerrainExport
#define __inline
#define __forceinline

namespace Ogre { struct TerrainLayerSampler; class Terrain; }
%template(TerrainLayerDeclaration) std::vector<Ogre::TerrainLayerSampler>;
%template(TerrainList) std::vector<Ogre::Terrain*>;
%template(UInt8Pair) std::pair<Ogre::uint8, Ogre::uint8>;
%ignore Ogre::TerrainMaterialGenerator::setActiveProfile;
SHARED_PTR(TerrainMaterialGenerator);
%include "OgreTerrainMaterialGenerator.h"
%include "OgreTerrainMaterialGeneratorA.h"

%include "OgreTerrainLayerBlendMap.h"
%include "OgreTerrainQuadTreeNode.h"

%template(LayerInstanceList) std::vector<Ogre::Terrain::LayerInstance>;
#ifdef SWIGPYTHON
%{
    // this is a workaround for the following map
    namespace swig {
    template<> struct traits<Ogre::TerrainGroup::TerrainSlot> {
        typedef pointer_category category;
        static const char* type_name() { return "Ogre::TerrainGroup::TerrainSlot"; }
    };
    }
%}
#endif
#ifndef SWIGJAVA
%template(TerrainSlotMap) std::map<uint32_t, Ogre::TerrainGroup::TerrainSlot*>;
#endif
%template(TerrainRayResult) std::pair<bool, Ogre::Vector3>;
%ignore Ogre::Terrain::getBlendTextureCount;
%ignore Ogre::Terrain::getBlendTextureName;
%include "OgreTerrain.h"
// getDefaultMaterialGenerator returns a shared pointer SWIG does not wrap, so the profile is reached here
%extend Ogre::TerrainGlobalOptions {
    Ogre::TerrainMaterialGeneratorA::SM2Profile* getDefaultSM2Profile() {
        auto generator = dynamic_cast<Ogre::TerrainMaterialGeneratorA*>($self->getDefaultMaterialGenerator().get());
        return generator ? dynamic_cast<Ogre::TerrainMaterialGeneratorA::SM2Profile*>(generator->getActiveProfile()) : NULL;
    }
}

%ignore Ogre::TerrainGroup::rayIntersects;
%ignore Ogre::TerrainGroup::getTerrainIterator; // deprecated
%include "OgreTerrainGroup.h"

%ignore Ogre::ParticleCollisionAffector::_addTerrain;
%ignore Ogre::ParticleCollisionAffector::_removeTerrain;
%include "OgreParticleCollisionAffector.h"

%include "OgreTerrainLodManager.h"
%include "OgreTerrainPrerequisites.h"
