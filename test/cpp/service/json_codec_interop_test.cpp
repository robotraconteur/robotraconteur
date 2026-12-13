// Interoperability of JsonCodec with the packing of generated C++ code: values packed by the
// generated thunks are encoded to JSON, decoded, and unpacked again by the generated thunks.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>
#include <RobotRaconteur/Json.h>
#include <boost/filesystem.hpp>
#include <fstream>
#include <sstream>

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

// The RRValue overloads pack with the node and give the same JSON as the MessageElement overloads
TEST(JsonCodecInterop, RRValueOverloads)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = MakeNode();
    const std::string ns = "com.robotraconteur.testing.TestService3.";
    for (int b64 = 0; b64 < 2; b64++)
    {
        JsonCodec c(node);
        c.SetUseBase64(b64 != 0);

        // Structure
        RR_INTRUSIVE_PTR<teststruct3> s = ServiceTest2_fill_teststruct3(858362);
        std::string j = c.EncodeValue(s, ns + "teststruct3");
        EXPECT_EQ(c.EncodeValue(CreateMessageElement("value", node->PackStructure(s)), ns + "teststruct3"), j);
        ServiceTest2_verify_teststruct3(c.DecodeValue<teststruct3>(j, ns + "teststruct3"), 858362);

        std::string doc = c.EncodeDocument(s, ns + "teststruct3");
        std::string type_out;
        ServiceTest2_verify_teststruct3(c.DecodeDocument<teststruct3>(doc, type_out), 858362);
        EXPECT_EQ(ns + "teststruct3", type_out);
        std::istringstream doc_in(doc);
        ServiceTest2_verify_teststruct3(c.DecodeDocument<teststruct3>(doc_in, type_out), 858362);

        std::ostringstream os;
        c.EncodeValue(os, s, ns + "teststruct3");
        EXPECT_EQ(j, os.str());
        std::istringstream is(j);
        ServiceTest2_verify_teststruct3(c.DecodeValue<teststruct3>(is, ns + "teststruct3"), 858362);

        // A null structure
        EXPECT_EQ("null", c.EncodeValue(RR_INTRUSIVE_PTR<teststruct3>(), ns + "teststruct3"));
        EXPECT_FALSE(c.DecodeValue<teststruct3>("null", ns + "teststruct3"));

        // A structure in a typed map, and as varvalue in a map
        RR_INTRUSIVE_PTR<RRMap<int32_t, teststruct3> > sm = AllocateEmptyRRMap<int32_t, teststruct3>();
        sm->insert(std::make_pair(5, s));
        j = c.EncodeValue(sm, ns + "teststruct3{int32}");
        ServiceTest2_verify_teststruct3(
            c.DecodeValue<RRMap<int32_t, teststruct3> >(j, ns + "teststruct3{int32}")->at(5), 858362);
        RR_INTRUSIVE_PTR<RRMap<int32_t, RRValue> > vm = AllocateEmptyRRMap<int32_t, RRValue>();
        vm->insert(std::make_pair(5, rr_cast<RRValue>(s)));
        j = c.EncodeValue(vm, "varvalue{int32}");
        ServiceTest2_verify_teststruct3(
            rr_cast<teststruct3>(c.DecodeValue<RRMap<int32_t, RRValue> >(j, "varvalue{int32}")->at(5)), 858362);

        // Pods: a scalar is an array of length 1
        RR_INTRUSIVE_PTR<RRPodArray<testpod1> > pa = ServiceTest2_fill_testpod1_array(4, 59174);
        j = c.EncodeValue(pa, ns + "testpod1[]");
        ServiceTest2_verify_testpod1_array(c.DecodeValue<RRPodArray<testpod1> >(j, ns + "testpod1[]"), 4, 59174);
        pa = ServiceTest2_fill_testpod1_array(1, 1234);
        j = c.EncodeValue(pa, ns + "testpod1");
        ServiceTest2_verify_testpod1_array(c.DecodeValue<RRPodArray<testpod1> >(j, ns + "testpod1"), 1, 1234);
        RR_INTRUSIVE_PTR<RRPodMultiDimArray<testpod1> > pm = ServiceTest2_fill_testpod1_multidimarray(3, 3, 7732);
        j = c.EncodeValue(pm, ns + "testpod1[3,3]");
        ServiceTest2_verify_testpod1_multidimarray(
            c.DecodeValue<RRPodMultiDimArray<testpod1> >(j, ns + "testpod1[3,3]"), 3, 3, 7732);

        // Namedarrays
        RR_INTRUSIVE_PTR<RRNamedArray<transform> > na = ServiceTest2_fill_transform_array(5, 6634);
        j = c.EncodeValue(na, ns + "transform[]");
        ServiceTest2_verify_transform_array(c.DecodeValue<RRNamedArray<transform> >(j, ns + "transform[]"), 5, 6634);
        RR_INTRUSIVE_PTR<RRNamedMultiDimArray<transform> > nm = ServiceTest2_fill_transform_multidimarray(2, 3, 911);
        j = c.EncodeValue(nm, ns + "transform[*]");
        ServiceTest2_verify_transform_multidimarray(c.DecodeValue<RRValue>(j, ns + "transform[*]"), 2, 3, 911);
    }
}

