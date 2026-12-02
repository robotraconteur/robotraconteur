// Regression test: RRArray<T>::empty() always returned false, so an empty array (an empty string, an
// empty var-length array) reported that it had elements. RRNamedArray<T>::empty() forwarded to it.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

using namespace RobotRaconteur;

TEST(RobotRaconteurMisc, RRArrayEmpty)
{
    EXPECT_TRUE(AllocateEmptyRRArray<double>(0)->empty());
    EXPECT_FALSE(AllocateEmptyRRArray<double>(3)->empty());
    EXPECT_TRUE(stringToRRArray("")->empty());
    EXPECT_FALSE(stringToRRArray("a")->empty());
}
