// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#ifndef __D3D11HardwareTimerQuery_H__
#define __D3D11HardwareTimerQuery_H__

#include "OgreD3D11Prerequisites.h"
#include "OgreHardwareTimerQuery.h"
#include "OgreD3D11Device.h"

namespace Ogre
{
/** The D3D11_QUERY_TIMESTAMP_DISJOINT that gives the frequency of the timestamps issued while it
    is open. D3D11RenderSystem opens one per frame, when the first timer query of the frame begins,
    and the render window closes it when it presents. Timer queries keep a reference to the one
    they were issued in.
 */
class D3D11TimerDisjoint
{
public:
    explicit D3D11TimerDisjoint(D3D11Device& device);

    void close();
    bool isClosed() const { return mIsClosed; }

    /// Never blocks. False while the GPU has not finished the frame.
    bool isReady();

    /// Waits for the GPU. False if the timestamps of the frame are not valid.
    bool getFrequency(UINT64* frequency);

private:
    D3D11Device& mDevice;
    ComPtr<ID3D11Query> mQuery;
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT mData;
    bool mIsClosed;
    bool mHasData;
};

class _OgreD3D11Export D3D11HardwareTimerQuery : public HardwareTimerQuery
{
public:
    D3D11HardwareTimerQuery(D3D11Device& device, D3D11RenderSystem& renderSystem);
    ~D3D11HardwareTimerQuery();

    void begin() override;
    void end() override;
    bool isStillOutstanding() override;
    bool pullElapsedMilliseconds(double* result) override;

private:
    D3D11Device& mDevice;
    D3D11RenderSystem& mRenderSystem;
    ComPtr<ID3D11Query> mStartQuery;
    ComPtr<ID3D11Query> mEndQuery;
    std::shared_ptr<D3D11TimerDisjoint> mDisjoint;
    bool mIsIssued;
};
} // namespace Ogre

#endif
