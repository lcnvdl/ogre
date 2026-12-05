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
// OGRE_BUILD_COMPONENT_PAGING is a SWIG define (Components/Csharp/CMakeLists.txt), so it guards the block itself
#ifdef OGRE_BUILD_COMPONENT_PAGING
%{
#include "OgreTerrainPaging.h"
#include "OgreTerrainPagedWorldSection.h"
%}
#endif

%include std_string.i
%include std_vector.i
%include exception.i
%import "Ogre.i"

#define _OgreTerrainExport
#define __inline
#define __forceinline

%ignore Ogre::TerrainMaterialGenerator::setActiveProfile;
SHARED_PTR(TerrainMaterialGenerator);
%include "OgreTerrainMaterialGenerator.h"
%include "OgreTerrainMaterialGeneratorA.h"
// getActiveProfile returns the base Profile: this downcast lets bindings reach the SM2Profile settings
// (setReceiveDynamicShadowsPSSM). It returns null for other profiles.
%extend Ogre::TerrainMaterialGenerator::Profile {
    Ogre::TerrainMaterialGeneratorA::SM2Profile* asSM2Profile() {
        return dynamic_cast<Ogre::TerrainMaterialGeneratorA::SM2Profile*>($self);
    }
}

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

%ignore Ogre::TerrainGroup::rayIntersects;
%ignore Ogre::TerrainGroup::getTerrainIterator; // deprecated
%include "OgreTerrainGroup.h"

%ignore Ogre::ParticleCollisionAffector::_addTerrain;
%ignore Ogre::ParticleCollisionAffector::_removeTerrain;
%include "OgreParticleCollisionAffector.h"

%include "OgreTerrainLodManager.h"
%include "OgreTerrainPrerequisites.h"

#ifdef OGRE_BUILD_COMPONENT_PAGING
%import "OgrePaging.i"
// TerrainDefiner is meant to be subclassed and the grid strategy types are not wrapped
%ignore Ogre::TerrainPagedWorldSection::TerrainDefiner;
%ignore Ogre::TerrainPagedWorldSection::setDefiner;
%ignore Ogre::TerrainPagedWorldSection::getGridStrategy;
%ignore Ogre::TerrainPagedWorldSection::getGridStrategyData;
%include "OgreTerrainPagedWorldSection.h"
%ignore Ogre::TerrainPaging::SectionFactory;
%include "OgreTerrainPaging.h"
#endif
