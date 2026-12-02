// Regression test: RRNamedArray begin()/end()/cbegin()/cend() static_cast the numeric array's element
// pointer to the namedarray type, which does not compile, so any use of them (including range-for and the reverse
// iterators) failed to build. RRArray's converting operator= copied a longer array past the end of the destination.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/foreach.hpp>

#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace com::robotraconteur::testing::TestService3;

TEST(RobotRaconteurMisc, RRNamedArrayIterators)
{
    RR_INTRUSIVE_PTR<RRNamedArray<vector3> > a = AllocateEmptyRRNamedArray<vector3>(3);
    for (size_t i = 0; i < a->size(); i++)
    {
        (*a)[i].s.x = static_cast<double>(i);
        (*a)[i].s.y = 10.0 + static_cast<double>(i);
        (*a)[i].s.z = 20.0 + static_cast<double>(i);
    }

    EXPECT_EQ(a->end() - a->begin(), 3);
    double sum = 0;
    BOOST_FOREACH (const vector3& v, *a)
    {
        sum += v.s.x + v.s.y + v.s.z;
    }
    EXPECT_DOUBLE_EQ(sum, (0 + 1 + 2) + (10 + 11 + 12) + (20 + 21 + 22));

    const RRNamedArray<vector3>& ca = *a;
    EXPECT_EQ(ca.cend() - ca.cbegin(), 3);
    EXPECT_DOUBLE_EQ(ca.cbegin()[2].s.z, 22.0);
    EXPECT_DOUBLE_EQ(a->rbegin()->s.x, 2.0);
}

TEST(RobotRaconteurMisc, RRArrayConvertingAssignSizeCheck)
{
    RR_INTRUSIVE_PTR<RRArray<int32_t> > small = AllocateRRArray<int32_t>(2);
    RR_INTRUSIVE_PTR<RRArray<int16_t> > big = AllocateRRArray<int16_t>(4);
    for (size_t i = 0; i < big->size(); i++)
        (*big)[i] = static_cast<int16_t>(i + 1);

    EXPECT_THROW(*small = *big, OutOfRangeException);

    RR_INTRUSIVE_PTR<RRArray<int32_t> > same = AllocateRRArray<int32_t>(4);
    *same = *big;
    EXPECT_EQ((*same)[3], 4);
}
