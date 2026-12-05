#-------------------------------------------------------------------
# This file is part of the CMake build system for OGRE
#     (Object-oriented Graphics Rendering Engine)
# For the latest info, see http://www.ogre3d.org/
#
# The contents of this file are placed in the public domain. Feel
# free to make use of it in any way you like.
#-------------------------------------------------------------------

############################################################
# Water optional component (OGRECave/ogrewater)
#
# upstream/ is a git subtree of OGRECave/ogrewater (git subtree pull to update it);
# our changes to it are listed in CustomChangelog.md. Only the library
# (upstream/OgreWater) is built, not the sample app.
#
# OgreWater has no export macros, so it is always a static library with
# position independent code, linked into the bindings (libOgre).
############################################################

set(WATER_UPSTREAM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream")

file(GLOB HEADER_FILES "${WATER_UPSTREAM_DIR}/OgreWater/*.h")
file(GLOB SOURCE_FILES "${WATER_UPSTREAM_DIR}/OgreWater/*.cpp")

add_library(OgreWater STATIC ${HEADER_FILES} ${SOURCE_FILES})
set_target_properties(OgreWater PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(OgreWater PUBLIC OgreMain)

target_include_directories(OgreWater PUBLIC
  "$<BUILD_INTERFACE:${WATER_UPSTREAM_DIR}/OgreWater>"
  $<INSTALL_INTERFACE:include/OGRE/Water>)

if (NOT MSVC)
  target_compile_options(OgreWater PRIVATE -Wno-reorder -Wno-unused-parameter)
endif ()

ogre_config_component(OgreWater)

install(FILES ${HEADER_FILES}
  DESTINATION include/OGRE/Water
)
install(FILES "${WATER_UPSTREAM_DIR}/LICENSE"
  DESTINATION "${OGRE_MEDIA_PATH}/OgreWater"
)
# Sky.material belongs to the sample app. The two textures the materials use
# come from the Ogre samples media, like in the sample's resources.cfg.
install(DIRECTORY "${WATER_UPSTREAM_DIR}/OgreWater/Resources/"
  DESTINATION "${OGRE_MEDIA_PATH}/OgreWater"
  PATTERN "Sky.material" EXCLUDE
)
install(FILES
  "${PROJECT_SOURCE_DIR}/Samples/Media/materials/textures/WaterNormal1.tga"
  "${PROJECT_SOURCE_DIR}/Samples/Media/materials/textures/flare_alpha.dds"
  DESTINATION "${OGRE_MEDIA_PATH}/OgreWater/Textures"
)
