// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef OGRE_PAGED_GEOMETRY_FACADE_H
#define OGRE_PAGED_GEOMETRY_FACADE_H

#include "PagedGeometry.h"
#include "GrassLoader.h"
#include "TreeLoader2D.h"
#include "TreeLoader3D.h"

namespace Ogre
{
    class TerrainGroup;
}

namespace Forests
{
    /** Non-template, function-pointer free entry points of PagedGeometry for the
        SWIG bindings. PagedGeometry::addDetailLevel is a template and the loaders
        take C function pointers, so neither can be wrapped directly.
    */
    class PagedGeometryFacade
    {
    public:
        /// PagedGeometry::addDetailLevel<BatchPage>. lodLevel is the mesh LOD used by the batches.
        static GeometryPageManager* addBatchLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                  Ogre::Real transitionLength = 0, int lodLevel = 0);

        /// PagedGeometry::addDetailLevel<WindBatchPage>. lodLevel is the mesh LOD used by the batches.
        static GeometryPageManager* addWindBatchLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                      Ogre::Real transitionLength = 0, int lodLevel = 0);

        /// PagedGeometry::addDetailLevel<ImpostorPage>
        static GeometryPageManager* addImpostorLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                     Ogre::Real transitionLength = 0);

        /// PagedGeometry::addDetailLevel<GrassPage>
        static GeometryPageManager* addGrassLevel(PagedGeometry* geometry, Ogre::Real maxRange,
                                                  Ogre::Real transitionLength = 0);

        /** Height of the grass taken from TerrainGroup::getHeightAtWorldPosition.
            The terrain group must outlive the loader, or be cleared with clearHeightFunction.
        */
        static void setTerrainHeightFunction(GrassLoader* loader, Ogre::TerrainGroup* terrainGroup);

        /// Height of the trees taken from TerrainGroup::getHeightAtWorldPosition.
        static void setTerrainHeightFunction(TreeLoader2D* loader, Ogre::TerrainGroup* terrainGroup);

        /// Grass at height 0
        static void clearHeightFunction(GrassLoader* loader);

        /// Trees at height 0
        static void clearHeightFunction(TreeLoader2D* loader);
    };
}

#endif