// Containers and numbers do not need service types, so a codec without a node can encode them
TEST(JsonCodecInterop, RRValueOverloadsPrimitive)
{
    JsonCodec c;
    EXPECT_EQ("1.5", c.EncodeValue(ScalarToRRArray<double>(1.5), "double"));
    EXPECT_EQ(1.5, RRArrayToScalar(c.DecodeValue<RRArray<double> >("1.5", "double")));
    const int32_t ints[] = {1, 2, 3}; // NOLINT(cppcoreguidelines-avoid-c-arrays)
    EXPECT_EQ("[1,2,3]", c.EncodeValue(AttachRRArrayCopy<int32_t>(ints, 3), "int32[]"));
    EXPECT_EQ("\"hello\"", c.EncodeValue(stringToRRArray("hello"), "string"));
    EXPECT_EQ("hello", RRArrayToString(c.DecodeValue<RRArray<char> >("\"hello\"", "string")));

    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > m = AllocateEmptyRRMap<std::string, RRValue>();
    m->insert(std::make_pair(std::string("a"), rr_cast<RRValue>(ScalarToRRArray<double>(2.0))));
    m->insert(std::make_pair(std::string("b"), rr_cast<RRValue>(stringToRRArray("x"))));
    std::string j = c.EncodeValue(m, "varvalue{string}");
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > m2 =
        c.DecodeValue<RRMap<std::string, RRValue> >(j, "varvalue{string}");
    ASSERT_EQ(2u, m2->size());
    EXPECT_EQ(2.0, RRArrayToScalar(rr_cast<RRArray<double> >(m2->at("a"))));
    EXPECT_EQ("x", RRArrayToString(rr_cast<RRArray<char> >(m2->at("b"))));

    RR_INTRUSIVE_PTR<RRList<RRArray<double> > > l = AllocateEmptyRRList<RRArray<double> >();
    l->push_back(ScalarToRRArray<double>(3.0));
    EXPECT_EQ("[3.0]", c.EncodeValue(l, "double{list}"));
    RR_INTRUSIVE_PTR<RRList<RRArray<double> > > l2 = c.DecodeValue<RRList<RRArray<double> > >("[3.0]", "double{list}");
    ASSERT_EQ(1u, l2->size());
    EXPECT_EQ(3.0, RRArrayToScalar(l2->front()));
    RR_INTRUSIVE_PTR<RRList<RRValue> > l3 = c.DecodeValue<RRList<RRValue> >("[3.0]", "double{list}");
    ASSERT_EQ(1u, l3->size());
    EXPECT_EQ(3.0, RRArrayToScalar(rr_cast<RRArray<double> >(l3->front())));

    std::vector<uint32_t> dims;
    dims.push_back(2);
    dims.push_back(2);
    RR_INTRUSIVE_PTR<RRMultiDimArray<double> > md = AllocateEmptyRRMultiDimArray<double>(dims);
    for (size_t i = 0; i < 4; i++)
        (*md->Array)[i] = static_cast<double>(i);
    j = c.EncodeValue(md, "double[2,2]");
    RR_INTRUSIVE_PTR<RRMultiDimArray<double> > md2 = c.DecodeValue<RRMultiDimArray<double> >(j, "double[2,2]");
    EXPECT_EQ(3.0, (*md2->Array)[3]);

    // Null
    EXPECT_EQ("null", c.EncodeValue(RR_INTRUSIVE_PTR<RRList<RRValue> >(), "varvalue{list}"));
    EXPECT_FALSE(c.DecodeValue<RRList<RRValue> >("null", "varvalue{list}"));

    // A cast to the wrong type throws
    EXPECT_THROW(c.DecodeValue<RRArray<int32_t> >("1.5", "double"), DataTypeMismatchException);
}
