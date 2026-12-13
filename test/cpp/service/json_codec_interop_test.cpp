// Interoperability of JsonCodec with the packing of generated C++ code: values packed by the
// generated thunks are encoded to JSON, decoded, and unpacked again by the generated thunks.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>
#include <RobotRaconteur/Json.h>
#include <boost/filesystem.hpp>
#include <fstream>

#include "robotraconteur_generated.h"
#include "ServiceTest2.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> MakeNode()
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    for (size_t i = 0; i < types.size(); i++)
        node->RegisterServiceType(types[i]);
    return node;
}

// Encode with the codec, decode, and check that encoding the decoded value gives the same JSON
RR_INTRUSIVE_PTR<MessageElement> RoundTrip(JsonCodec& c, const RR_INTRUSIVE_PTR<MessageElement>& el,
                                           const std::string& type, std::string& json_out)
{
    json_out = c.EncodeValue(el, type);
    RR_INTRUSIVE_PTR<MessageElement> el2 = c.DecodeValue(json_out, type);
    EXPECT_EQ(json_out, c.EncodeValue(el2, type));
    return el2;
}

void WriteOut(const std::string& name, const std::string& text)
{
    std::string d = std::string(ROBOTRACONTEUR_TEST_JSON_OUT_DIR);
    boost::filesystem::create_directories(d);
    std::ofstream f((d + "/" + name).c_str(), std::ios::binary);
    f << text;
}
} // namespace

TEST(JsonCodecInterop, TestStruct3)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = MakeNode();
    const std::string type = "com.robotraconteur.testing.TestService3.teststruct3";
    for (int b64 = 0; b64 < 2; b64++)
    {
        JsonCodec c(node);
        c.SetUseBase64(b64 != 0);
        RR_INTRUSIVE_PTR<teststruct3> s = ServiceTest2_fill_teststruct3(858362);
        RR_INTRUSIVE_PTR<MessageElement> el = CreateMessageElement("value", node->PackStructure(s));
        std::string j;
        RR_INTRUSIVE_PTR<MessageElement> el2 = RoundTrip(c, el, type, j);
        RR_INTRUSIVE_PTR<teststruct3> s2 =
            rr_cast<teststruct3>(node->UnpackStructure(el2->CastDataToNestedList(DataTypes_structure_t)));
        ServiceTest2_verify_teststruct3(s2, 858362);

        c.SetEmbedServiceDefinitions(true);
        std::string doc = c.EncodeDocument(el, type);
        WriteOut(b64 ? "teststruct3_b64.json" : "teststruct3.json", doc);

        // A codec with no node and no definitions decodes the document with embedded definitions
        JsonCodec c2;
        std::string type2;
        RR_INTRUSIVE_PTR<MessageElement> el3 = c2.DecodeDocument(doc, type2);
        EXPECT_EQ(type, type2);
        RR_INTRUSIVE_PTR<teststruct3> s3 =
            rr_cast<teststruct3>(node->UnpackStructure(el3->CastDataToNestedList(DataTypes_structure_t)));
        ServiceTest2_verify_teststruct3(s3, 858362);
    }
}

TEST(JsonCodecInterop, Pods)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = MakeNode();
    for (int b64 = 0; b64 < 2; b64++)
    {
        JsonCodec c(node);
        c.SetUseBase64(b64 != 0);
        std::string j;

        testpod1 p;
        ServiceTest2_fill_testpod1(p, 563921043);
        RR_INTRUSIVE_PTR<MessageElement> el = CreateMessageElement("value", PodStub_PackPodToArray(p));
        RR_INTRUSIVE_PTR<MessageElement> el2 = RoundTrip(c, el, "com.robotraconteur.testing.TestService3.testpod1", j);
        testpod1 p2;
        PodStub_UnpackPodFromArray(p2, el2->CastDataToNestedList(DataTypes_pod_array_t));
        ServiceTest2_verify_testpod1(p2, 563921043);
        if (!b64)
            WriteOut("testpod1.json", c.EncodeDocument(el, "com.robotraconteur.testing.TestService3.testpod1"));

        RR_INTRUSIVE_PTR<RRPodArray<testpod1> > pa = ServiceTest2_fill_testpod1_array(4, 59174);
        el = CreateMessageElement("value", PodStub_PackPodArray(pa));
        el2 = RoundTrip(c, el, "com.robotraconteur.testing.TestService3.testpod1[]", j);
        ServiceTest2_verify_testpod1_array(PodStub_UnpackPodArray<testpod1>(el2->CastDataToNestedList()), 4, 59174);

        RR_INTRUSIVE_PTR<RRPodMultiDimArray<testpod1> > pm = ServiceTest2_fill_testpod1_multidimarray(3, 3, 7732);
        el = CreateMessageElement("value", PodStub_PackPodMultiDimArray(pm));
        el2 = RoundTrip(c, el, "com.robotraconteur.testing.TestService3.testpod1[3,3]", j);
        ServiceTest2_verify_testpod1_multidimarray(
            PodStub_UnpackPodMultiDimArray<testpod1>(el2->CastDataToNestedList()), 3, 3, 7732);
    }
}

TEST(JsonCodecInterop, NamedArrays)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = MakeNode();
    for (int b64 = 0; b64 < 2; b64++)
    {
        JsonCodec c(node);
        c.SetUseBase64(b64 != 0);
        std::string j;
        transform t;
        ServiceTest2_fill_transform(t, 74);
        RR_INTRUSIVE_PTR<MessageElement> el = CreateMessageElement("value", NamedArrayStub_PackNamedArrayToArray(t));
        RR_INTRUSIVE_PTR<MessageElement> el2 = RoundTrip(c, el, "com.robotraconteur.testing.TestService3.transform", j);
        ServiceTest2_verify_transform(NamedArrayStub_UnpackNamedArrayFromArray<transform>(
                                          el2->CastDataToNestedList(DataTypes_namedarray_array_t)),
                                      74);
        if (!b64)
        {
            EXPECT_NE(std::string::npos, j.find("\"rotation\":{\"q0\":")) << j;
            WriteOut("transform.json", c.EncodeDocument(el, "com.robotraconteur.testing.TestService3.transform"));
        }
    }
}
