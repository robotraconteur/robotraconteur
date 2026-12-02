// Regression test: pod_field_array::at() accepted an index equal to the logical size (the range check
// used > instead of >=), so at(size()) of a full var-length field array read or wrote one element past its storage.
// Its converting assignment did not compile (rhs->len on a reference).

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

using namespace RobotRaconteur;

TEST(RobotRaconteurMisc, PodFieldArrayAtRangeCheck)
{
    pod_field_array<int32_t, 4, true> a;
    a.resize(2);
    a.at(0) = 1;
    a.at(1) = 2;
    EXPECT_THROW(a.at(2), std::out_of_range);
    a.resize(4);
    EXPECT_NO_THROW(a.at(3));
    EXPECT_THROW(a.at(4), std::out_of_range);
    const pod_field_array<int32_t, 4, true>& ca = a;
    EXPECT_THROW(ca.at(4), std::out_of_range);

    pod_field_array<int16_t, 4, true> b;
    b.resize(3);
    b.at(2) = 7;
    a = b;
    EXPECT_EQ(a.size(), 3U);
    EXPECT_EQ(a.at(2), 7);
}
