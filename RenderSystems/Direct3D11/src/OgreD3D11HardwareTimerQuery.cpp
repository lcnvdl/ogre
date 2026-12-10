// This file is part of the OGRE project.
// It is subject to the license terms in the LICENSE file found in the top-level directory
// of this distribution and at https://www.ogre3d.org/licensing.
// SPDX-License-Identifier: MIT
#include "OgreD3D11HardwareTimerQuery.h"
#include "OgreD3D11RenderSystem.h"
#include "OgreException.h"

namespace Ogre
{
D3D11TimerDisjoint::D3D11TimerDisjoint(D3D11Device& device) : mDevice(device), mIsClosed(false), mHasData(false)
{
    D3D11_QUERY_DESC queryDesc;
    queryDesc.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
    queryDesc.MiscFlags = 0;
    OGRE_CHECK_DX_ERROR(mDevice->CreateQuery(&queryDesc, mQuery.ReleaseAndGetAddressOf()));
    mDevice.GetImmediateContext()->Begin(mQuery.Get());
}

void D3D11TimerDisjoint::close()
{
    if (mIsClosed)
        return;
    mDevice.GetImmediateContext()->End(mQuery.Get());
    mIsClosed = true;
}

bool D3D11TimerDisjoint::isReady()
{
    if (mHasData)
        return true;
    if (!mIsClosed)
        return false;

    if (mDevice.GetImmediateContext()->GetData(mQuery.Get(), &mData, sizeof(mData), 0) != S_OK)
        return false;
    mHasData = true;
    return true;
}

bool D3D11TimerDisjoint::getFrequency(UINT64* frequency)
{
    if (!mIsClosed)
        return false;

    while (!mHasData)
    {
        const HRESULT hr = mDevice.GetImmediateContext()->GetData(mQuery.Get(), &mData, sizeof(mData), 0);
        if (hr == S_OK)
            mHasData = true;
        else if (hr != S_FALSE)
            return false;
    }

    if (mData.Disjoint || mData.Frequency == 0)
        return false;
    *frequency = mData.Frequency;
    return true;
}

D3D11HardwareTimerQuery::D3D11HardwareTimerQuery(D3D11Device& device, D3D11RenderSystem& renderSystem)
    : mDevice(device), mRenderSystem(renderSystem), mIsIssued(false)
{
    D3D11_QUERY_DESC queryDesc;
    queryDesc.Query = D3D11_QUERY_TIMESTAMP;
    queryDesc.MiscFlags = 0;
    OGRE_CHECK_DX_ERROR(mDevice->CreateQuery(&queryDesc, mStartQuery.ReleaseAndGetAddressOf()));
    OGRE_CHECK_DX_ERROR(mDevice->CreateQuery(&queryDesc, mEndQuery.ReleaseAndGetAddressOf()));
}

D3D11HardwareTimerQuery::~D3D11HardwareTimerQuery() {}

void D3D11HardwareTimerQuery::begin()
{
    mDisjoint = mRenderSystem._getTimerDisjoint();
    mDevice.GetImmediateContext()->End(mStartQuery.Get());
    mIsIssued = false;
}

void D3D11HardwareTimerQuery::end()
{
    mDevice.GetImmediateContext()->End(mEndQuery.Get());
    mIsIssued = true;
}

bool D3D11HardwareTimerQuery::isStillOutstanding()
{
    if (!mIsIssued || !mDisjoint)
        return false;
    if (!mDisjoint->isReady())
        return true;

    UINT64 timestamp;
    return mDevice.GetImmediateContext()->GetData(mEndQuery.Get(), &timestamp, sizeof(timestamp), 0) == S_FALSE;
}

bool D3D11HardwareTimerQuery::pullElapsedMilliseconds(double* result)
{
    if (!mIsIssued || !mDisjoint || !mDisjoint->isClosed())
        return false;
    mIsIssued = false;

    UINT64 frequency;
    if (!mDisjoint->getFrequency(&frequency))
        return false;

    UINT64 timestamps[2];
    ID3D11Query* queries[2] = {mStartQuery.Get(), mEndQuery.Get()};
    for (int index = 0; index < 2; ++index)
    {
        HRESULT hr;
        while ((hr = mDevice.GetImmediateContext()->GetData(queries[index], &timestamps[index], sizeof(UINT64), 0)) ==
               S_FALSE)
        {
        }
        if (hr != S_OK)
            return false;
    }

    if (timestamps[1] < timestamps[0])
        return false;
    *result = double(timestamps[1] - timestamps[0]) * 1000.0 / double(frequency);
    return true;
}
} // namespace Ogre
