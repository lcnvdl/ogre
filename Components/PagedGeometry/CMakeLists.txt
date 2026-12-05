#-------------------------------------------------------------------
# This file is part of the CMake build system for OGRE
#     (Object-oriented Graphics Rendering Engine)
# For the latest info, see http://www.ogre3d.org/
#
# The contents of this file are placed in the public domain. Feel
# free to make use of it in any way you like.
#-------------------------------------------------------------------

############################################################
# PagedGeometry optional component (OGRECave/ogre-pagedgeometry)
#
# upstream/ is a git subtree of OGRECave/ogre-pagedgeometry (git subtree pull
# to update it); our changes to it are listed in CustomChangelog.md. Its own
# CMakeLists.txt is not used: it adds x86-only flags outside MSVC that break arm64.
#
# PagedGeometry has no export macros, so it is always a static library
# with position independent code, linked into the bindings (libOgre).
############################################################

set(PAGEDGEOMETRY_UPSTREAM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream")

set(CMAKE_PROJECT_VERSION_MAJOR 1)
set(CMAKE_PROJECT_VERSION_MINOR 3)
set(CMAKE_PROJECT_VERSION_PATCH 0)
set(CMAKE_PROJECT_VERSION "1.3.0")
configure_file("${PAGEDGEOMETRY_UPSTREAM_DIR}/include/PagedGeometryConfig.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/include/PagedGeometryConfig.h")

file(GLOB HEADER_FILES
  "${PAGEDGEOMETRY_UPSTREAM_DIR}/include/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
  "${CMAKE_CURRENT_BINARY_DIR}/include/PagedGeometryConfig.h")
file(GLOB SOURCE_FILES
  "${PAGEDGEOMETRY_UPSTREAM_DIR}/source/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(OgrePagedGeometry STATIC ${HEADER_FILES} ${SOURCE_FILES})
set_target_properties(OgrePagedGeometry PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(OgrePagedGeometry PUBLIC OgreMain OgreTerrain)

target_include_directories(OgrePagedGeometry PUBLIC
  "$<BUILD_INTERFACE:${PAGEDGEOMETRY_UPSTREAM_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
  $<INSTALL_INTERFACE:include/OGRE/PagedGeometry>)

if (NOT MSVC)
  target_compile_options(OgrePagedGeometry PRIVATE -Wno-unused-parameter -Wno-deprecated-declarations)
endif ()

ogre_config_component(OgrePagedGeometry)

install(FILES ${HEADER_FILES}
  DESTINATION include/OGRE/PagedGeometry
)
install(FILES "${PAGEDGEOMETRY_UPSTREAM_DIR}/LICENSE.txt"
  DESTINATION "${OGRE_MEDIA_PATH}/PagedGeometry"
)
install(DIRECTORY "${PAGEDGEOMETRY_UPSTREAM_DIR}/bin/media/shaders/"
  DESTINATION "${OGRE_MEDIA_PATH}/PagedGeometry"
)
