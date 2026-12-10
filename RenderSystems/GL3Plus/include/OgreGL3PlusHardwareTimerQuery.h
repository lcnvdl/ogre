// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __GL3PlusHardwareTimerQuery_H__
#define __GL3PlusHardwareTimerQuery_H__

#include "OgreGL3PlusPrerequisites.h"
#include "OgreHardwareTimerQuery.h"

namespace Ogre
{
/// Timer query with two GL_TIMESTAMP queries (glQueryCounter), so intervals can be nested
class _OgreGL3PlusExport GL3PlusHardwareTimerQuery : public HardwareTimerQuery
{
public:
    GL3PlusHardwareTimerQuery();
    ~GL3PlusHardwareTimerQuery();

    void begin() override;
    void end() override;
    bool isStillOutstanding() override;
    bool pullElapsedMilliseconds(double* result) override;

private:
    GLuint mQueryIds[2];
    bool mIsIssued;
};
} // namespace Ogre

#endif
