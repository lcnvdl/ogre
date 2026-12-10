// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __HardwareTimerQuery_H__
#define __HardwareTimerQuery_H__

#include "OgrePrerequisites.h"

namespace Ogre
{
/** \addtogroup Core
 *  @{
 */
/** \addtogroup RenderSystem
 *  @{
 */
/** Measures how long the GPU takes to execute the commands issued between begin() and end().

    Each call records a GPU timestamp, so intervals may be nested inside other intervals (for
    example a shadow map rendered inside the viewport that requested it). The result arrives
    some frames later: poll it with isStillOutstanding() and read it with pullElapsedMilliseconds()
    once it is ready, to avoid stalling the CPU.

    Create it with RenderSystem::createHardwareTimerQuery(), which returns a null pointer when the
    render system or the GPU does not support timestamps.
 */
class _OgreExport HardwareTimerQuery : public RenderSysAlloc
{
public:
    HardwareTimerQuery();
    virtual ~HardwareTimerQuery();

    /// Records the timestamp where the measured interval starts
    virtual void begin() = 0;

    /// Records the timestamp where the measured interval ends
    virtual void end() = 0;

    /** Whether the GPU has not reached the end of the interval yet. Never blocks.
        @return false when the result can be read without waiting, or when nothing was issued
     */
    virtual bool isStillOutstanding() = 0;

    /** Reads the GPU time between begin() and end(), waiting for the GPU if it is not ready.
        @param result milliseconds between the two timestamps
        @return false when the interval is not valid: nothing was issued, or the GPU clock was
        disjoint during it (a power state or frequency change), so the time must be discarded
     */
    virtual bool pullElapsedMilliseconds(double* result) = 0;
};
/** @} */
/** @} */
} // namespace Ogre

#endif
