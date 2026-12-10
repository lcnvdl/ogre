// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#include "OgreGLES2HardwareTimerQuery.h"
#include "OgreGLES2RenderSystem.h"

namespace Ogre
{
GLES2HardwareTimerQuery::GLES2HardwareTimerQuery() : mIsIssued(false) { createQueries(); }

GLES2HardwareTimerQuery::~GLES2HardwareTimerQuery() { destroyQueries(); }

void GLES2HardwareTimerQuery::createQueries() { OGRE_CHECK_GL_ERROR(glGenQueriesEXT(2, mQueryIds)); }

void GLES2HardwareTimerQuery::destroyQueries() { OGRE_CHECK_GL_ERROR(glDeleteQueriesEXT(2, mQueryIds)); }

#if OGRE_PLATFORM == OGRE_PLATFORM_ANDROID || OGRE_PLATFORM == OGRE_PLATFORM_EMSCRIPTEN
void GLES2HardwareTimerQuery::notifyOnContextLost()
{
    destroyQueries();
    mIsIssued = false;
}

void GLES2HardwareTimerQuery::notifyOnContextReset() { createQueries(); }
#endif

void GLES2HardwareTimerQuery::begin()
{
    OGRE_CHECK_GL_ERROR(glQueryCounterEXT(mQueryIds[0], GL_TIMESTAMP_EXT));
    mIsIssued = false;
}

void GLES2HardwareTimerQuery::end()
{
    OGRE_CHECK_GL_ERROR(glQueryCounterEXT(mQueryIds[1], GL_TIMESTAMP_EXT));
    mIsIssued = true;
}

bool GLES2HardwareTimerQuery::isStillOutstanding()
{
    if (!mIsIssued)
        return false;

    GLuint available = GL_FALSE;
    OGRE_CHECK_GL_ERROR(glGetQueryObjectuivEXT(mQueryIds[1], GL_QUERY_RESULT_AVAILABLE_EXT, &available));
    return available != GL_TRUE;
}

bool GLES2HardwareTimerQuery::pullElapsedMilliseconds(double* result)
{
    if (!mIsIssued)
        return false;

    GLuint64 startNanoseconds = 0;
    GLuint64 endNanoseconds = 0;
    OGRE_CHECK_GL_ERROR(glGetQueryObjectui64vEXT(mQueryIds[0], GL_QUERY_RESULT_EXT, &startNanoseconds));
    OGRE_CHECK_GL_ERROR(glGetQueryObjectui64vEXT(mQueryIds[1], GL_QUERY_RESULT_EXT, &endNanoseconds));
    mIsIssued = false;

    // Reading the flag clears it, so a disjoint interval discards only the first result read after it.
    GLint disjoint = GL_FALSE;
    OGRE_CHECK_GL_ERROR(glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint));
    if (disjoint || endNanoseconds < startNanoseconds)
        return false;

    *result = double(endNanoseconds - startNanoseconds) / 1000000.0;
    return true;
}
} // namespace Ogre
