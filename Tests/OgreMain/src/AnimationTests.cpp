/*
-----------------------------------------------------------------------------
This source file is part of OGRE
    (Object-oriented Graphics Rendering Engine)
For the latest info, see http://www.ogre3d.org/

Copyright (c) 2000-2014 Torus Knot Software Ltd

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
-----------------------------------------------------------------------------
*/
#include <gtest/gtest.h>
#include "OgreAnimation.h"
#include "OgreAnimationTrack.h"
#include "OgreKeyFrame.h"

using namespace Ogre;

//--------------------------------------------------------------------------
TEST(AnimationTests, CloneSplineNodeTrack)
{
    Animation anim("walk", 2);
    anim.setInterpolationMode(Animation::IM_SPLINE);
    NodeAnimationTrack* track = anim.createNodeTrack(0);
    track->createNodeKeyFrame(0)->setTranslate(Vector3(0, 0, 0));
    track->createNodeKeyFrame(1)->setTranslate(Vector3(10, 0, 0));
    track->createNodeKeyFrame(2)->setTranslate(Vector3(10, 10, 0));

    TransformKeyFrame expected(0, 0);
    track->getInterpolatedKeyFrame(anim._getTimeIndex(0.5), &expected);

    std::unique_ptr<Animation> copy(anim.clone("walk2"));
    TransformKeyFrame actual(0, 0);
    copy->getNodeTrack(0)->getInterpolatedKeyFrame(copy->_getTimeIndex(0.5), &actual);

    EXPECT_TRUE(actual.getTranslate().positionEquals(expected.getTranslate()));
}

namespace
{
    struct ScaleTestNode : public Node
    {
        Node* createChildImpl() override { return NULL; }
        Node* createChildImpl(const String&) override { return NULL; }
    };

    Vector3 applyScales(const Vector3& scale, Real firstWeight, Real secondWeight)
    {
        Animation first("first", 1);
        Animation second("second", 1);
        first.createNodeTrack(0)->createNodeKeyFrame(0)->setScale(scale);
        second.createNodeTrack(0)->createNodeKeyFrame(0)->setScale(scale);
        ScaleTestNode node;
        first.getNodeTrack(0)->applyToNode(&node, first._getTimeIndex(0), firstWeight);
        if (secondWeight > 0)
            second.getNodeTrack(0)->applyToNode(&node, second._getTimeIndex(0), secondWeight);
        return node.getScale();
    }
}

//--------------------------------------------------------------------------
TEST(AnimationTests, BlendedScalesMultiplyBackToTheKeyFrameScale)
{
    // Key frames that undo an armature scaled by 0.0038 baked into the binding pose: two animations cross fading
    // halfway must keep that scale instead of growing about 65 times.
    Vector3 scale(262.83f, 262.83f, 262.83f);
    Vector3 blended = applyScales(scale, 0.5f, 0.5f);
    EXPECT_NEAR(1.0f, blended.x / scale.x, 1e-4f);
    blended = applyScales(scale, 0.3f, 0.7f);
    EXPECT_NEAR(1.0f, blended.y / scale.y, 1e-4f);
}

TEST(AnimationTests, FullWeightAndUnitScaleComponentsAreUnchanged)
{
    EXPECT_EQ(Vector3(2, 3, 4), applyScales(Vector3(2, 3, 4), 1, 0));
    Vector3 partial = applyScales(Vector3(1, 4, 1), 0.5f, 0);
    EXPECT_EQ(1.0f, partial.x);
    EXPECT_NEAR(2.0f, partial.y, 1e-5f);
    EXPECT_EQ(1.0f, partial.z);
}

TEST(AnimationTests, ScalesOfZeroOrBelowKeepTheLinearShare)
{
    Vector3 blended = applyScales(Vector3(-2, 0, 1), 0.5f, 0);
    EXPECT_NEAR(-0.5f, blended.x, 1e-6f);
    EXPECT_NEAR(0.5f, blended.y, 1e-6f);
    EXPECT_EQ(1.0f, blended.z);
}
