#ifdef SWIGPYTHON
%module(package="Ogre") Water
#else
%module OgreWater
#endif
%{
/* Includes the header in the wrapper code */
#include "Ogre.h"
#include "OWWater.h"
%}

%include std_string.i
%include exception.i
%import "Ogre.i"

%ignore OgreWater::AnimatedMesh;
%ignore OgreWater::Water::setWaterEntity;
%ignore OgreWater::Water::_writeTexturesToFile;
%ignore OgreWater::Water::preRenderTargetUpdate;
%ignore OgreWater::Water::notifyMaterialRender;
%ignore OgreWater::Water::renderableQueued;
%include "OWWater.h"
