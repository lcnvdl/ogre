// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#include "OgreGL3PlusHardwareTimerQuery.h"

namespace Ogre
{
GL3PlusHardwareTimerQuery::GL3PlusHardwareTimerQuery() : mIsIssued(false)
{
    OGRE_CHECK_GL_ERROR(glGenQueries(2, mQueryIds));
}

GL3PlusHardwareTimerQuery::~GL3PlusHardwareTimerQuery() { OGRE_CHECK_GL_ERROR(glDeleteQueries(2, mQueryIds)); }

void GL3PlusHardwareTimerQuery::begin()
{
    OGRE_CHECK_GL_ERROR(glQueryCounter(mQueryIds[0], GL_TIMESTAMP));
    mIsIssued = false;
}

void GL3PlusHardwareTimerQuery::end()
{
    OGRE_CHECK_GL_ERROR(glQueryCounter(mQueryIds[1], GL_TIMESTAMP));
    mIsIssued = true;
}

bool GL3PlusHardwareTimerQuery::isStillOutstanding()
{
    if (!mIsIssued)
        return false;

    GLuint available = GL_FALSE;
    OGRE_CHECK_GL_ERROR(glGetQueryObjectuiv(mQueryIds[1], GL_QUERY_RESULT_AVAILABLE, &available));
    return available != GL_TRUE;
}

bool GL3PlusHardwareTimerQuery::pullElapsedMilliseconds(double* result)
{
    if (!mIsIssued)
        return false;

    GLuint64 startNanoseconds = 0;
    GLuint64 endNanoseconds = 0;
    OGRE_CHECK_GL_ERROR(glGetQueryObjectui64v(mQueryIds[0], GL_QUERY_RESULT, &startNanoseconds));
    OGRE_CHECK_GL_ERROR(glGetQueryObjectui64v(mQueryIds[1], GL_QUERY_RESULT, &endNanoseconds));
    mIsIssued = false;

    if (endNanoseconds < startNanoseconds)
        return false;

    *result = double(endNanoseconds - startNanoseconds) / 1000000.0;
    return true;
}
} // namespace Ogre
