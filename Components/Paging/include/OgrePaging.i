#ifdef SWIGPYTHON
%module(package="Ogre") Paging
#else
%module OgrePaging
#endif
%{
/* Includes the header in the wrapper code */
#include "Ogre.h"
#include "OgrePaging.h"
%}

%include std_string.i
%include exception.i
%import "Ogre.i"

#define _OgrePagingExport

%include "OgrePagingPrerequisites.h"

// PageProvider is an interface for the application; without directors it cannot be implemented here
%ignore Ogre::PageProvider;
%ignore Ogre::PageManager::setPageProvider;
%ignore Ogre::PageManager::getPageProvider;
%ignore Ogre::PageManager::EventRouter;
%include "OgrePageManager.h"

%ignore Ogre::PagedWorld::setPageProvider;
%ignore Ogre::PagedWorld::getPageProvider;
%include "OgrePagedWorld.h"

%ignore Ogre::PagedWorldSection::setPageProvider;
%ignore Ogre::PagedWorldSection::getPageProvider;
%include "OgrePagedWorldSection.h"
