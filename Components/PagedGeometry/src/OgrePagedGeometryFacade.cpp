// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#include "OgrePagedGeometryFacade.h"

#include "BatchPage.h"
#include "ImpostorPage.h"
#include "WindBatchPage.h"

#include "OgreTerrainGroup.h"

namespace Forests
{
    namespace
    {
        Ogre::Real getTerrainGroupHeight(Ogre::Real x, Ogre::Real z, void* userData)
        {
            // TerrainGroup heights are relative to its origin, PagedGeometry expects world heights
            Ogre::TerrainGroup* terrainGroup = static_cast<Ogre::TerrainGroup*>(userData);
            return terrainGroup->getOrigin().y + terrainGroup->getHeightAtWorldPosition(x, 0, z);
        }
    }

    GeometryPageManager* PagedGeometryFacade::addBatchLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                            Ogre::Real transitionLength, int lodLevel)
    {
        return geometry->addDetailLevel<BatchPage>(maxRange, transitionLength, Ogre::Any(lodLevel));
    }

    GeometryPageManager* PagedGeometryFacade::addWindBatchLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                                Ogre::Real transitionLength, int lodLevel)
    {
        return geometry->addDetailLevel<WindBatchPage>(maxRange, transitionLength, Ogre::Any(lodLevel));
    }

    GeometryPageManager* PagedGeometryFacade::addImpostorLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                               Ogre::Real transitionLength)
    {
        return geometry->addDetailLevel<ImpostorPage>(maxRange, transitionLength);
    }

    GeometryPageManager* PagedGeometryFacade::addGrassLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                            Ogre::Real transitionLength)
    {
        return geometry->addDetailLevel<GrassPage>(maxRange, transitionLength);
    }

    void PagedGeometryFacade::setTerrainHeightFunction(GrassLoader* loader, Ogre::TerrainGroup* terrainGroup)
    {
        loader->setHeightFunction(&getTerrainGroupHeight, terrainGroup);
    }

    void PagedGeometryFacade::setTerrainHeightFunction(TreeLoader2D* loader, Ogre::TerrainGroup* terrainGroup)
    {
        loader->setHeightFunction(&getTerrainGroupHeight, terrainGroup);
    }

    void PagedGeometryFacade::clearHeightFunction(GrassLoader* loader)
    {
        loader->setHeightFunction(NULL);
    }

    void PagedGeometryFacade::clearHeightFunction(TreeLoader2D* loader)
    {
        loader->setHeightFunction(NULL);
    }
}
