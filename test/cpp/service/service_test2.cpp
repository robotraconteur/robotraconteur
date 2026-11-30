#include <boost/shared_array.hpp>

#include <gtest/gtest.h>
#include <RobotRaconteur/ServiceDefinition.h>
#include <RobotRaconteur/RobotRaconteurNode.h>

#include "ServiceTestClient2.h"
#include "robotraconteur_generated.h"
#include "service_test_utils.h"

using namespace RobotRaconteur;
using namespace RobotRaconteur::test;
using namespace RobotRaconteurTest;

int my_argc;
char** my_argv;
static std::string service2_url;

RR_SHARED_PTR<TestServerNodeConfig> test_server_node_config;
RR_SHARED_PTR<ClientNodeSetup> client_node_setup;

class ServiceTest : public testing::Test
{
  protected:
    RR_OVIRTUAL void SetUp() RR_OVERRIDE
    {
        if (!test_server_node_config)
        {
            test_server_node_config = RR_MAKE_SHARED<TestServerNodeConfig>("unit_service_test");
            service2_url = test_server_node_config->GetServiceURL("RobotRaconteurTestService2");
        }
        if (!client_node_setup)
        {
            client_node_setup = RR_MAKE_SHARED<ClientNodeSetup>(ROBOTRACONTEUR_SERVICE_TYPES, my_argc, my_argv);
        }
    }

    RR_OVIRTUAL void TearDown() RR_OVERRIDE {}
};

TEST_F(ServiceTest, WirePeekPokeTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestWirePeekPoke());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, EnumsTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestEnums());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, PodsTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestPods());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, MemoriesTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestMemories());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, GeneratorsTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestGenerators());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, NamedArraysTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestNamedArrays());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, NamedArrayMemoriesTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestNamedArrayMemories());
    ASSERT_NO_THROW(c.Disconnect());
}

// Memory clients must check the caller's buffer like ArrayMemory does. The single-block read copied the reply
// past the end of a short buffer, and a write with bufferpos past the end read beyond the buffer
TEST_F(ServiceTest, MemoryClientBufferBounds)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    using com::robotraconteur::testing::TestService3::testroot3;
    using com::robotraconteur::testing::TestService3::transform;
    RR_SHARED_PTR<testroot3> r;
    ASSERT_NO_THROW(r = rr_cast<testroot3>(RobotRaconteurNode::s()->ConnectService(service2_url)));

    RR_SHARED_PTR<ArrayMemory<cdouble> > m = r->get_c_m1();
    RR_INTRUSIVE_PTR<RRArray<cdouble> > b = AllocateRRArray<cdouble>(4);
    EXPECT_THROW(m->Read(0, b, 5, 1), OutOfRangeException);
    EXPECT_THROW(m->Write(0, b, 5, 1), OutOfRangeException);
    EXPECT_THROW(m->Read(0, b, 2, 3), OutOfRangeException);
    EXPECT_THROW(m->Read(0, b, 0, 8), OutOfRangeException);
    EXPECT_NO_THROW(m->Read(0, b, 1, 3));
    EXPECT_NO_THROW(m->Write(0, b, 1, 3));

    RR_SHARED_PTR<NamedArrayMemory<transform> > n = r->get_namedarray_m1();
    RR_INTRUSIVE_PTR<RRNamedArray<transform> > nb = AllocateEmptyRRNamedArray<transform>(4);
    EXPECT_THROW(n->Read(0, nb, 5, 1), OutOfRangeException);
    EXPECT_THROW(n->Write(0, nb, 5, 1), OutOfRangeException);
    EXPECT_THROW(n->Write(0, nb, 2, 3), OutOfRangeException);
    EXPECT_THROW(n->Read(0, nb, 2, 3), OutOfRangeException);
    EXPECT_NO_THROW(n->Read(0, nb, 1, 3));
    EXPECT_NO_THROW(n->Write(0, nb, 1, 3));

    EXPECT_NO_THROW(RobotRaconteurNode::s()->DisconnectService(r));
}

TEST_F(ServiceTest, ComplexTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestComplex());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, ComplexMemoriesTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestComplexMemories());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, NoLockTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestNoLock());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, BoolsTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestBools());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, BoolMemoriesTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestBoolMemories());
    ASSERT_NO_THROW(c.Disconnect());
}

TEST_F(ServiceTest, ExceptionParamsTest)
{
    RobotRaconteurNode::s()->SetLogLevelFromEnvVariable();

    ServiceTestClient2 c;
    ASSERT_NO_THROW(c.Connect(service2_url));
    ASSERT_NO_THROW(c.TestExceptionParams());
    ASSERT_NO_THROW(c.Disconnect());
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);
    my_argc = argc;
    my_argv = argv;

    int ret = RUN_ALL_TESTS();

    test_server_node_config.reset();
    client_node_setup.reset();

    return ret;
}
