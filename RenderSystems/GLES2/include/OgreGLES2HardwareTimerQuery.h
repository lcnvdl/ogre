// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __GLES2HardwareTimerQuery_H__
#define __GLES2HardwareTimerQuery_H__

#include "OgreGLES2Prerequisites.h"
#include "OgreHardwareTimerQuery.h"
#include "OgreGLES2ManagedResource.h"

namespace Ogre
{
/// Timer query with two GL_TIMESTAMP_EXT queries (GL_EXT_disjoint_timer_query)
class _OgreGLES2Export GLES2HardwareTimerQuery : public HardwareTimerQuery MANAGED_RESOURCE
{
public:
    GLES2HardwareTimerQuery();
    ~GLES2HardwareTimerQuery();

    void begin() override;
    void end() override;
    bool isStillOutstanding() override;
    bool pullElapsedMilliseconds(double* result) override;

private:
    GLuint mQueryIds[2];
    bool mIsIssued;

    void createQueries();
    void destroyQueries();

#if OGRE_PLATFORM == OGRE_PLATFORM_ANDROID || OGRE_PLATFORM == OGRE_PLATFORM_EMSCRIPTEN
protected:
    void notifyOnContextLost() override;
    void notifyOnContextReset() override;
#endif
};
} // namespace Ogre

#endif
