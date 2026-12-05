#ifdef SWIGPYTHON
%module(package="Ogre") PagedGeometry
#else
%module OgrePagedGeometry
#endif
%{
/* Includes the header in the wrapper code */
#include "Ogre.h"
#include "OgreTerrainGroup.h"
#include "PagedGeometry.h"
#include "PropertyMaps.h"
#include "GrassLoader.h"
#include "TreeLoader2D.h"
#include "TreeLoader3D.h"
#include "ImpostorPage.h"
#include "OgrePagedGeometryFacade.h"
%}

%include std_string.i
%include exception.i
%import "Ogre.i"
%import "OgreTerrain.i"

// addDetailLevel is a template and the loaders take C function pointers:
// PagedGeometryFacade replaces both
%ignore Forests::PagedGeometry::addDetailLevel;
%ignore Forests::PagedGeometry::_addDetailLevel;
%ignore Forests::PagedGeometry::getDetailLevels;
%ignore Forests::PagedGeometry::getFragmentProgramName;
%ignore Forests::PagedGeometry::_getSceneManager;
%ignore Forests::PagedGeometry::getSceneNode;
%ignore Forests::PagedGeometry::getSceneManager;
%ignore Forests::GeometryPage;
%ignore Forests::PageInfo;
%ignore Forests::PageLoader::loadPage;
%ignore Forests::PageLoader::unloadPage;
%ignore Forests::PageLoader::frameUpdate;
%ignore Forests::PageLoader::addEntity;
%ignore Forests::GeometryPageManager::update;
%ignore Forests::GeometryPageManager::reloadGeometry;
%ignore Forests::GeometryPageManager::reloadGeometryPage;
%ignore Forests::GeometryPageManager::reloadGeometryPages;
%ignore Forests::GeometryPageManager::preloadGeometry;
%ignore Forests::GeometryPageManager::resetPreloadedGeometry;
%ignore Forests::GeometryPageManager::initPages;
%ignore Forests::GeometryPageManager::_setFarRange;
%ignore Forests::GeometryPageManager::_setNearRange;
%ignore Forests::GeometryPageManager::getFarRange;
%ignore Forests::GeometryPageManager::getNearRange;
%ignore Forests::GeometryPageManager::setTransition;
%ignore Forests::GeometryPageManager::getTransition;
%ignore Forests::GeometryPageManager::GeometryPageManager;
%include "PagedGeometry.h"

%ignore Forests::DensityMap;
%ignore Forests::ColorMap;
%include "PropertyMaps.h"

%ignore Forests::GrassLoader::setHeightFunction;
%ignore Forests::GrassLoader::getLayerList;
%ignore Forests::GrassLoader::loadPage;
%ignore Forests::GrassLoader::unloadPage;
%ignore Forests::GrassLoader::frameUpdate;
%ignore Forests::GrassLoader::getRangeRandom;
%ignore Forests::GrassLayer::setMaxSlope(const float);
%ignore Forests::GrassLayer::getDensityMap;
%ignore Forests::GrassLayer::getColorMap;
%ignore Forests::GrassPage;
%include "GrassLoader.h"

%ignore Forests::TreeLoader2D::setHeightFunction;
%ignore Forests::TreeLoader2D::loadPage;
%ignore Forests::TreeLoader2D::getTrees;
%ignore Forests::TreeLoader2D::getColorMap;
%ignore Forests::TreeLoader3D::loadPage;
%ignore Forests::TreeLoader3D::getTrees;
%ignore Forests::TreeLoader3D::getColorMap;
%ignore Forests::TreeRef;
%ignore Forests::TreeIterator2D;
%ignore Forests::TreeIterator3D;
%include "TreeLoader2D.h"
%include "TreeLoader3D.h"

// only the static settings of the impostors: the pages are created by addImpostorLevel
%ignore Forests::ImpostorPage::ImpostorPage;
%ignore Forests::ImpostorPage::init;
%ignore Forests::ImpostorPage::setRegion;
%ignore Forests::ImpostorPage::addEntity;
%ignore Forests::ImpostorPage::build;
%ignore Forests::ImpostorPage::removeEntities;
%ignore Forests::ImpostorPage::setVisible;
%ignore Forests::ImpostorPage::setFade;
%ignore Forests::ImpostorPage::update;
%ignore Forests::ImpostorPage::injectImpostorBatch;
%ignore Forests::ImpostorPage::getEntityBatch;
%ignore Forests::ImpostorBatch;
%ignore Forests::ImpostorTexture;
%ignore Forests::ImpostorTextureResourceLoader;
%include "ImpostorPage.h"

%include "OgrePagedGeometryFacade.h"
