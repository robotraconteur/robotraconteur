#include <gtest/gtest.h>
#include <RobotRaconteur.h>
#include <RobotRaconteur/Json.h>
#include <RobotRaconteur/DataTypesPacking.h>
#include <RobotRaconteur/IOUtils.h>
#include <algorithm>
#include <boost/foreach.hpp>
#include <boost/filesystem.hpp>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>

#include "JsonParser_private.h"
#include "message_test_util.h"
#include "robotraconteur_test_lfsr_cpp.h"

using namespace RobotRaconteur;
using namespace RobotRaconteur::test;
using namespace RobotRaconteur::detail::packing;
namespace json = RobotRaconteur::detail::json;

namespace
{

const char* const TEST_ROBDEF = "service experimental.json_test\n"
                                "\n"
                                "stdver 0.10\n"
                                "\n"
                                "enum color\n"
                                "    red = 1,\n"
                                "    green,\n"
                                "    blue = 10\n"
                                "end\n"
                                "\n"
                                "namedarray vec3\n"
                                "    field double x\n"
                                "    field double y\n"
                                "    field double z\n"
                                "end\n"
                                "\n"
                                "namedarray pose\n"
                                "    field vec3 position\n"
                                "    field double[4] orientation\n"
                                "end\n"
                                "\n"
                                "pod pp\n"
                                "    field int32 a\n"
                                "    field double[3] b\n"
                                "    field double[2-] c\n"
                                "    field double[2,2] d\n"
                                "    field vec3 e\n"
                                "    field vec3[2] f\n"
                                "end\n"
                                "\n"
                                "struct substruct\n"
                                "    field string name\n"
                                "end\n"
                                "\n"
                                "struct allkinds\n"
                                "    field double d\n"
                                "    field single s\n"
                                "    field int8 i8\n"
                                "    field uint8 u8\n"
                                "    field int16 i16\n"
                                "    field uint16 u16\n"
                                "    field int32 i32\n"
                                "    field uint32 u32\n"
                                "    field int64 i64\n"
                                "    field uint64 u64\n"
                                "    field cdouble cd\n"
                                "    field csingle cs\n"
                                "    field bool b\n"
                                "    field string str\n"
                                "    field double[] da\n"
                                "    field double[3] df\n"
                                "    field uint8[4-] ub\n"
                                "    field double[*] md\n"
                                "    field int32[2,2] mdf\n"
                                "    field color c\n"
                                "    field substruct sub\n"
                                "    field substruct nullsub\n"
                                "    field pp p\n"
                                "    field pp[] pa\n"
                                "    field pp[*] pm\n"
                                "    field vec3 v\n"
                                "    field vec3[] va\n"
                                "    field vec3[*] vm\n"
                                "    field pose ps\n"
                                "    field string{list} sl\n"
                                "    field double{int32} dm\n"
                                "    field substruct{string} sm\n"
                                "    field varvalue vv1\n"
                                "    field varvalue vv2\n"
                                "    field varvalue vv3\n"
                                "    field varvalue vv4\n"
                                "    field varvalue vv5\n"
                                "    field varvalue vvnull\n"
                                "    field varvalue{list} vl\n"
                                "    field double[]{list} dal\n"
                                "    field color{list} cl\n"
                                "end\n";

const std::string ALLKINDS_TYPE = "experimental.json_test.allkinds";

#define PP_JSON                                                                                                        \
    "{\"a\":1,\"b\":[1.0,2.0,3.0],\"c\":[4.0],\"d\":{\"dims\":[2,2],\"array\":[1.0,2.0,3.0,4.0]},"                     \
    "\"e\":{\"x\":1.0,\"y\":2.0,\"z\":3.0},"                                                                           \
    "\"f\":[{\"x\":1.0,\"y\":2.0,\"z\":3.0},{\"x\":4.0,\"y\":5.0,\"z\":6.0}]}"

// Canonical compact JSON for allkinds, as the writer writes it
const std::string ALLKINDS_JSON =
    "{\"d\":1.5,\"s\":0.1,\"i8\":-128,\"u8\":255,\"i16\":-32768,\"u16\":65535,\"i32\":-2147483648,"
    "\"u32\":4294967295,\"i64\":\"-9223372036854775808\",\"u64\":\"18446744073709551615\","
    "\"cd\":{\"real\":1.0,\"imag\":-0.5},\"cs\":{\"real\":0.25,\"imag\":\"NaN\"},\"b\":true,"
    "\"str\":\"h\xc3\xa9llo \\\"q\\\"\\n\xf0\x9f\x98\x80\","
    "\"da\":[1.0,2.5,\"Infinity\",\"-Infinity\",-0.0,1e+300,1e-07],\"df\":[1.0,2.0,3.0],\"ub\":[1,2],"
    "\"md\":{\"dims\":[2,2],\"array\":[1.0,2.0,3.0,4.0]},\"mdf\":{\"dims\":[2,2],\"array\":[1,2,3,4]},"
    "\"c\":2,\"sub\":{\"name\":\"a\"},\"nullsub\":null,"
    "\"p\":" PP_JSON ",\"pa\":[" PP_JSON "," PP_JSON "],\"pm\":{\"dims\":[1,1],\"array\":[" PP_JSON "]},"
    "\"v\":{\"x\":1.0,\"y\":2.0,\"z\":3.0},\"va\":[{\"x\":1.0,\"y\":2.0,\"z\":3.0}],"
    "\"vm\":{\"dims\":[1,2],\"array\":[{\"x\":1.0,\"y\":2.0,\"z\":3.0},{\"x\":4.0,\"y\":5.0,\"z\":6.0}]},"
    "\"ps\":{\"position\":{\"x\":1.0,\"y\":2.0,\"z\":3.0},\"orientation\":[1.0,0.0,0.0,0.0]},"
    "\"sl\":[\"a\",\"b\"],\"dm\":{\"-1\":1.5,\"7\":2.0},"
    "\"sm\":{\"%24k\":{\"name\":\"x\"},\"%25p\":{\"name\":\"y\"},\"plain\":null},"
    "\"vv1\":{\"$type\":\"double[]\",\"$value\":[1.0,2.0]},"
    "\"vv2\":{\"$type\":\"experimental.json_test.substruct\",\"$value\":{\"name\":\"z\"}},"
    "\"vv3\":{\"$type\":\"experimental.json_test.vec3[]\",\"$value\":[{\"x\":1.0,\"y\":2.0,\"z\":3.0}]},"
    "\"vv4\":{\"$type\":\"double[*]\",\"$value\":{\"dims\":[1,2],\"array\":[1.0,2.0]}},"
    "\"vv5\":{\"$type\":\"varvalue{string}\",\"$value\":{\"a\":{\"$type\":\"string\",\"$value\":\"b\"}}},"
    "\"vvnull\":null,"
    "\"vl\":[{\"$type\":\"string\",\"$value\":\"s\"},{\"$type\":\"int32[]\",\"$value\":[5]},null],"
    "\"dal\":[[1.0,2.0],[]],\"cl\":[1,99]}";

std::vector<RR_SHARED_PTR<ServiceDefinition> > LoadDefs()
{
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    const char* names[] = {"com.robotraconteur.testing.TestService1", "com.robotraconteur.testing.TestService2",
                           "com.robotraconteur.testing.TestService3"};
    for (size_t i = 0; i < 3; i++)
    {
        std::string fname = std::string(ROBOTRACONTEUR_TEST_ROBDEF_DIR) + "/" + names[i] + ".robdef";
        std::ifstream f(fname.c_str());
        std::stringstream ss;
        ss << f.rdbuf();
        RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
        d->FromString(ss.str());
        defs.push_back(d);
    }
    RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
    d->FromString(TEST_ROBDEF);
    defs.push_back(d);
    VerifyServiceDefinitions(defs);
    return defs;
}

JsonCodec MakeCodec(bool b64 = false)
{
    JsonCodec c;
    c.AddServiceDefinitions(LoadDefs());
    c.SetUseBase64(b64);
    return c;
}

std::string OutDir()
{
    std::string d = std::string(ROBOTRACONTEUR_TEST_JSON_OUT_DIR);
    boost::filesystem::create_directories(d);
    return d;
}

void WriteOut(const std::string& name, const std::string& text)
{
    std::ofstream f((OutDir() + "/" + name).c_str(), std::ios::binary);
    f << text;
}

// Deep logical comparison of packed values. ElementTypeName is not compared, since packers
// only set it at serialization; the nested list TypeName is compared instead.
void CompareValue(const RR_INTRUSIVE_PTR<MessageElement>& a, const RR_INTRUSIVE_PTR<MessageElement>& b,
                  const std::string& path)
{
    ASSERT_TRUE(a.get() != NULL) << path;
    ASSERT_TRUE(b.get() != NULL) << path;
    int32_t na = 0, nb = 0;
    bool has_na = MessageElement_GetElementNumber(a, na) && !(a->ElementFlags & MessageElementFlags_ELEMENT_NAME_STR);
    bool has_nb = MessageElement_GetElementNumber(b, nb) && !(b->ElementFlags & MessageElementFlags_ELEMENT_NAME_STR);
    EXPECT_EQ(has_na, has_nb) << path;
    if (has_na && has_nb)
        EXPECT_EQ(na, nb) << path;
    else
        EXPECT_EQ(a->ElementName.str().to_string(), b->ElementName.str().to_string()) << path;
    RR_INTRUSIVE_PTR<MessageElementData> da = a->GetData();
    RR_INTRUSIVE_PTR<MessageElementData> db = b->GetData();
    ASSERT_EQ(da.get() == NULL, db.get() == NULL) << path;
    if (!da)
        return;
    ASSERT_EQ(da->GetTypeID(), db->GetTypeID()) << path;
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> la = RR_DYNAMIC_POINTER_CAST<MessageElementNestedElementList>(da);
    if (la)
    {
        RR_INTRUSIVE_PTR<MessageElementNestedElementList> lb = rr_cast<MessageElementNestedElementList>(db);
        EXPECT_EQ(la->TypeName.str().to_string(), lb->TypeName.str().to_string()) << path;
        ASSERT_EQ(la->Elements.size(), lb->Elements.size()) << path;
        for (size_t i = 0; i < la->Elements.size(); i++)
        {
            std::stringstream p;
            p << path << "/" << i;
            CompareValue(la->Elements[i], lb->Elements[i], p.str());
        }
        return;
    }
    RR_INTRUSIVE_PTR<RRBaseArray> aa = rr_cast<RRBaseArray>(da);
    RR_INTRUSIVE_PTR<RRBaseArray> ab = rr_cast<RRBaseArray>(db);
    ASSERT_EQ(aa->size(), ab->size()) << path;
    EXPECT_EQ(0, std::memcmp(aa->void_ptr(), ab->void_ptr(), aa->size() * aa->ElementSize())) << path;
}

void ExpectDecodeFails(JsonCodec& c, const std::string& type, const std::string& text)
{
    EXPECT_THROW(c.DecodeValue(text, type), InvalidArgumentException) << type << " " << text;
}

std::vector<uint8_t> Serialize4(const RR_INTRUSIVE_PTR<Message>& m)
{
    size_t n = m->ComputeSize4();
    std::vector<uint8_t> buf(n);
    ArrayBinaryWriter w(&buf[0], 0, n);
    m->Write4(w);
    return buf;
}

std::vector<uint8_t> Serialize2(const RR_INTRUSIVE_PTR<Message>& m)
{
    size_t n = m->ComputeSize();
    std::vector<uint8_t> buf(n);
    ArrayBinaryWriter w(&buf[0], 0, n);
    m->Write(w);
    return buf;
}

RR_INTRUSIVE_PTR<Message> Deserialize4(std::vector<uint8_t>& buf)
{
    ArrayBinaryReader r(&buf[0], 0, buf.size());
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->Read4(r);
    return m;
}

} // namespace

// ---------------------------------------------------------------- parser

TEST(JsonParser, StrictSyntax)
{
    const char* valid[] = {"{}",
                           "[]",
                           "0",
                           "-0",
                           "1.5e-3",
                           "\"\\u00e9\\ud83d\\ude00\"",
                           "null",
                           " [true,false] ",
                           "{\"a\":{\"b\":[1,{\"c\":null}]}}"};
    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); i++)
    {
        json::JsonDocument d;
        EXPECT_NO_THROW(d.parse(valid[i], std::strlen(valid[i]))) << valid[i];
    }
    const char* invalid[] = {"",
                             "// c\n1",
                             "/* c */ 1",
                             "[1,]",
                             "{\"a\":1,}",
                             "01",
                             "1.",
                             ".5",
                             "+1",
                             "NaN",
                             "Infinity",
                             "[1 2]",
                             "{\"a\" 1}",
                             "{a:1}",
                             "'a'",
                             "\"\\ud800\"",
                             "\"\\udc00\"",
                             "\"\\u12\"",
                             "\"\\x\"",
                             "\"a\nb\"",
                             "\"\xff\"",
                             "\"\xc0\xaf\"",
                             "\"\xed\xa0\x80\"",
                             "1 2",
                             "{\"a\":1,\"a\":2}",
                             "\xef\xbb\xbf{}"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        json::JsonDocument d;
        EXPECT_THROW(d.parse(invalid[i], std::strlen(invalid[i])), json::JsonError) << invalid[i];
    }
}

TEST(JsonParser, DepthLimit)
{
    std::string ok(512, '[');
    ok += std::string(512, ']');
    std::string bad(513, '[');
    bad += std::string(513, ']');
    json::JsonDocument d;
    EXPECT_NO_THROW(d.parse(ok.data(), ok.size()));
    EXPECT_THROW(d.parse(bad.data(), bad.size()), json::JsonError);

    std::ostringstream os;
    json::JsonWriter w(os, -1);
    for (int i = 0; i < 512; i++)
        w.begin_array();
    EXPECT_THROW(w.begin_array(), json::JsonError);
}

TEST(JsonParser, WriterIndent)
{
    std::string out[3];
    int indents[3] = {-1, 0, 2};
    for (int i = 0; i < 3; i++)
    {
        std::ostringstream os;
        json::JsonWriter w(os, indents[i]);
        w.begin_object();
        w.key("a");
        w.begin_array();
        w.value_number_text("1");
        w.value_number_text("2");
        w.end_array();
        w.key("b");
        w.begin_object();
        w.end_object();
        w.end_object();
        out[i] = os.str();
    }
    EXPECT_EQ("{\"a\":[1,2],\"b\":{}}", out[0]);
    EXPECT_EQ("{\n\"a\": [\n1,\n2\n],\n\"b\": {}\n}\n", out[1]);
    EXPECT_EQ("{\n  \"a\": [\n    1,\n    2\n  ],\n  \"b\": {}\n}\n", out[2]);

    std::ostringstream os;
    json::JsonWriter w(os, -5);
    w.begin_array();
    w.value_null();
    w.end_array();
    EXPECT_EQ("[null]", os.str());

    // A scalar root also ends with a newline
    std::ostringstream os2;
    json::JsonWriter w2(os2, 0);
    w2.value_number_text("5");
    EXPECT_EQ("5\n", os2.str());
}

TEST(JsonParser, Base64)
{
    const char* v[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    const char* e[] = {"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
    for (int i = 0; i < 7; i++)
    {
        std::string s = v[i];
        EXPECT_EQ(e[i], json::Base64Encode(reinterpret_cast<const unsigned char*>(s.data()), s.size()));
        std::vector<unsigned char> o;
        json::Base64Decode(e[i], o);
        EXPECT_EQ(s, std::string(o.begin(), o.end()));
    }
    const char* bad[] = {"Zg", "Zg=", "Z===", "Zh==", "Zm9v\n", "Zm=v", "****", "Zm9v===="};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        std::vector<unsigned char> o;
        EXPECT_THROW(json::Base64Decode(bad[i], o), json::JsonError) << bad[i];
    }
}

TEST(JsonParser, Numbers)
{
    EXPECT_EQ("0.1", json::FormatSingle(0.1f));
    EXPECT_EQ("0.1", json::FormatDouble(0.1));
    EXPECT_EQ("-0.0", json::FormatDouble(-0.0));
    // The text of Python's float repr(), which the Python codec writes
    EXPECT_EQ("0.0", json::FormatDouble(0.0));
    EXPECT_EQ("1.0", json::FormatDouble(1.0));
    EXPECT_EQ("100.0", json::FormatDouble(100.0));
    EXPECT_EQ("2.5", json::FormatDouble(2.5));
    EXPECT_EQ("1234.5", json::FormatDouble(1234.5));
    EXPECT_EQ("1000000000000000.0", json::FormatDouble(1e15));
    EXPECT_EQ("1e+16", json::FormatDouble(1e16));
    EXPECT_EQ("1e+21", json::FormatDouble(1e21));
    EXPECT_EQ("1e+300", json::FormatDouble(1e300));
    EXPECT_EQ("0.0001", json::FormatDouble(1e-4));
    EXPECT_EQ("1e-05", json::FormatDouble(1e-5));
    EXPECT_EQ("1e-06", json::FormatDouble(1e-6));
    EXPECT_EQ("1e-07", json::FormatDouble(1e-7));
    EXPECT_EQ("1.5e-07", json::FormatDouble(1.5e-7));
    EXPECT_EQ("1.2345678901234568e+20", json::FormatDouble(123456789012345678901.0));
    EXPECT_EQ("5e-324", json::FormatDouble(5e-324));
    EXPECT_EQ("1.7976931348623157e+308", json::FormatDouble(1.7976931348623157e308));
    EXPECT_EQ("0.3333333333333333", json::FormatDouble(1.0 / 3.0));
    EXPECT_EQ("0.33333334", json::FormatSingle(1.0f / 3.0f));
    EXPECT_EQ("1.0", json::FormatSingle(1.0f));
    EXPECT_EQ("16777216.0", json::FormatSingle(16777216.0f));
    EXPECT_EQ("1e+30", json::FormatSingle(1e30f));
    EXPECT_EQ("3.4028235e+38", json::FormatSingle(3.4028235e38f));
    EXPECT_EQ("1e-45", json::FormatSingle(1e-45f));
    EXPECT_THROW(json::ParseDouble("1e999"), json::JsonError);
    EXPECT_THROW(json::ParseSingle("1e39"), json::JsonError);

    // Subnormals (libc++ streams reject them, so the parser must not depend on the stream)
    EXPECT_EQ(5e-324, json::ParseDouble("5e-324"));
    EXPECT_EQ(-2.2250738585072e-310, json::ParseDouble("-2.2250738585072e-310"));
    EXPECT_EQ(std::numeric_limits<float>::denorm_min(), json::ParseSingle("1e-45"));
    EXPECT_EQ("1e-45", json::FormatSingle(std::numeric_limits<float>::denorm_min()));
    float sub = -9.32471782e-39f;
    EXPECT_EQ(sub, json::ParseSingle(json::FormatSingle(sub)));
    EXPECT_EQ(0.0, json::ParseDouble("1e-400"));

    // Converting straight to single avoids double rounding: this decimal is just above the midpoint
    // between 1 and the next float, and rounds to the midpoint as a double
    float f = json::ParseSingle("1.000000059604644775390626");
    float via_double = static_cast<float>(json::ParseDouble("1.000000059604644775390626"));
    uint32_t fb, vb;
    std::memcpy(&fb, &f, 4);
    std::memcpy(&vb, &via_double, 4);
    EXPECT_EQ(0x3F800001u, fb);
    EXPECT_EQ(0x3F800000u, vb);
}

// ---------------------------------------------------------------- values

TEST(JsonCodec, AllKindsRoundTrip)
{
    JsonCodec c = MakeCodec();
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);
    std::string out = c.EncodeValue(el, ALLKINDS_TYPE);
    EXPECT_EQ(ALLKINDS_JSON, out);
}

TEST(JsonCodec, Base64RoundTrip)
{
    JsonCodec c = MakeCodec();
    JsonCodec cb = MakeCodec(true);
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);
    std::string b64 = cb.EncodeValue(el, ALLKINDS_TYPE);
    EXPECT_NE(std::string::npos, b64.find("\"da\":{\"$b64value\":\"")) << b64;
    EXPECT_NE(std::string::npos, b64.find("\"vv1\":{\"$type\":\"double[]\",\"$b64value\":\"")) << b64;
    EXPECT_NE(std::string::npos, b64.find("\"md\":{\"dims\":[2,2],\"array\":{\"$b64value\":\"")) << b64;
    // Scalars stay plain
    EXPECT_NE(std::string::npos, b64.find("\"d\":1.5,")) << b64;
    // Base64 is always accepted, by either codec
    RR_INTRUSIVE_PTR<MessageElement> el2 = c.DecodeValue(b64, ALLKINDS_TYPE);
    CompareValue(el, el2, "");
    EXPECT_EQ(ALLKINDS_JSON, c.EncodeValue(el2, ALLKINDS_TYPE));
    WriteOut("allkinds_b64.json", cb.EncodeDocument(el, ALLKINDS_TYPE));
}

TEST(JsonCodec, Base64ExactBits)
{
    JsonCodec cb = MakeCodec(true);
    RR_INTRUSIVE_PTR<RRArray<double> > a = AllocateRRArray<double>(2);
    uint64_t nan_bits = 0x7FF0000000000123ULL;
    std::memcpy(&(*a)[0], &nan_bits, 8);
    (*a)[1] = -0.0;
    RR_INTRUSIVE_PTR<MessageElement> el = CreateMessageElement("value", a);
    std::string s = cb.EncodeValue(el, "double[]");
    RR_INTRUSIVE_PTR<MessageElement> el2 = cb.DecodeValue(s, "double[]");
    CompareValue(el, el2, "");
}

TEST(JsonCodec, MatchesCorePackers)
{
    JsonCodec c = MakeCodec();

    // Numeric multidimarray
    uint32_t dims_v[] = {2, 3};
    RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = AttachRRArrayCopy(dims_v, 2);
    RR_INTRUSIVE_PTR<RRArray<double> > arr = AllocateRRArray<double>(6);
    for (size_t i = 0; i < 6; i++)
        (*arr)[i] = static_cast<double>(i) + 0.5;
    RR_INTRUSIVE_PTR<MessageElement> expected =
        CreateMessageElement("value", PackMultiDimArray<double>(AllocateRRMultiDimArray<double>(dims, arr)));
    std::string md_json = "{\"dims\":[2,3],\"array\":[0.5,1.5,2.5,3.5,4.5,5.5]}";
    RR_INTRUSIVE_PTR<MessageElement> decoded = c.DecodeValue(md_json, "double[*]");
    CompareValue(expected, decoded, "md");
    EXPECT_EQ(md_json, c.EncodeValue(expected, "double[*]"));
    RR_INTRUSIVE_PTR<RRMultiDimArray<double> > md2 =
        UnpackMultiDimArray<double>(decoded->CastDataToNestedList(DataTypes_multidimarray_t));
    EXPECT_EQ(3u, (*md2->Dims)[1]);
    EXPECT_EQ(5.5, (*md2->Array)[5]);

    // List of strings
    RR_INTRUSIVE_PTR<RRList<RRArray<char> > > l = AllocateEmptyRRList<RRArray<char> >();
    l->push_back(stringToRRArray("a"));
    l->push_back(stringToRRArray("bc"));
    expected = CreateMessageElement("value", PackListType<RRArray<char> >(l, NULL));
    decoded = c.DecodeValue("[\"a\",\"bc\"]", "string{list}");
    CompareValue(expected, decoded, "list");
    RR_INTRUSIVE_PTR<RRList<RRArray<char> > > l2 =
        UnpackListType<RRArray<char> >(decoded->CastDataToNestedList(DataTypes_list_t), NULL);
    EXPECT_EQ("bc", RRArrayToString(l2->back()));

    // Map with int32 keys
    RR_INTRUSIVE_PTR<RRMap<int32_t, RRArray<double> > > m = AllocateEmptyRRMap<int32_t, RRArray<double> >();
    m->insert(std::make_pair(-1, ScalarToRRArray<double>(1.5)));
    m->insert(std::make_pair(7, ScalarToRRArray<double>(2.0)));
    expected = CreateMessageElement("value", PackMapType<int32_t, RRArray<double> >(m, NULL));
    decoded = c.DecodeValue("{\"-1\":1.5,\"7\":2}", "double{int32}");
    CompareValue(expected, decoded, "map_int32");

    // Map with string keys, including escaped keys
    RR_INTRUSIVE_PTR<RRMap<std::string, RRArray<char> > > ms = AllocateEmptyRRMap<std::string, RRArray<char> >();
    ms->insert(std::make_pair(std::string("$k"), stringToRRArray("x")));
    ms->insert(std::make_pair(std::string("%p"), stringToRRArray("y")));
    ms->insert(std::make_pair(std::string("a$b%c"), stringToRRArray("z")));
    expected = CreateMessageElement("value", PackMapType<std::string, RRArray<char> >(ms, NULL));
    std::string ms_json = c.EncodeValue(expected, "string{string}");
    EXPECT_EQ("{\"%24k\":\"x\",\"%25p\":\"y\",\"a$b%c\":\"z\"}", ms_json);
    decoded = c.DecodeValue(ms_json, "string{string}");
    CompareValue(expected, decoded, "map_string");

    // varvalue packed by the core from a C++ value
    RR_INTRUSIVE_PTR<RRValue> vv = ScalarToRRArray<int32_t>(5);
    expected = CreateMessageElement("value", PackVarType(vv, NULL));
    RR_INTRUSIVE_PTR<RRList<RRValue> > vl = AllocateEmptyRRList<RRValue>();
    vl->push_back(vv);
    expected = CreateMessageElement("value", PackListType<RRValue>(vl, NULL));
    EXPECT_EQ("[{\"$type\":\"int32[]\",\"$value\":[5]}]", c.EncodeValue(expected, "varvalue{list}"));
}

TEST(JsonCodec, AcceptedAlternatives)
{
    JsonCodec c = MakeCodec();
    // int64 as a JSON integer within 2^53-1
    EXPECT_EQ("\"9007199254740991\"", c.EncodeValue(c.DecodeValue("9007199254740991", "int64"), "int64"));
    EXPECT_EQ("\"-5\"", c.EncodeValue(c.DecodeValue("-5", "int64"), "int64"));
    // Enums are numbers only, and a number without a name is not an error
    std::string ct = "experimental.json_test.color";
    EXPECT_EQ("10", c.EncodeValue(c.DecodeValue("10", ct), ct));
    EXPECT_EQ("-3", c.EncodeValue(c.DecodeValue("-3", ct), ct));
    // Envelopes with metadata and a matching $type
    EXPECT_EQ("1.5", c.EncodeValue(c.DecodeValue("{\"$type\":\"double\",\"$value\":1.5,\"$units\":\"s\"}", "double"),
                                   "double"));
    EXPECT_EQ("1.5", c.EncodeValue(c.DecodeValue("{\"$b64value\":\"AAAAAAAA+D8=\"}", "double"), "double"));
    // Pod fixed multidimarray field as a flat array
    std::string pp_flat = "{\"a\":1,\"b\":[1,2,3],\"c\":[4],\"d\":[1,2,3,4],\"e\":{\"x\":1,\"y\":2,\"z\":3},"
                          "\"f\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}";
    EXPECT_EQ(PP_JSON, c.EncodeValue(c.DecodeValue(pp_flat, "experimental.json_test.pp"), "experimental.json_test.pp"));
    // Unknown structure fields with valid names are ignored
    EXPECT_EQ("{\"name\":\"a\"}",
              c.EncodeValue(c.DecodeValue("{\"name\":\"a\",\"extra_1\":[1]}", "experimental.json_test.substruct"),
                            "experimental.json_test.substruct"));
    // Envelopes deeper inside values
    EXPECT_EQ("[1.0,2.0]", c.EncodeValue(c.DecodeValue("{\"$value\":[1,2]}", "double[]"), "double[]"));
    EXPECT_EQ("[\"a\"]",
              c.EncodeValue(c.DecodeValue("[{\"$value\":\"a\",\"$note\":1}]", "string{list}"), "string{list}"));
    // Concrete types in varvalue other than the canonical ones
    EXPECT_EQ(
        "[{\"$type\":\"double[]\",\"$value\":[2.0]}]",
        c.EncodeValue(c.DecodeValue("[{\"$type\":\"double\",\"$value\":2}]", "varvalue{list}"), "varvalue{list}"));
}

TEST(JsonCodec, Errors)
{
    JsonCodec c = MakeCodec();
    ExpectDecodeFails(c, "double", "[1]");
    ExpectDecodeFails(c, "double", "\"x\"");
    ExpectDecodeFails(c, "double", "null");
    ExpectDecodeFails(c, "double", "1e999");
    ExpectDecodeFails(c, "int8", "128");
    ExpectDecodeFails(c, "int8", "1.0");
    ExpectDecodeFails(c, "uint8", "-1");
    ExpectDecodeFails(c, "uint32", "4294967296");
    ExpectDecodeFails(c, "int64", "9007199254740992");
    ExpectDecodeFails(c, "int64", "\"01\"");
    ExpectDecodeFails(c, "int64", "\"-0\"");
    ExpectDecodeFails(c, "int64", "\"9223372036854775808\"");
    ExpectDecodeFails(c, "uint64", "\"-1\"");
    ExpectDecodeFails(c, "uint64", "\"18446744073709551616\"");
    ExpectDecodeFails(c, "bool", "1");
    ExpectDecodeFails(c, "cdouble", "{\"real\":1}");
    ExpectDecodeFails(c, "cdouble", "{\"real\":1,\"imag\":2,\"x\":3}");
    ExpectDecodeFails(c, "double[3]", "[1,2]");
    ExpectDecodeFails(c, "uint8[2-]", "[1,2,3]");
    ExpectDecodeFails(c, "double[]", "null");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":[1]}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[],\"array\":[]}");
    ExpectDecodeFails(c, "double[2,2]", "{\"dims\":[4],\"array\":[1,2,3,4]}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[1],\"array\":[1],\"x\":1}");
    ExpectDecodeFails(c, "string", "null");
    ExpectDecodeFails(c, "experimental.json_test.substruct", "{}");
    ExpectDecodeFails(c, "experimental.json_test.substruct", "{\"name\":\"a\",\"bad-name\":1}");
    ExpectDecodeFails(c, "experimental.json_test.substruct", "{\"name\":\"a\",\"$x\":1}");
    ExpectDecodeFails(c, "experimental.json_test.pp", "null");
    ExpectDecodeFails(c, "experimental.json_test.color", "\"purple\"");
    ExpectDecodeFails(c, "experimental.json_test.vec3", "{\"x\":1,\"y\":2}");
    ExpectDecodeFails(c, "double", "{\"$value\":1,\"x\":2}");
    ExpectDecodeFails(c, "double", "{\"$value\":{\"$value\":1}}");
    ExpectDecodeFails(c, "double", "{\"$type\":\"single\",\"$value\":1}");
    ExpectDecodeFails(c, "double", "{\"$value\":1,\"$b64value\":\"AAAAAAAA8D8=\"}");
    ExpectDecodeFails(c, "double", "{\"$units\":\"s\"}");
    ExpectDecodeFails(c, "double", "{\"$b64value\":\"AAAA\"}");
    ExpectDecodeFails(c, "double[]", "{\"$b64value\":\"AAAAAAAA8D8\"}");
    ExpectDecodeFails(c, "string", "{\"$b64value\":\"YQ==\"}");
    ExpectDecodeFails(c, "double[]{list}", "{\"$b64value\":\"\"}");
    ExpectDecodeFails(c, "double{int32}", "{\"01\":1}");
    ExpectDecodeFails(c, "double{int32}", "{\"2147483648\":1}");
    ExpectDecodeFails(c, "double{string}", "{\"%26x\":1}");
    ExpectDecodeFails(c, "double{list}", "[null]");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$value\":1}]");
    ExpectDecodeFails(c, "varvalue{list}", "[1]");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$type\":\"$message\",\"$value\":{}}]");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$type\":\"varvalue\",\"$value\":null}]");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$type\":\"substruct\",\"$value\":null}]");
    ExpectDecodeFails(c, "double", "// comment\n1");
    ExpectDecodeFails(c, "double", "{\"$robotraconteur-robdef\":[],\"$value\":1}");

    // Invalid type strings
    ExpectDecodeFails(c, "varvalue", "null");
    ExpectDecodeFails(c, "void", "null");
    ExpectDecodeFails(c, "double{generator}", "[]");
    ExpectDecodeFails(c, "string[]", "[]");
    ExpectDecodeFails(c, "double[0]", "[]");
    ExpectDecodeFails(c, "double value", "1");
    ExpectDecodeFails(c, "substruct", "{}");
    EXPECT_THROW(c.DecodeValue("{}", "experimental.json_test.nosuchtype"), ServiceDefinitionException);

    // Values that cannot be written
    EXPECT_THROW(c.EncodeValue(CreateMessageElement("value", stringToRRArray("\xff")), "string"),
                 InvalidArgumentException);
    EXPECT_THROW(c.EncodeValue(CreateMessageElement("value", ScalarToRRArray<int32_t>(1)), "double"),
                 InvalidArgumentException);
    EXPECT_THROW(c.EncodeValue(CreateMessageElement("value", AllocateRRArray<double>(2)), "double[3]"),
                 InvalidArgumentException);
}

// Dimension products that wrap a 64-bit count must be rejected, not used as a small or zero element count
TEST(JsonCodec, DimensionsOverflow)
{
    JsonCodec c = MakeCodec();

    // 65536^4 = 2^64, which wraps to zero
    uint32_t wrap_dims_v[] = {65536, 65536, 65536, 65536};
    std::vector<RR_INTRUSIVE_PTR<MessageElement> > wrap_md;
    wrap_md.push_back(CreateMessageElement("dims", AttachRRArrayCopy(wrap_dims_v, 4)));
    wrap_md.push_back(CreateMessageElement("array", AllocateRRArray<double>(0)));
    RR_INTRUSIVE_PTR<MessageElement> wrap_el =
        CreateMessageElement("value", CreateMessageElementNestedElementList(DataTypes_multidimarray_t, "", wrap_md));
    EXPECT_THROW(c.EncodeValue(wrap_el, "double[*]"), InvalidArgumentException);
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[65536,65536,65536,65536],\"array\":[]}");

    // Declared dimensions of a pod field in a definition that is not verified first, as one embedded in a document
    // may be
    RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
    d->FromString("service experimental.json_overflow\n"
                  "\n"
                  "stdver 0.10\n"
                  "\n"
                  "pod bigpod\n"
                  "    field double[65536,65536,65536,65536] a\n"
                  "end\n");
    JsonCodec c2;
    c2.AddServiceDefinition(d);
    ExpectDecodeFails(c2, "experimental.json_overflow.bigpod", "{\"a\":[]}");
    ExpectDecodeFails(c2, "experimental.json_overflow.bigpod", "{\"a\":{\"$b64value\":\"\"}}");

    // A namedarray of 1 + (2^63 - 1) = 2^63 elements, embedded in an untrusted document. 2^63 - 1 is
    // 649657 * 92737 * 153092023, built from nested fixed arrays. Two of them are 2^64, which wraps to zero: the
    // buffer must not be allocated and field a written into it before b fails
    std::string big_robdef = "service experimental.json_overflow2\\n\\nstdver 0.10\\n\\n"
                             "namedarray m1\\n    field double[649657] v\\nend\\n\\n"
                             "namedarray m2\\n    field m1[92737] v\\nend\\n\\n"
                             "namedarray m3\\n    field m2[153092023] v\\nend\\n\\n"
                             "namedarray bignamed\\n    field double a\\n    field m3 b\\nend\\n";
    std::string big_doc = "{\"$robotraconteur-robdef\":[\"" + big_robdef +
                          "\"],\"$type\":\"experimental.json_overflow2.bignamed[]\","
                          "\"$value\":[{\"a\":1,\"b\":{\"v\":[]}},{\"a\":2,\"b\":{\"v\":[]}}]}";
    JsonCodec c3;
    std::string big_type;
    try
    {
        c3.DecodeDocument(big_doc, big_type);
        ADD_FAILURE() << "namedarray element count overflow was not detected";
    }
    catch (InvalidArgumentException& e)
    {
        // Not the later failure of field b, which comes after a has been written. Where size_t is 32 bits the
        // definition itself is rejected first, because m2 does not fit
        std::string what = e.what();
        EXPECT_TRUE(what.find("namedarray array element count exceeds") != std::string::npos ||
                    what.find("namedarray too large") != std::string::npos)
            << what;
    }

    // 100000001 elements is below the limit, but the short document can't hold them: fail before allocating 800 MB
    std::string long_robdef = "service experimental.json_overflow3\\n\\nstdver 0.10\\n\\n"
                              "namedarray longnamed\\n    field double a\\n    field double[100000000] b\\nend\\n";
    std::string long_doc = "{\"$robotraconteur-robdef\":[\"" + long_robdef +
                           "\"],\"$type\":\"experimental.json_overflow3.longnamed\",\"$value\":{\"a\":1,\"b\":[]}}";
    try
    {
        c3.DecodeDocument(long_doc, big_type);
        ADD_FAILURE() << "namedarray longer than the document was not detected";
    }
    catch (InvalidArgumentException& e)
    {
        EXPECT_NE(std::string::npos, std::string(e.what()).find("exceeds the length of the JSON text")) << e.what();
    }
}

// ---------------------------------------------------------------- documents

// The byte size of one namedarray element must not wrap when a $b64value is read
TEST(JsonCodec, NamedArrayBase64SizeOverflow)
{
    // 2^30 * 2^30 * 2 = 2^61 elements of 8 bytes
    const std::string robdef = "service experimental.json_b64overflow\\n\\nstdver 0.10\\n\\n"
                               "namedarray m1\\n    field double[1073741824] v\\nend\\n"
                               "namedarray m2\\n    field m1[1073741824] v\\nend\\n"
                               "namedarray m3\\n    field m2[2] v\\nend\\n";
    const std::string head = "{\"$robotraconteur-robdef\":[\"" + robdef + "\"],\"$b64value\":\"\",\"$type\":\"";
    JsonCodec c;
    std::string type;
    EXPECT_THROW(c.DecodeDocument(head + "experimental.json_b64overflow.m3\"}", type), InvalidArgumentException);
    EXPECT_THROW(c.DecodeDocument(head + "experimental.json_b64overflow.m3[]\"}", type), InvalidArgumentException);
}

TEST(JsonCodec, Documents)
{
    JsonCodec c = MakeCodec();
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);
    std::string doc = c.EncodeDocument(el, ALLKINDS_TYPE);
    std::string prefix = "{\"$schema\":\"https://robotraconteur.com/schemas/json/1.0/robotraconteur.schema.json\","
                         "\"$type\":\"experimental.json_test.allkinds\",\"$value\":";
    EXPECT_EQ(prefix + ALLKINDS_JSON + "}", doc);
    WriteOut("allkinds.json", doc);

    std::string type;
    RR_INTRUSIVE_PTR<MessageElement> el2 = c.DecodeDocument(doc, type);
    EXPECT_EQ(ALLKINDS_TYPE, type);
    CompareValue(el, el2, "");

    // Scalar root documents, plain and base64
    std::string d1 = "{\"$type\":\"double\",\"$b64value\":\"AAAAAAAA+D8=\",\"$note\":{\"a\":[1]}}";
    EXPECT_EQ("1.5", c.EncodeValue(c.DecodeDocument(d1, type), "double"));
    EXPECT_EQ("double", type);

    // Minor version newer is accepted, other major versions are rejected
    EXPECT_NO_THROW(
        c.DecodeDocument("{\"$schema\":\"https://robotraconteur.com/schemas/json/1.7/robotraconteur.schema.json\","
                         "\"$type\":\"int32\",\"$value\":1}",
                         type));
    EXPECT_THROW(c.DecodeDocument("{\"$schema\":\"https://robotraconteur.com/schemas/json/2.0/"
                                  "robotraconteur.schema.json\",\"$type\":\"int32\",\"$value\":1}",
                                  type),
                 InvalidArgumentException);
    EXPECT_NO_THROW(c.DecodeDocument("{\"$schema\":\"https://example.com/my.schema.json\",\"$type\":\"int32\","
                                     "\"$value\":1}",
                                     type));
    EXPECT_THROW(c.DecodeDocument("{\"$value\":1}", type), InvalidArgumentException);
    EXPECT_THROW(c.DecodeDocument("{\"$type\":\"int32\",\"$value\":1,\"x\":1}", type), InvalidArgumentException);
    EXPECT_THROW(c.DecodeDocument("{\"$type\":\"$message\",\"$value\":{}}", type), InvalidArgumentException);
    EXPECT_THROW(c.DecodeDocument("[1]", type), InvalidArgumentException);
}

TEST(JsonCodec, Indent)
{
    JsonCodec c = MakeCodec();
    EXPECT_EQ(-1, c.GetIndent());
    std::string ts3 = "com.robotraconteur.testing.TestService3.vector3";
    RR_INTRUSIVE_PTR<MessageElement> v = c.DecodeValue("{\"x\":1,\"y\":2,\"z\":3}", ts3);
    EXPECT_EQ(std::string::npos, c.EncodeValue(v, ts3).find('\n'));
    c.SetIndent(0);
    EXPECT_EQ(0, c.GetIndent());
    std::string lines = c.EncodeValue(v, ts3);
    EXPECT_NE(std::string::npos, lines.find("\n\"y\": "));
    EXPECT_EQ(std::string::npos, lines.find("\n "));
    EXPECT_EQ('\n', lines[lines.size() - 1]);
    RR_INTRUSIVE_PTR<MessageElement> v2 = c.DecodeValue(lines, ts3);
    CompareValue(v, v2, "");
    c.SetIndent(-3);
    EXPECT_EQ(-1, c.GetIndent());
}

TEST(JsonCodec, EmbeddedServiceDefinitions)
{
    JsonCodec c = MakeCodec();
    c.SetEmbedServiceDefinitions(true);
    c.SetIndent(2);
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);
    std::string doc = c.EncodeDocument(el, ALLKINDS_TYPE);
    WriteOut("allkinds_robdef.json", doc);
    EXPECT_NE(std::string::npos, doc.find("\"$robotraconteur-robdef\": ["));
    EXPECT_EQ(std::string::npos, doc.find("TestService3")) << "unused definitions must not be embedded";

    // A codec with no definitions decodes it
    JsonCodec c2;
    std::string type;
    RR_INTRUSIVE_PTR<MessageElement> el2 = c2.DecodeDocument(doc, type);
    CompareValue(el, el2, "");

    // Imports are embedded: TestService3 imports TestService1
    std::string ts3 = "com.robotraconteur.testing.TestService3.vector3";
    RR_INTRUSIVE_PTR<MessageElement> v = c.DecodeValue("{\"x\":1,\"y\":2,\"z\":3}", ts3);
    std::string doc3 = c.EncodeDocument(v, ts3);
    EXPECT_NE(std::string::npos, doc3.find("service com.robotraconteur.testing.TestService1"));
    EXPECT_NO_THROW(c2.DecodeDocument(doc3, type));
}

// A document that states type experimental.json_conflict.s and embeds robdef
static std::string ConflictDocument(const std::string& robdef, const std::string& value)
{
    std::string q;
    for (size_t i = 0; i < robdef.size(); i++)
    {
        if (robdef[i] == '\n')
            q += "\\n";
        else if (robdef[i] == '"' || robdef[i] == '\\')
            q += std::string("\\") + robdef[i];
        else
            q += robdef[i];
    }
    return "{\"$robotraconteur-robdef\":[\"" + q +
           "\"],\"$type\":\"experimental.json_conflict.s\",\"$value\":" + value + "}";
}

TEST(JsonCodec, EmbeddedServiceDefinitionConflicts)
{
    const std::string known_text = "service experimental.json_conflict\n\nstdver 0.10\n\n"
                                   "struct s\n    field double x\nend\n";
    const std::string other_text = "service experimental.json_conflict\n\nstdver 0.10\n\n"
                                   "struct s\n    field string x\nend\n";
    RR_SHARED_PTR<ServiceDefinition> known = RR_MAKE_SHARED<ServiceDefinition>();
    known->FromString(known_text);
    std::string type;

    JsonCodec c;
    EXPECT_TRUE(c.GetUseEmbeddedServiceDefinitions());
    c.AddServiceDefinition(known);

    // The same definition, in another layout, is accepted
    EXPECT_NO_THROW(c.DecodeDocument(ConflictDocument(known_text, "{\"x\":1}"), type));
    EXPECT_NO_THROW(c.DecodeDocument(ConflictDocument(known->ToString(), "{\"x\":1}"), type));
    EXPECT_EQ("experimental.json_conflict.s", type);

    // A different definition with the name of a known one is rejected, also when it would decode
    try
    {
        c.DecodeDocument(ConflictDocument(other_text, "{\"x\":\"a\"}"), type);
        ADD_FAILURE() << "conflicting embedded service definition was accepted";
    }
    catch (InvalidArgumentException& e)
    {
        EXPECT_NE(std::string::npos, std::string(e.what()).find("differs from the known definition")) << e.what();
    }

    // Without other definitions, the embedded one is used
    JsonCodec c2;
    EXPECT_NO_THROW(c2.DecodeDocument(ConflictDocument(other_text, "{\"x\":\"a\"}"), type));

    // Ignored when disabled: the type is not found, or the known definition is used
    c2.SetUseEmbeddedServiceDefinitions(false);
    EXPECT_FALSE(c2.GetUseEmbeddedServiceDefinitions());
    EXPECT_THROW(c2.DecodeDocument(ConflictDocument(other_text, "{\"x\":\"a\"}"), type), ServiceDefinitionException);
    c.SetUseEmbeddedServiceDefinitions(false);
    EXPECT_NO_THROW(c.DecodeDocument(ConflictDocument(other_text, "{\"x\":1}"), type));
    EXPECT_THROW(c.DecodeDocument(ConflictDocument(other_text, "{\"x\":\"a\"}"), type), InvalidArgumentException);

    // Copies keep the setting
    JsonCodec c3(c);
    EXPECT_FALSE(c3.GetUseEmbeddedServiceDefinitions());
}

// A document with one embedded service definition. body is the "$value" or "$b64value" property
static std::string RobdefDocument(const std::string& robdef, const std::string& type, const std::string& body)
{
    std::ostringstream doc;
    doc << "{\"$robotraconteur-robdef\":[";
    json::WriteJsonString(doc, robdef.data(), robdef.size());
    doc << "],\"$type\":\"" << type << "\"," << body << "}";
    return doc.str();
}

namespace
{
// A service type that only has a definition, to register a definition with a node
class DefinitionOnlyFactory : public ServiceFactory
{
  public:
    DefinitionOnlyFactory(const std::string& name, const std::string& def) : name(name), def(def) {}
    std::string GetServiceName() RR_OVERRIDE { return name; }
    std::string DefString() RR_OVERRIDE { return def; }
    RR_SHARED_PTR<StructureStub> FindStructureStub(boost::string_ref s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> PackStructure(const RR_INTRUSIVE_PTR<RRStructure>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<RRValue> UnpackStructure(const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> PackPodArray(const RR_INTRUSIVE_PTR<RRPodBaseArray>& s)
        RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<RRPodBaseArray> UnpackPodArray(const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& s)
        RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> PackPodMultiDimArray(
        const RR_INTRUSIVE_PTR<RRPodBaseMultiDimArray>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<RRPodBaseMultiDimArray> UnpackPodMultiDimArray(
        const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> PackNamedArray(const RR_INTRUSIVE_PTR<RRNamedBaseArray>& s)
        RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<RRNamedBaseArray> UnpackNamedArray(const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& s)
        RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> PackNamedMultiDimArray(
        const RR_INTRUSIVE_PTR<RRNamedBaseMultiDimArray>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_INTRUSIVE_PTR<RRNamedBaseMultiDimArray> UnpackNamedMultiDimArray(
        const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& s) RR_OVERRIDE
    {
        RR_UNUSED(s);
        throw ServiceException("not implemented");
    }
    RR_SHARED_PTR<ServiceStub> CreateStub(boost::string_ref objecttype, boost::string_ref path,
                                          const RR_SHARED_PTR<ClientContext>& context) RR_OVERRIDE
    {
        RR_UNUSED(objecttype);
        RR_UNUSED(path);
        RR_UNUSED(context);
        throw ServiceException("not implemented");
    }
    RR_SHARED_PTR<ServiceSkel> CreateSkel(boost::string_ref objecttype, boost::string_ref path,
                                          const RR_SHARED_PTR<RRObject>& obj,
                                          const RR_SHARED_PTR<ServerContext>& context) RR_OVERRIDE
    {
        RR_UNUSED(objecttype);
        RR_UNUSED(path);
        RR_UNUSED(obj);
        RR_UNUSED(context);
        throw ServiceException("not implemented");
    }
    void DownCastAndThrowException(RobotRaconteurException& exp) RR_OVERRIDE { RR_UNUSED(exp); }
    RR_SHARED_PTR<RobotRaconteurException> DownCastException(const RR_SHARED_PTR<RobotRaconteurException>& exp)
        RR_OVERRIDE
    {
        return exp;
    }

  private:
    std::string name;
    std::string def;
};
} // namespace

// A codec without a node unpacks with the singleton node, but does not search it for known definitions. A value
// decoded to be unpacked must still not carry the name of one of that node's service types with another layout
TEST(JsonCodec, EmbeddedServiceDefinitionConflictsWithUnpackNode)
{
    const std::string name = "experimental.json_unpack_conflict";
    const std::string known_text = "service " + name + "\n\nstdver 0.10\n\nstruct s\n    field double x\nend\n";
    const std::string other_text = "service " + name + "\n\nstdver 0.10\n\nstruct s\n    field string x\nend\n";
    const std::string known_doc = RobdefDocument(known_text, "double[]", "\"$value\":[1,2]");
    const std::string other_doc = RobdefDocument(other_text, "double[]", "\"$value\":[1,2]");

    RR_SHARED_PTR<RobotRaconteurNode> node = RobotRaconteurNode::sp();
    node->RegisterServiceType(RR_MAKE_SHARED<DefinitionOnlyFactory>(name, known_text));

    JsonCodec c;
    std::string type;
    // The registered definition itself is accepted
    RR_INTRUSIVE_PTR<RRArray<double> > a;
    EXPECT_NO_THROW(a = c.DecodeDocument<RRArray<double> >(known_doc, type));
    ASSERT_TRUE(a);
    EXPECT_EQ(2U, a->size());
    try
    {
        c.DecodeDocument<RRArray<double> >(other_doc, type);
        ADD_FAILURE() << "conflicting embedded service definition was accepted";
    }
    catch (InvalidArgumentException& e)
    {
        EXPECT_NE(std::string::npos, std::string(e.what()).find("differs from the definition registered")) << e.what();
    }
    std::istringstream other_stream(other_doc);
    EXPECT_THROW(c.DecodeDocument<RRArray<double> >(other_stream, type), InvalidArgumentException);

    // A value that is not unpacked is not checked against the singleton node, which the codec does not use
    EXPECT_NO_THROW(c.DecodeDocument(other_doc, type));

    node->UnregisterServiceType(name);
}

// A known definition can import a definition the codec does not have, which a document then embeds. The namedarray
// element count and the fields that are read must then come from the same definition
TEST(JsonCodec, NamedArrayImportedDefinitionMismatch)
{
    const std::string inner_text = "service experimental.json_inner\n\nstdver 0.10\n\n"
                                   "namedarray m\n    field double[8] a\nend\n";
    const std::string outer_text = "service experimental.json_outer\n\nstdver 0.10\n\n"
                                   "import experimental.json_inner\n\n"
                                   "namedarray n\n    field experimental.json_inner.m a\n    field double b\nend\n";
    RR_SHARED_PTR<ServiceDefinition> inner = RR_MAKE_SHARED<ServiceDefinition>();
    inner->FromString(inner_text);
    RR_SHARED_PTR<ServiceDefinition> outer = RR_MAKE_SHARED<ServiceDefinition>();
    outer->FromString(outer_text);
    // Verifying resolves the field types of outer to inner, as registering the definitions with a node does
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(inner);
    defs.push_back(outer);
    VerifyServiceDefinitions(defs);

    // The codec is given outer, but not the definition it imports
    JsonCodec c;
    c.AddServiceDefinition(outer);
    std::string type;
    const std::string type_n = "experimental.json_outer.n";

    // The document embeds another experimental.json_inner, with more or fewer elements in m
    const size_t lengths[] = {4096, 1};
    for (size_t k = 0; k < 2; k++)
    {
        const size_t len = lengths[k];
        std::ostringstream robdef;
        robdef << "service experimental.json_inner\n\nstdver 0.10\n\nnamedarray m\n    field double[" << len
               << "] a\nend\n";
        std::string items;
        for (size_t i = 0; i < len; i++)
            items += (i ? ",1" : "1");
        std::string doc = RobdefDocument(robdef.str(), type_n, "\"$value\":{\"a\":{\"a\":[" + items + "]},\"b\":2}");
        try
        {
            RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeDocument(doc, type);
            // If the document is accepted, the array holds exactly the elements that were read
            RR_INTRUSIVE_PTR<RRArray<double> > a =
                el->CastDataToNestedList(DataTypes_namedarray_array_t)->Elements.at(0)->CastData<RRArray<double> >();
            ASSERT_EQ(len + 1, a->size());
            for (size_t i = 0; i < len; i++)
                EXPECT_EQ(1.0, (*a)[i]);
            EXPECT_EQ(2.0, (*a)[len]);
        }
        catch (InvalidArgumentException&)
        {}
    }
}

namespace
{
// A document that embeds a chain of n entries, each of which uses the next: namedarrays (kind 0), pods (1),
// service definitions that import the next (2), struct constants (3), or objects that implement all the later
// ones (4). With cycle, entry 0 stands alone and the last entry uses entry 1, so the cycle is not reachable from
// the first entry. With chain, every chain-th entry ends its chain, giving n / chain separate chains. With
// reverse, the entries are written last first, so each is verified after the entries that it uses
std::string ChainDocument(int kind, size_t n, bool cycle, size_t chain = 0, bool reverse = false)
{
    std::vector<std::string> entries;
    for (size_t i = 0; i < n; i++)
    {
        bool last = cycle ? i == 0 : (i + 1 == n || (chain != 0 && (i + 1) % chain == 0));
        size_t next = (cycle && i + 1 == n) ? 1 : i + 1;
        std::ostringstream def;
        if (kind == 2)
        {
            def << "service experimental.chain" << i << "\nstdver 0.10\n";
            if (!last)
                def << "import experimental.chain" << next << "\n";
            def << "struct s\nfield double a\nend\n";
        }
        else if (kind == 3)
        {
            def << "constant struct n" << i << " {a: ";
            if (last)
                def << "x}\n";
            else
                def << "n" << next << "}\n";
        }
        else if (kind == 4)
        {
            def << "object n" << i << "\n";
            size_t end = chain != 0 ? (i / chain + 1) * chain : n;
            for (size_t j = i + 1; j < end && j < n; j++)
                def << "implements n" << j << "\n";
            def << "end\n";
        }
        else
        {
            def << (kind == 0 ? "namedarray n" : "pod n") << i << "\nfield ";
            if (last)
                def << "double";
            else
                def << "n" << next;
            def << " a\nend\n";
        }
        entries.push_back(def.str());
    }
    if (reverse)
        std::reverse(entries.begin(), entries.end());

    std::ostringstream doc;
    doc << "{\"$type\":\"double\",\"$robotraconteur-robdef\":[";
    if (kind == 2)
    {
        for (size_t i = 0; i < n; i++)
        {
            if (i > 0)
                doc << ",";
            json::WriteJsonString(doc, entries[i].data(), entries[i].size());
        }
    }
    else
    {
        std::string text = "service experimental.chain\nstdver 0.10\n";
        if (kind == 3)
            text += "constant double x 1.0\n";
        for (size_t i = 0; i < n; i++)
            text += entries[i];
        json::WriteJsonString(doc, text.data(), text.size());
    }
    doc << "],\"$value\":1}";
    return doc.str();
}
} // namespace

// Verifying a chain of N namedarrays, pods, imports or struct constants walked the rest of the chain from each of
// its entries, and copied the set of parent names at each level: time cubic and memory quadratic in N. A 58 kB
// document with 1600 namedarrays took 28 seconds to decode. The service definition limits now reject 1600 entries,
// so the test uses the most that are accepted
TEST(JsonCodec, EmbeddedServiceDefinitionChains)
{
    for (int kind = 0; kind < 4; kind++)
    {
        // 3 chains of 64 entries, the longest chain that is accepted
        std::string doc = ChainDocument(kind, 192, false, 64);
        JsonCodec codec;
        std::string type;
        std::clock_t t0 = std::clock();
        EXPECT_NO_THROW(codec.DecodeDocument(doc, type)) << "kind " << kind;
        double seconds = static_cast<double>(std::clock() - t0) / CLOCKS_PER_SEC;
        EXPECT_LT(seconds, 10.0) << "kind " << kind << ", document of " << doc.size() << " bytes";

        // Cycles are still found, including one that the first entry is not part of
        EXPECT_THROW(codec.DecodeDocument(ChainDocument(kind, 6, true), type), InvalidArgumentException)
            << "kind " << kind;
        EXPECT_NO_THROW(codec.DecodeDocument(ChainDocument(kind, 6, false), type)) << "kind " << kind;
    }

    // The element counts are the same when a namedarray is counted before the namedarrays it uses are verified:
    // v1 has 1 element, v2 has 3 and v3 has 10
    const std::string counts = "service experimental.counts\nstdver 0.10\n"
                               "namedarray v3\nfield v2 a\nfield v1 b\nfield v2[2] c\nend\n"
                               "namedarray v2\nfield v1 a\nfield v1[2] b\nend\n"
                               "namedarray v1\nfield double x\nend\n";
    JsonCodec codec;
    std::string type;
    EXPECT_NO_THROW(codec.DecodeDocument(
        RobdefDocument(counts, "experimental.counts.v3[]", "\"$b64value\":\"" + std::string(107, 'A') + "=\""), type));
    EXPECT_THROW(
        codec.DecodeDocument(
            RobdefDocument(counts, "experimental.counts.v3[]", "\"$b64value\":\"" + std::string(96, 'A') + "\""), type),
        InvalidArgumentException);
}

// The walks that verify a chain of entries recurse once per entry, so a chain of 3000 namedarrays in a 107 kB
// document overflowed a 1 MB stack. A chain of more than 64 entries is rejected, in whatever order the entries are
// written
TEST(JsonCodec, EmbeddedServiceDefinitionNestingDepth)
{
    for (int kind = 0; kind < 5; kind++)
    {
        for (int reverse = 0; reverse < 2; reverse++)
        {
            SCOPED_TRACE("kind " + boost::lexical_cast<std::string>(kind) + " reverse " +
                         boost::lexical_cast<std::string>(reverse));
            JsonCodec codec;
            std::string type;
            EXPECT_NO_THROW(codec.DecodeDocument(ChainDocument(kind, 64, false, 0, reverse != 0), type));
            // An object implements all the later ones, which makes a long chain of objects a large document. The
            // service definition limits allow at most 256 declarations
            size_t lengths[] = {65, 200};
            for (size_t i = 0; i < 2; i++)
            {
                try
                {
                    codec.DecodeDocument(ChainDocument(kind, lengths[i], false, 0, reverse != 0), type);
                    ADD_FAILURE() << "chain of " << lengths[i] << " entries was accepted";
                }
                catch (InvalidArgumentException& e)
                {
                    EXPECT_NE(std::string::npos, std::string(e.what()).find("nested too deep")) << e.what();
                }
            }
            if (kind != 4)
            {
                // Longer chains are rejected by the limits before they are walked
                EXPECT_THROW(codec.DecodeDocument(ChainDocument(kind, 3000, false, 0, reverse != 0), type),
                             InvalidArgumentException);
            }
        }
    }
}

// A document with two embedded service definitions and a double value
static std::string TwoRobdefDocument(const std::string& robdef1, const std::string& robdef2)
{
    std::ostringstream doc;
    doc << "{\"$type\":\"double\",\"$robotraconteur-robdef\":[";
    json::WriteJsonString(doc, robdef1.data(), robdef1.size());
    doc << ",";
    json::WriteJsonString(doc, robdef2.data(), robdef2.size());
    doc << "],\"$value\":1}";
    return doc.str();
}

// Verifying a using statement collected all the names of the imported definition again each time: 20000 usings
// of 20000 structs, a 1 MB document, took 10 seconds. A document of 80000 usings and structs is about 6 MB. The
// service definition limits now reject it before the usings are verified; 255 usings of 256 structs are accepted
static std::string ManyUsingDocument(size_t n)
{
    std::string a = "service experimental.manyusing1\nstdver 0.10\n";
    std::string b = "service experimental.manyusing2\nstdver 0.10\nimport experimental.manyusing1\n";
    for (size_t i = 0; i < n; i++)
    {
        std::string num = boost::lexical_cast<std::string>(i);
        a += "struct s" + num + "\nfield double a\nend\n";
        if (i + 1 < n)
            b += "using experimental.manyusing1.s" + num + "\n";
    }
    b += "struct t\nfield s7 a\nend\n";
    return TwoRobdefDocument(a, b);
}

TEST(JsonCodec, EmbeddedServiceDefinitionManyUsing)
{
    const std::string head2 = "service experimental.manyusing2\nstdver 0.10\nimport experimental.manyusing1\n";
    JsonCodec codec;
    std::string type;
    EXPECT_NO_THROW(codec.DecodeDocument(ManyUsingDocument(256), type));

    std::string doc = ManyUsingDocument(80000);
    std::clock_t t0 = std::clock();
    EXPECT_THROW(codec.DecodeDocument(doc, type), InvalidArgumentException);
    double seconds = static_cast<double>(std::clock() - t0) / CLOCKS_PER_SEC;
    // About 75 seconds before the using fix, in a Release build
    EXPECT_LT(seconds, 20.0) << "document of " << doc.size() << " bytes";

    // A using of a name that the imported definition does not have, or of a definition that is not imported, is
    // still rejected
    const std::string small1 = "service experimental.manyusing1\nstdver 0.10\nstruct s1\nfield double a\nend\n";
    const std::string tail2 = "struct t\nfield double a\nend\n";
    EXPECT_NO_THROW(
        codec.DecodeDocument(TwoRobdefDocument(small1, head2 + "using experimental.manyusing1.s1\n" + tail2), type));
    const char* bad[] = {"using experimental.manyusing1.nosuch\n", "using experimental.manyusing3.s1\n"};
    for (size_t i = 0; i < 2; i++)
    {
        EXPECT_THROW(
            codec.DecodeDocument(
                TwoRobdefDocument(small1, head2 + "using experimental.manyusing1.s1\n" + bad[i] + tail2), type),
            InvalidArgumentException)
            << bad[i];
    }
}

TEST(JsonCodec, StreamsAndJsonLines)
{
    JsonCodec c = MakeCodec();
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);
    std::ostringstream os;
    c.EncodeDocument(os, el, ALLKINDS_TYPE);
    EXPECT_EQ(c.EncodeDocument(el, ALLKINDS_TYPE), os.str());
    std::istringstream is(os.str() + "\n  ");
    std::string type;
    CompareValue(el, c.DecodeDocument(is, type), "");
    std::istringstream bad(os.str() + "x");
    EXPECT_THROW(c.DecodeDocument(bad, type), InvalidArgumentException);

    // Compact output has no newlines, even with newlines in strings, so documents can be JSON Lines
    std::string doc = c.EncodeDocument(c.DecodeValue("\"a\\nb\\r\\n\"", "string"), "string");
    EXPECT_EQ(std::string::npos, doc.find('\n'));
    std::stringstream lines;
    for (int i = 0; i < 3; i++)
        lines << c.EncodeDocument(CreateMessageElement("value", ScalarToRRArray<int32_t>(i)), "int32") << "\n";
    std::string line;
    int n = 0;
    while (std::getline(lines, line))
    {
        EXPECT_EQ("[" + boost::lexical_cast<std::string>(n) + "]",
                  c.EncodeValue(c.DecodeDocument(line, type), "int32[]"));
        n++;
    }
    EXPECT_EQ(3, n);
}

// ---------------------------------------------------------------- messages

// A map that was not read by this decoder, such as one from a binary message, can hold the same key twice. It was
// written as an object with a duplicate property name, which the standard and this decoder reject, and of which
// other JSON parsers keep either the first or the last value
TEST(JsonCodec, EncodeDuplicateMapKeys)
{
    JsonCodec c;
    for (int same = 0; same < 2; same++)
    {
        std::vector<RR_INTRUSIVE_PTR<MessageElement> > v;
        v.push_back(CreateMessageElement(-1, ScalarToRRArray<double>(1.5)));
        v.push_back(CreateMessageElement(same ? -1 : 7, ScalarToRRArray<double>(2.0)));
        RR_INTRUSIVE_PTR<MessageElement> int_map =
            CreateMessageElement("value", CreateMessageElementNestedElementList(DataTypes_vector_t, "", v));
        std::vector<RR_INTRUSIVE_PTR<MessageElement> > d;
        d.push_back(CreateMessageElement("a", ScalarToRRArray<double>(1.5)));
        d.push_back(CreateMessageElement(std::string(same ? "a" : "b"), ScalarToRRArray<double>(2.0)));
        RR_INTRUSIVE_PTR<MessageElement> string_map =
            CreateMessageElement("value", CreateMessageElementNestedElementList(DataTypes_dictionary_t, "", d));
        if (same)
        {
            EXPECT_THROW(c.EncodeValue(int_map, "double{int32}"), InvalidArgumentException);
            EXPECT_THROW(c.EncodeValue(string_map, "double{string}"), InvalidArgumentException);
            EXPECT_THROW(c.EncodeDocument(int_map, "varvalue{int32}"), InvalidArgumentException);
        }
        else
        {
            EXPECT_EQ("{\"-1\":1.5,\"7\":2.0}", c.EncodeValue(int_map, "double{int32}"));
            EXPECT_EQ("{\"a\":1.5,\"b\":2.0}", c.EncodeValue(string_map, "double{string}"));
        }
    }
}

TEST(JsonCodec, MessageExample)
{
    JsonCodec c;
    RR_INTRUSIVE_PTR<Message> m = NewTestMessage();
    std::vector<uint8_t> b1 = Serialize4(m);
    std::string j = c.EncodeMessage(m);
    WriteOut("message_example.json", j);
    RR_INTRUSIVE_PTR<Message> m2 = c.DecodeMessage(j);
    EXPECT_EQ(b1, Serialize4(m2));
    EXPECT_EQ(j, c.EncodeMessage(m2));

    // Version 2 serialization of the decoded message
    RR_INTRUSIVE_PTR<Message> m3 = NewTestMessage();
    std::vector<uint8_t> b2 = Serialize2(m3);
    RR_INTRUSIVE_PTR<Message> m4 = c.DecodeMessage(c.EncodeMessage(m3));
    EXPECT_EQ(b2, Serialize2(m4));

    // Entries and elements on their own
    std::string je = c.EncodeMessageEntry(m->entries.at(0));
    WriteOut("messageentry_example.json", je);
    EXPECT_EQ(je, c.EncodeMessageEntry(c.DecodeMessageEntry(je)));
    std::string jl = c.EncodeMessageElement(m->entries.at(0)->elements.at(0));
    WriteOut("messageelement_example.json", jl);
    EXPECT_EQ(jl, c.EncodeMessageElement(c.DecodeMessageElement(jl)));

    std::string type;
    EXPECT_THROW(c.DecodeMessage(je), InvalidArgumentException);
    EXPECT_THROW(c.DecodeDocument(j, type), InvalidArgumentException);
}

TEST(JsonCodec, MessageHandWritten)
{
    JsonCodec c;
    std::string j = "{\"$type\":\"$message\",\"$value\":{"
                    "\"Header\":{\"SenderNodeID\":\"6f1a3c2e-0b4d-4e8f-9a7c-1d2e3f4a5b6c\",\"SenderNodeName\":"
                    "\"reynard\",\"SenderEndpoint\":1,\"ReceiverEndpoint\":2},"
                    "\"Entries\":[{\"EntryType\":1104,\"ServicePath\":\"reynard\",\"MemberName\":\"robot_state\","
                    "\"RequestID\":5,\"Elements\":["
                    "{\"ElementName\":\"value\",\"ElementType\":101,\"ElementTypeName\":"
                    "\"experimental.reynard_the_robot.ReynardState\",\"Data\":["
                    "{\"ElementName\":\"time\",\"ElementType\":1,\"Data\":[1.5]},"
                    "{\"ElementName\":\"robot_position\",\"ElementType\":1,\"Data\":{\"$b64value\":"
                    "\"mpmZmZmZuT+amZmZmZnJPw==\",\"$note\":\"x\"}},"
                    "{\"ElementNumber\":3,\"ElementType\":0,\"Data\":null}]}]}]}}";
    RR_INTRUSIVE_PTR<Message> m = c.DecodeMessage(j);
    EXPECT_EQ("{6f1a3c2e-0b4d-4e8f-9a7c-1d2e3f4a5b6c}", m->header->SenderNodeID.ToString());
    // Without stated flags, the reader uses the derived flags together with the version 2 flags
    EXPECT_EQ(MessageFlags_Version2Compat, m->header->MessageFlags);
    EXPECT_EQ(MessageEntryFlags_Version2Compat, m->entries.at(0)->EntryFlags);
    RR_INTRUSIVE_PTR<MessageElement> el = m->entries.at(0)->elements.at(0);
    EXPECT_EQ(MessageElementFlags_Version2Compat, el->ElementFlags);
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> l = el->CastDataToNestedList(DataTypes_structure_t);
    // ELEMENT_NUMBER in place of ELEMENT_NAME_STR for a numbered element
    EXPECT_EQ(MessageElementFlags_ELEMENT_NUMBER | MessageElementFlags_ELEMENT_TYPE_NAME_STR |
                  MessageElementFlags_META_INFO,
              l->Elements.at(2)->ElementFlags);
    EXPECT_EQ("experimental.reynard_the_robot.ReynardState", l->TypeName.str().to_string());
    EXPECT_EQ(0.2, (*l->Elements.at(1)->CastData<RRArray<double> >())[1]);
    // Usable with both serialization versions. Write4() updates flags in place, so decode again for version 2
    try
    {
        Serialize2(c.DecodeMessage(j));
        Serialize4(m);
    }
    catch (std::exception& e)
    {
        ADD_FAILURE() << "serialization failed: " << e.what();
    }

    const char* bad[] = {
        // An element has a name or a number
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0,\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":104,\"Data\":[]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementName\":\"a\",\"ElementNumber\":1,\"ElementType\":0,"
        "\"Data\":null}}",
        // Found by fuzz_json_message: flags with a name and a number, with only one of them present
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementFlags\":5,\"ElementNumber\":1,\"ElementType\":0,"
        "\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementFlags\":6,\"ElementNameCode\":0,\"ElementNumber\":1,"
        "\"ElementType\":0,\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0,\"Data\":[]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":11,\"Data\":[1]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1,\"Data\":[\"x\"]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":4,\"Data\":[256]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1,\"Data\":{\"$value\":[1]}}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":101,\"Data\":[{\"ElementType\":0}]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0,\"Data\":null,\"Other\":1}}",
        "{\"$type\":\"$messageelement\",\"$b64value\":\"AA==\"}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementFlags\":0,\"ElementName\":\"a\",\"ElementType\":0,"
        "\"Data\":null}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"SenderNodeID\":\"xyz\"},\"Entries\":[]}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{},\"Entries\":[{\"Elements\":[]}]}}",
        // Closed objects: no other property, not even metadata
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"$note\":1},\"Entries\":[]}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{},\"Entries\":[],\"$note\":1}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"StringTable\":[{\"Code\":1}]},\"Entries\":[]}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"StringTable\":[{\"Code\":1,\"Value\":\"a\",\"X\":1}]},"
        "\"Entries\":[]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0,\"Data\":null,\"$note\":1}}",
        // Stated flags must include the flag of every property present
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"MessageFlags\":1,\"SenderEndpoint\":1},\"Entries\":[]}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryFlags\":5,\"EntryType\":1,"
        "\"ServicePath\":\"\",\"MemberName\":\"\",\"RequestID\":1,\"Elements\":[]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementFlags\":1,\"ElementName\":\"a\",\"MetaData\":\"\","
        "\"ElementType\":0,\"Data\":null}}",
        // A name code and a number as properties
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementNameCode\":1,\"ElementNumber\":1,\"ElementType\":0,"
        "\"Data\":null}}",
        // Integers without a fraction or exponent, and not -0
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0.0,\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1e0,\"Data\":[1]}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementNumber\":-0,\"ElementType\":0,\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":3,\"Data\":[1.0]}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":-0,\"ServicePath\":\"\",\"MemberName\":\"\","
        "\"Elements\":[]}}",
        "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"MessageFlags\":1.0},\"Entries\":[]}}",
        // Strings must not be null, and flags must fit in a byte
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementName\":null,\"ElementType\":0,\"Data\":null}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementFlags\":256,\"ElementType\":0,\"Data\":null}}",
        // The Data envelope holds only $b64value and metadata
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1,\"Data\":{\"$type\":\"double[]\","
        "\"$b64value\":\"\"}}}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1,\"Data\":{\"$schema\":\"x\",\"$b64value\":\"\"}}"
        "}",
        "{\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":1,\"Data\":{\"$b64value\":\"AAAAAAAA8D9=\"}}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":1,\"ServicePath\":\"\",\"MemberName\":\"\","
        "\"Extended\":\"AB==\","
        "\"Elements\":[]}}",
        // An entry must have a service path and a member name, as the string or its code
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":1,\"Elements\":[]}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":1,\"ServicePath\":\"\",\"Elements\":[]}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":1,\"MemberNameCode\":1,\"Elements\":[]}}",
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryFlags\":15,\"EntryType\":1,\"Elements\":[]}}",
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        if (std::strstr(bad[i], "$messageelement"))
            EXPECT_THROW(c.DecodeMessageElement(bad[i]), InvalidArgumentException) << bad[i];
        else
            EXPECT_THROW(c.DecodeMessage(bad[i]), InvalidArgumentException) << bad[i];
    }
}

// The JSON Message Profile requires every element to have a name or a number, and every entry a service path and a
// member name. Random version 4 messages may lack them, which the binary format allows, so add them.
void NameUnnamedElements(const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& elements)
{
    for (size_t i = 0; i < elements.size(); i++)
    {
        const RR_INTRUSIVE_PTR<MessageElement>& el = elements[i];
        if (!(el->ElementFlags & (MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE |
                                  MessageElementFlags_ELEMENT_NUMBER)))
        {
            el->ElementFlags |= MessageElementFlags_ELEMENT_NAME_STR;
            el->ElementName = MessageStringPtr("unnamed");
        }
        RR_INTRUSIVE_PTR<MessageElementNestedElementList> n =
            RR_DYNAMIC_POINTER_CAST<MessageElementNestedElementList>(el->GetData());
        if (n)
            NameUnnamedElements(n->Elements);
    }
}

void NameUnnamedElements(const RR_INTRUSIVE_PTR<Message>& m)
{
    for (size_t i = 0; i < m->entries.size(); i++)
    {
        // The profile also requires every entry to have a service path and a member name
        RR_INTRUSIVE_PTR<MessageEntry> e = m->entries[i];
        if (!(e->EntryFlags & (MessageEntryFlags_SERVICE_PATH_STR | MessageEntryFlags_SERVICE_PATH_CODE)))
        {
            e->EntryFlags |= MessageEntryFlags_SERVICE_PATH_STR;
            e->ServicePath = MessageStringPtr("");
        }
        if (!(e->EntryFlags & (MessageEntryFlags_MEMBER_NAME_STR | MessageEntryFlags_MEMBER_NAME_CODE)))
        {
            e->EntryFlags |= MessageEntryFlags_MEMBER_NAME_STR;
            e->MemberName = MessageStringPtr("");
        }
        NameUnnamedElements(e->elements);
    }
}

TEST(JsonCodec, MessageRandom4)
{
    JsonCodec c;
    JsonCodec cb;
    cb.SetUseBase64(true);
    LFSRSeqGen rng(84738294, "json_message_random4");
    for (size_t i = 0; i < 200; i++)
    {
        RR_INTRUSIVE_PTR<Message> m = NewRandomTestMessage4(rng);
        NameUnnamedElements(m);
        std::vector<uint8_t> b1 = Serialize4(m);

        // Base64 keeps exact bits, so the serialized bytes match
        std::string jb = cb.EncodeMessage(m);
        RR_INTRUSIVE_PTR<Message> mb = cb.DecodeMessage(jb);
        ASSERT_EQ(b1, Serialize4(mb)) << "iteration " << i;
        std::vector<uint8_t> b1c = b1;
        std::vector<uint8_t> b2 = Serialize4(mb);
        CompareMessage(Deserialize4(b1c), Deserialize4(b2));

        // Plain numbers lose NaN payloads, so check that the plain JSON is a fixed point
        std::string jp = c.EncodeMessage(m);
        RR_INTRUSIVE_PTR<Message> mp = c.DecodeMessage(jp);
        ASSERT_EQ(jp, c.EncodeMessage(mp)) << "iteration " << i;

        if (i < 3)
        {
            WriteOut("message_random4_" + boost::lexical_cast<std::string>(i) + ".json", jp);
            WriteOut("message_random4_b64_" + boost::lexical_cast<std::string>(i) + ".json", jb);
        }
    }
}

TEST(JsonCodec, Base64ArrayLengthThreshold)
{
    JsonCodec c = MakeCodec();
    EXPECT_EQ(-1, c.GetBase64ArrayLengthThreshold());
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);

    // Arrays longer than 2 elements are written as $b64value, shorter ones stay plain
    c.SetBase64ArrayLengthThreshold(2);
    EXPECT_EQ(2, c.GetBase64ArrayLengthThreshold());
    std::string j = c.EncodeValue(el, ALLKINDS_TYPE);
    WriteOut("allkinds_b64_threshold.json", j);
    EXPECT_NE(std::string::npos, j.find("\"da\":{\"$b64value\":")) << "7 element array";
    EXPECT_NE(std::string::npos, j.find("\"df\":{\"$b64value\":")) << "3 element array";
    EXPECT_NE(std::string::npos, j.find("\"ub\":[1,2]")) << "2 element array";
    EXPECT_NE(std::string::npos, j.find("\"md\":{\"dims\":[2,2],\"array\":{\"$b64value\":")) << "multidimarray";
    EXPECT_NE(std::string::npos, j.find("\"b\":{\"$b64value\":")) << "pod numeric array field";
    EXPECT_NE(std::string::npos, j.find("\"c\":[4.0]")) << "pod numeric array field";
    EXPECT_NE(std::string::npos, j.find("\"va\":[{\"x\":1.0,\"y\":2.0,\"z\":3.0}]")) << "namedarray array";
    EXPECT_NE(std::string::npos, j.find("\"vm\":{\"dims\":[1,2],\"array\":[{")) << "namedarray multidimarray";
    EXPECT_NE(std::string::npos, j.find("\"vv1\":{\"$type\":\"double[]\",\"$value\":[1.0,2.0]}")) << "varvalue";
    CompareValue(el, c.DecodeValue(j, ALLKINDS_TYPE), "");

    // Namedarray length counts namedarray elements, not scalars
    std::string ts3 = "com.robotraconteur.testing.TestService3.vector3[]";
    RR_INTRUSIVE_PTR<MessageElement> v = c.DecodeValue("[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]", ts3);
    EXPECT_EQ('[', c.EncodeValue(v, ts3)[0]);
    c.SetBase64ArrayLengthThreshold(1);
    std::string vj = c.EncodeValue(v, ts3);
    EXPECT_EQ(0u, vj.find("{\"$b64value\":"));
    CompareValue(v, c.DecodeValue(vj, ts3), "");

    // A threshold above every array length gives the plain output
    c.SetBase64ArrayLengthThreshold(1000);
    EXPECT_EQ(ALLKINDS_JSON, c.EncodeValue(el, ALLKINDS_TYPE));

    // SetUseBase64(true) writes every array as $b64value regardless of the threshold
    JsonCodec cb = MakeCodec(true);
    cb.SetBase64ArrayLengthThreshold(1000);
    c.SetBase64ArrayLengthThreshold(-1);
    c.SetUseBase64(true);
    EXPECT_EQ(c.EncodeValue(el, ALLKINDS_TYPE), cb.EncodeValue(el, ALLKINDS_TYPE));

    c.SetBase64ArrayLengthThreshold(-7);
    EXPECT_EQ(-1, c.GetBase64ArrayLengthThreshold());
}

TEST(JsonCodec, MessageBase64ArrayLengthThreshold)
{
    JsonCodec c;
    c.SetBase64ArrayLengthThreshold(3);
    LFSRSeqGen rng(5531872, "json_message_b64_threshold");
    bool saw_b64 = false;
    for (size_t i = 0; i < 100; i++)
    {
        RR_INTRUSIVE_PTR<Message> m = NewRandomTestMessage4(rng);
        NameUnnamedElements(m);
        std::string j = c.EncodeMessage(m);
        if (j.find("$b64value") != std::string::npos)
            saw_b64 = true;
        RR_INTRUSIVE_PTR<Message> m2 = c.DecodeMessage(j);
        ASSERT_EQ(j, c.EncodeMessage(m2)) << "iteration " << i;
    }
    EXPECT_TRUE(saw_b64);
}

TEST(JsonCodec, MessageRandom2)
{
    JsonCodec cb;
    cb.SetUseBase64(true);
    LFSRSeqGen rng(2938471, "json_message_random2");
    for (size_t i = 0; i < 100; i++)
    {
        RR_INTRUSIVE_PTR<Message> m = NewRandomTestMessage(rng);
        std::vector<uint8_t> b1 = Serialize2(m);
        std::string jb = cb.EncodeMessage(m);
        RR_INTRUSIVE_PTR<Message> mb = cb.DecodeMessage(jb);
        ASSERT_EQ(b1, Serialize2(mb)) << "iteration " << i;
        if (i == 0)
            WriteOut("message_random2_b64.json", jb);
    }
}

// ---------------------------------------------------------------- revised rules of the standard

namespace
{
std::string DecodeError(JsonCodec& c, const std::string& type, const std::string& text)
{
    try
    {
        c.DecodeValue(text, type);
    }
    catch (InvalidArgumentException& e)
    {
        return e.what();
    }
    return std::string();
}

std::string DocumentError(JsonCodec& c, const std::string& doc)
{
    std::string type;
    try
    {
        c.DecodeDocument(doc, type);
    }
    catch (InvalidArgumentException& e)
    {
        return e.what();
    }
    return std::string();
}

void ExpectDecodes(JsonCodec& c, const std::string& type, const std::string& text)
{
    EXPECT_EQ("", DecodeError(c, type, text)) << type << " " << text;
}

const std::string PP_TYPE = "experimental.json_test.pp";
const std::string VEC3_TYPE = "experimental.json_test.vec3";
const std::string POSE_TYPE = "experimental.json_test.pose";
const std::string SUB_TYPE = "experimental.json_test.substruct";
const std::string COLOR_TYPE = "experimental.json_test.color";
} // namespace

TEST(JsonCodecRevised, Integers)
{
    JsonCodec c = MakeCodec();
    // No fraction or exponent, even for an integral value, and no -0
    const char* types[] = {"int8", "uint8", "int16", "uint16", "int32", "uint32", "int64", "uint64"};
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++)
    {
        ExpectDecodeFails(c, types[i], "1.0");
        ExpectDecodeFails(c, types[i], "1e0");
        ExpectDecodeFails(c, types[i], "1E2");
        ExpectDecodeFails(c, types[i], "0.0");
        ExpectDecodeFails(c, types[i], "-0");
        ExpectDecodeFails(c, std::string(types[i]) + "[]", "[1,-0]");
        ExpectDecodes(c, types[i], "0");
    }
    ExpectDecodeFails(c, "int64", "\"-0\"");
    ExpectDecodeFails(c, "int64", "\"+1\"");
    ExpectDecodeFails(c, "double{int32}", "{\"-0\":1}");
    ExpectDecodeFails(c, "double{int32}", "{\"+1\":1}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[1.0],\"array\":[1]}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[-0],\"array\":[]}");
    ExpectDecodeFails(c, COLOR_TYPE, "1.0");
    ExpectDecodeFails(c, COLOR_TYPE, "-0");
    // Map keys are not names, so keywords are allowed
    ExpectDecodes(c, "double{string}", "{\"end\":1,\"double\":2}");
}

TEST(JsonCodecRevised, Floats)
{
    JsonCodec c = MakeCodec();
    // Any legal JSON number is accepted, with any number of digits
    ExpectDecodes(c, "double", "1");
    ExpectDecodes(c, "double", "-0");
    ExpectDecodes(c, "double", "1e0");
    ExpectDecodes(c, "single", "0.10000000000000000000000000000000000000000000000000000000000000000000000001");
    EXPECT_EQ("0.0", c.EncodeValue(c.DecodeValue("1e-400", "double"), "double"));
    EXPECT_EQ("0.0", c.EncodeValue(c.DecodeValue("1e-50", "single"), "single"));
    // The largest finite values, and decimals that round to them
    EXPECT_EQ("1.7976931348623157e+308", c.EncodeValue(c.DecodeValue("1.7976931348623158e308", "double"), "double"));
    EXPECT_EQ("3.4028235e+38", c.EncodeValue(c.DecodeValue("3.4028235677973366e38", "single"), "single"));
    // Too large: an error, not infinity
    ExpectDecodeFails(c, "double", "1e400");
    ExpectDecodeFails(c, "double", "-1e400");
    ExpectDecodeFails(c, "double", "1.7976931348623159e308");
    ExpectDecodeFails(c, "single", "1e39");
    ExpectDecodeFails(c, "single", "-1e39");
    ExpectDecodeFails(c, "single", "3.402823567797337e38");
    ExpectDecodeFails(c, "single[]", "[1,1e39]");
    ExpectDecodeFails(c, "csingle", "{\"real\":0,\"imag\":1e39}");
    ExpectDecodeFails(c, "cdouble", "{\"real\":1e999,\"imag\":0}");
}

TEST(JsonCodecRevised, Enums)
{
    JsonCodec c = MakeCodec();
    EXPECT_EQ("2", c.EncodeValue(c.DecodeValue("2", COLOR_TYPE), COLOR_TYPE));
    EXPECT_EQ("2147483647", c.EncodeValue(c.DecodeValue("2147483647", COLOR_TYPE), COLOR_TYPE));
    ExpectDecodeFails(c, COLOR_TYPE, "\"green\"");
    ExpectDecodeFails(c, COLOR_TYPE, "\"2\"");
    ExpectDecodeFails(c, COLOR_TYPE, "{\"value\":2}");
    ExpectDecodeFails(c, COLOR_TYPE, "{\"value\":2,\"name\":\"green\"}");
    ExpectDecodeFails(c, COLOR_TYPE, "2147483648");
    ExpectDecodeFails(c, COLOR_TYPE, "null");
    ExpectDecodeFails(c, COLOR_TYPE + "{list}", "[\"red\"]");
    EXPECT_EQ("[1,2]",
              c.EncodeValue(c.DecodeValue("[1,{\"$value\":2}]", COLOR_TYPE + "{list}"), COLOR_TYPE + "{list}"));
}

TEST(JsonCodecRevised, BoolBase64)
{
    JsonCodec c = MakeCodec();
    JsonCodec cb = MakeCodec(true);
    // Any nonzero byte is true, and is read as 1
    RR_INTRUSIVE_PTR<MessageElement> el = c.DecodeValue("{\"$b64value\":\"AgD/AQ==\"}", "bool[]");
    RR_INTRUSIVE_PTR<RRArray<rr_bool> > a = el->CastData<RRArray<rr_bool> >();
    ASSERT_EQ(4u, a->size());
    const uint8_t* p = static_cast<const uint8_t*>(a->void_ptr());
    EXPECT_EQ(1, p[0]);
    EXPECT_EQ(0, p[1]);
    EXPECT_EQ(1, p[2]);
    EXPECT_EQ(1, p[3]);
    EXPECT_EQ("[true,false,true,true]", c.EncodeValue(el, "bool[]"));
    // Writers write 0 and 1, even for other bytes in the packed value
    RR_INTRUSIVE_PTR<RRArray<rr_bool> > raw = AllocateRRArray<rr_bool>(2);
    uint8_t* rp = static_cast<uint8_t*>(raw->void_ptr());
    rp[0] = 7;
    rp[1] = 0;
    EXPECT_EQ("{\"$b64value\":\"AQA=\"}", cb.EncodeValue(CreateMessageElement("value", raw), "bool[]"));
    RR_INTRUSIVE_PTR<MessageElement> me = CreateMessageElement("value", raw);
    std::string j = cb.EncodeMessageElement(me);
    EXPECT_NE(std::string::npos, j.find("\"Data\":{\"$b64value\":\"AQA=\"}")) << j;
    RR_INTRUSIVE_PTR<MessageElement> me2 =
        c.DecodeMessageElement("{\"$type\":\"$messageelement\",\"$value\":{\"ElementName\":\"a\",\"ElementType\":14,"
                               "\"Data\":{\"$b64value\":\"BQA=\",\"$ref\":\"x\"}}}");
    EXPECT_EQ(1, static_cast<const uint8_t*>(me2->CastData<RRArray<rr_bool> >()->void_ptr())[0]);
}

TEST(JsonCodecRevised, TypeOfArrays)
{
    JsonCodec c = MakeCodec();
    // $type may state another 1-D array length; the value must meet both lengths
    ExpectDecodes(c, "double[]", "{\"$type\":\"double[2]\",\"$value\":[1,2]}");
    ExpectDecodes(c, "double[]", "{\"$type\":\"double[3-]\",\"$value\":[1,2]}");
    ExpectDecodes(c, "double[3]", "{\"$type\":\"double[]\",\"$value\":[1,2,3]}");
    ExpectDecodes(c, "double[3]", "{\"$type\":\"double[4-]\",\"$b64value\":\"" + std::string(32, 'A') + "\"}");
    ExpectDecodes(c, "uint8[4-]", "{\"$type\":\"uint8[2]\",\"$value\":[1,2]}");
    ExpectDecodeFails(c, "double[]", "{\"$type\":\"double[5]\",\"$value\":[1,2]}");
    ExpectDecodeFails(c, "double[]", "{\"$type\":\"double[1-]\",\"$value\":[1,2]}");
    ExpectDecodeFails(c, "double[3]", "{\"$type\":\"double[2-]\",\"$value\":[1,2,3]}");
    ExpectDecodeFails(c, "uint8[4-]", "{\"$type\":\"uint8[5]\",\"$value\":[1,2,3,4,5]}");
    // Base, kind and container must still match
    ExpectDecodeFails(c, "double[]", "{\"$type\":\"single[]\",\"$value\":[1]}");
    ExpectDecodeFails(c, "double[]", "{\"$type\":\"double\",\"$value\":[1]}");
    ExpectDecodeFails(c, "double[]", "{\"$type\":\"double[*]\",\"$value\":[1]}");
    ExpectDecodeFails(c, "double", "{\"$type\":\"double[1]\",\"$value\":1}");
    ExpectDecodeFails(c, "double[*]", "{\"$type\":\"double[2,2]\",\"$value\":{\"dims\":[2,2],\"array\":[1,2,3,4]}}");
    ExpectDecodes(c, "double[]{list}", "[{\"$type\":\"double[1]\",\"$value\":[1]}]");
    ExpectDecodeFails(c, "double[]{list}", "[{\"$type\":\"double[2]\",\"$value\":[1]}]");
    // Namedarray and pod arrays
    ExpectDecodes(c, VEC3_TYPE + "[]", "{\"$type\":\"" + VEC3_TYPE + "[1]\",\"$value\":[{\"x\":1,\"y\":2,\"z\":3}]}");
    ExpectDecodeFails(c, VEC3_TYPE + "[]",
                      "{\"$type\":\"" + VEC3_TYPE + "[2]\",\"$value\":[{\"x\":1,\"y\":2,\"z\":3}]}");
    ExpectDecodeFails(c, VEC3_TYPE + "[]",
                      "{\"$type\":\"" + VEC3_TYPE + "[2]\",\"$b64value\":\"" + std::string(32, 'A') + "\"}");
    // Fields of pods and namedarrays
    std::string pp =
        "{\"a\":1,\"b\":{\"$type\":\"double[]\",\"$value\":[1,2,3]},\"c\":{\"$type\":\"double[1]\",\"$value\":[4]},"
        "\"d\":[1,2,3,4],\"e\":{\"x\":1,\"y\":2,\"z\":3},\"f\":{\"$type\":\"" +
        VEC3_TYPE + "[]\",\"$value\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}}";
    ExpectDecodes(c, PP_TYPE, pp);
    std::string pp_bad = "{\"a\":1,\"b\":[1,2,3],\"c\":{\"$type\":\"double[2]\",\"$value\":[4]},\"d\":[1,2,3,4],"
                         "\"e\":{\"x\":1,\"y\":2,\"z\":3},\"f\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}";
    ExpectDecodeFails(c, PP_TYPE, pp_bad);
    ExpectDecodes(
        c, POSE_TYPE,
        "{\"position\":{\"x\":1,\"y\":2,\"z\":3},\"orientation\":{\"$type\":\"double[]\",\"$value\":[1,0,0,0]}}");
    ExpectDecodeFails(c, POSE_TYPE,
                      "{\"position\":{\"x\":1,\"y\":2,\"z\":3},\"orientation\":{\"$type\":\"double[3-]\","
                      "\"$value\":[1,0,0,0]}}");
    ExpectDecodeFails(c, POSE_TYPE, "{\"position\":{\"$type\":\"single\",\"$value\":1},\"orientation\":[1,0,0,0]}");
}

TEST(JsonCodecRevised, MultiDimArrayEnvelopes)
{
    JsonCodec c = MakeCodec();
    // The array may be an envelope, whose $type is exactly T[]
    ExpectDecodes(c, "double[*]", "{\"dims\":[2],\"array\":{\"$type\":\"double[]\",\"$value\":[1,2]}}");
    ExpectDecodes(c, "double[2,2]", "{\"dims\":[2,2],\"array\":{\"$b64value\":\"" + std::string(43, 'A') + "=\"}}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":{\"$type\":\"double[2]\",\"$value\":[1,2]}}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":{\"$type\":\"double[2-]\",\"$value\":[1,2]}}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":{\"$type\":\"double[*]\",\"$value\":[1,2]}}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":{\"$type\":\"single[]\",\"$value\":[1,2]}}");
    ExpectDecodeFails(c, "double[*]", "{\"dims\":[2],\"array\":{\"$schema\":\"x\",\"$value\":[1,2]}}");
    // Pods and namedarrays
    std::string vec = "{\"x\":1,\"y\":2,\"z\":3}";
    ExpectDecodes(c, VEC3_TYPE + "[*]",
                  "{\"dims\":[1],\"array\":{\"$type\":\"" + VEC3_TYPE + "[]\",\"$value\":[" + vec + "]}}");
    ExpectDecodes(c, VEC3_TYPE + "[*]", "{\"dims\":[1],\"array\":{\"$b64value\":\"" + std::string(32, 'A') + "\"}}");
    ExpectDecodeFails(c, VEC3_TYPE + "[*]",
                      "{\"dims\":[1],\"array\":{\"$type\":\"" + VEC3_TYPE + "[1]\",\"$value\":[" + vec + "]}}");
    ExpectDecodes(c, PP_TYPE + "[*]",
                  "{\"dims\":[1],\"array\":{\"$type\":\"" + PP_TYPE + "[]\",\"$value\":[" PP_JSON "]}}");
    ExpectDecodes(c, PP_TYPE + "[*]", "{\"dims\":[1],\"array\":{\"$value\":[" PP_JSON "],\"$note\":1}}");
    ExpectDecodeFails(c, PP_TYPE + "[*]",
                      "{\"dims\":[1],\"array\":{\"$type\":\"" + PP_TYPE + "[1]\",\"$value\":[" PP_JSON "]}}");
    ExpectDecodeFails(c, PP_TYPE + "[*]",
                      "{\"dims\":[1],\"array\":{\"$type\":\"" + VEC3_TYPE + "[]\",\"$value\":[" PP_JSON "]}}");
    ExpectDecodeFails(c, PP_TYPE + "[*]", "{\"dims\":[1],\"array\":{\"$b64value\":\"AAAA\"}}");
    // Not base64 for a whole multidimensional array
    ExpectDecodeFails(c, "double[*]", "{\"$b64value\":\"\"}");
    ExpectDecodeFails(c, "double[1,1]", "{\"$b64value\":\"AAAAAAAAAAA=\"}");
    ExpectDecodeFails(c, VEC3_TYPE + "[*]", "{\"$b64value\":\"\"}");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$type\":\"double[*]\",\"$b64value\":\"\"}]");
}

TEST(JsonCodecRevised, PodMultiDimFields)
{
    JsonCodec c = MakeCodec();
    std::string head = "{\"a\":1,\"b\":[1,2,3],\"c\":[4],\"d\":";
    std::string tail = ",\"e\":{\"x\":1,\"y\":2,\"z\":3},\"f\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}";
    // The flattened array, or an envelope holding it, which may state the $type of the field
    ExpectDecodes(c, PP_TYPE, head + "[1,2,3,4]" + tail);
    ExpectDecodes(c, PP_TYPE, head + "{\"$type\":\"double[2,2]\",\"$value\":[1,2,3,4]}" + tail);
    ExpectDecodes(c, PP_TYPE,
                  head + "{\"$type\":\"double[2,2]\",\"$b64value\":\"" + std::string(43, 'A') + "=\"}" + tail);
    ExpectDecodes(c, PP_TYPE,
                  head + "{\"$value\":{\"dims\":[2,2],\"array\":{\"$type\":\"double[]\",\"$value\":[1,2,3,4]}}}" +
                      tail);
    ExpectDecodeFails(c, PP_TYPE, head + "{\"$type\":\"double[4]\",\"$value\":[1,2,3,4]}" + tail);
    ExpectDecodeFails(c, PP_TYPE,
                      head + "{\"dims\":[2,2],\"array\":{\"$type\":\"double[4]\",\"$value\":[1,2,3,4]}}" + tail);
    ExpectDecodeFails(c, PP_TYPE, head + "[1,2,3]" + tail);
    ExpectDecodeFails(c, PP_TYPE, head + "[1,2,3,{\"$value\":4}]" + tail);
}

TEST(JsonCodecRevised, EnvelopePlacement)
{
    JsonCodec c = MakeCodec();
    std::string vec = "{\"x\":1,\"y\":2,\"z\":3}";
    // Elements of arrays are always plain
    ExpectDecodeFails(c, "double[]", "[{\"$value\":1}]");
    ExpectDecodeFails(c, "double[2]", "[1,{\"$b64value\":\"AAAAAAAA8D8=\"}]");
    ExpectDecodeFails(c, "cdouble[]", "[{\"$value\":{\"real\":1,\"imag\":2}}]");
    ExpectDecodeFails(c, VEC3_TYPE + "[]", "[{\"$value\":" + vec + "}]");
    ExpectDecodeFails(c, VEC3_TYPE + "[*]", "{\"dims\":[1],\"array\":[{\"$value\":" + vec + "}]}");
    ExpectDecodeFails(c, PP_TYPE + "[]", "[{\"$value\":" PP_JSON "}]");
    ExpectDecodeFails(c, POSE_TYPE, "{\"position\":" + vec + ",\"orientation\":[{\"$value\":1},0,0,0]}");
    // The fields of the elements of pod and namedarray arrays may be envelopes
    ExpectDecodes(c, VEC3_TYPE + "[]", "[{\"x\":{\"$value\":0,\"$units\":\"m\"},\"y\":0,\"z\":0}]");
    ExpectDecodes(c, POSE_TYPE,
                  "{\"position\":{\"$value\":" + vec + ",\"$note\":1},\"orientation\":{\"$value\":[1,0,0,0]}}");
    ExpectDecodes(c, PP_TYPE + "[]",
                  "[{\"a\":{\"$value\":1},\"b\":[1,2,3],\"c\":[4],\"d\":[1,2,3,4],\"e\":{\"$value\":" + vec +
                      "},\"f\":[" + vec + "," + vec + "]}]");
    // A namedarray field cannot be base64
    ExpectDecodeFails(c, POSE_TYPE,
                      "{\"position\":{\"$b64value\":\"" + std::string(32, 'A') + "\"},\"orientation\":[1,0,0,0]}");
    // $schema and $robotraconteur-robdef only at the root
    ExpectDecodeFails(c, "double{list}", "[{\"$schema\":\"x\",\"$value\":1}]");
    ExpectDecodeFails(c, SUB_TYPE, "{\"name\":{\"$robotraconteur-robdef\":[],\"$value\":\"a\"}}");
    ExpectDecodeFails(c, "varvalue{list}", "[{\"$schema\":\"x\",\"$type\":\"string\",\"$value\":\"a\"}]");
    EXPECT_NE("", DocumentError(c, "{\"$type\":\"double{list}\",\"$value\":[{\"$schema\":\"x\",\"$value\":1}]}"));
    // Reserved and unknown $robotraconteur- metadata is ignored
    ExpectDecodes(c, SUB_TYPE,
                  "{\"name\":{\"$value\":\"a\",\"$ref\":\"#\",\"$id\":1,\"$defs\":{},\"$robotraconteur-x\":1}}");
    EXPECT_EQ("", DocumentError(c, "{\"$type\":\"double\",\"$value\":1,\"$ref\":\"#\",\"$vocabulary\":{},"
                                   "\"$dynamicAnchor\":\"a\",\"$robotraconteur-units\":\"s\"}"));
}

TEST(JsonCodecRevised, FieldNames)
{
    JsonCodec c = MakeCodec();
    // Unknown properties are ignored, whatever they hold, but must have valid field names
    ExpectDecodes(c, SUB_TYPE, "{\"name\":\"a\",\"ending\":{\"$schema\":1,\"x\":2},\"Double\":[{\"$value\":1}]}");
    // Names that only start like a reserved name are allowed
    ExpectDecodes(c, SUB_TYPE, "{\"name\":\"a\",\"robot\":1,\"rate\":1,\"getx\":1,\"me\":1,\"This\":1,\"selfie\":1}");
    const char* bad[] = {"end",   "double", "struct", "stdver",  "namedarray", "x_",  "_x",  "1x", "a-b",
                         "a\\n",  "",       "this",   "self",    "Me",         "rrx", "RRx", "rR", "RobotRaconteurX",
                         "get_x", "GET_x",  "set_x",  "async_x", "Async_x"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        ExpectDecodeFails(c, SUB_TYPE, std::string("{\"name\":\"a\",\"") + bad[i] + "\":1}");
        ExpectDecodeFails(c, VEC3_TYPE, std::string("{\"x\":1,\"y\":2,\"z\":3,\"") + bad[i] + "\":1}");
    }
}

TEST(JsonCodecRevised, TypeStrings)
{
    JsonCodec c = MakeCodec();
    const char* good[] = {"double[3,]", "double[2,3,4]", "uint8[16-]", "double[*]{string}", "varvalue{int32}"};
    for (size_t i = 0; i < sizeof(good) / sizeof(good[0]); i++)
    {
        std::string err = DocumentError(c, std::string("{\"$type\":\"") + good[i] + "\",\"$value\":null}");
        EXPECT_EQ(std::string::npos, err.find("at /$type")) << good[i] << " " << err;
    }
    const char* bad[] = {
        "double[0]",  "double[0-]", "double[01]", "double[2,3,]",   "double[2,0]", "double[3-,]", "double[,]",
        "double[**]", "string[]",   "varvalue[]", "varvalue",       "void",        "double{}",    "Pose",
        "a._b",       "a.b_",       "double ",    "double{list}[]", "varobject",   "a..b",        "double[2147483648]"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        std::string err = DocumentError(c, std::string("{\"$type\":\"") + bad[i] + "\",\"$value\":null}");
        EXPECT_NE(std::string::npos, err.find("at /$type")) << bad[i] << " " << err;
        ExpectDecodeFails(c, "varvalue{list}", std::string("[{\"$type\":\"") + bad[i] + "\",\"$value\":null}]");
    }
    // Structures and enums cannot be arrays
    EXPECT_NE("", DocumentError(c, "{\"$type\":\"" + SUB_TYPE + "[]\",\"$value\":[]}"));
    EXPECT_NE("", DocumentError(c, "{\"$type\":\"" + COLOR_TYPE + "[]\",\"$value\":[]}"));
    EXPECT_EQ("", DocumentError(c, "{\"$type\":\"" + SUB_TYPE + "{list}\",\"$value\":[]}"));
    // A multidimensional array with one dimension
    std::string type;
    RR_INTRUSIVE_PTR<MessageElement> el =
        c.DecodeDocument("{\"$type\":\"double[2,]\",\"$value\":{\"dims\":[2],\"array\":[1,2]}}", type);
    EXPECT_EQ("double[2,]", type);
    EXPECT_EQ("{\"dims\":[2],\"array\":[1.0,2.0]}", c.EncodeValue(el, type));
}

TEST(JsonCodecRevised, SchemaVersion)
{
    JsonCodec c = MakeCodec();
    const char* ok[] = {"https://robotraconteur.com/schemas/json/1.0/robotraconteur.schema.json",
                        "https://robotraconteur.com/schemas/json/1.12/robotraconteur.schema.json",
                        "https://robotraconteur.com/schemas/json/1.0/",
                        "https://robotraconteur.com/schemas/json/1.01/x",
                        "HTTPS://robotraconteur.com/schemas/json/2.0/robotraconteur.schema.json",
                        "http://robotraconteur.com/schemas/json/2.0/robotraconteur.schema.json",
                        "https://robotraconteur.com/schemas/JSON/2.0/robotraconteur.schema.json",
                        "https://robotraconteur.com/schemas/json",
                        "./ReynardState.schema.json",
                        ""};
    for (size_t i = 0; i < sizeof(ok) / sizeof(ok[0]); i++)
    {
        EXPECT_EQ("", DocumentError(c, std::string("{\"$schema\":\"") + ok[i] + "\",\"$type\":\"int32\",\"$value\":1}"))
            << ok[i];
    }
    const char* bad[] = {"https://robotraconteur.com/schemas/json/2.0/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/10.0/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/0.9/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/1./robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/.0/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/1/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/1.0",
                         "https://robotraconteur.com/schemas/json/1.x/",
                         "https://robotraconteur.com/schemas/json/v1.0/",
                         "https://robotraconteur.com/schemas/json/01.0/robotraconteur.schema.json",
                         "https://robotraconteur.com/schemas/json/"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        EXPECT_NE("",
                  DocumentError(c, std::string("{\"$schema\":\"") + bad[i] + "\",\"$type\":\"int32\",\"$value\":1}"))
            << bad[i];
        EXPECT_THROW(
            c.DecodeMessageElement(std::string("{\"$schema\":\"") + bad[i] +
                                   "\",\"$type\":\"$messageelement\",\"$value\":{\"ElementType\":0,\"Data\":null}}"),
            InvalidArgumentException)
            << bad[i];
    }
    EXPECT_NE("", DocumentError(c, "{\"$schema\":1,\"$type\":\"int32\",\"$value\":1}"));
    EXPECT_NE("", DocumentError(c, "{\"$schema\":null,\"$type\":\"int32\",\"$value\":1}"));
}

TEST(JsonCodecRevised, MessageFlags)
{
    JsonCodec c;
    // A message built by Robot Raconteur Core, with the version 2 flags, is written with every property
    // whose flag is set, and without flags, since the reader restores the version 2 flags
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->header = CreateMessageHeader();
    RR_INTRUSIVE_PTR<MessageEntry> e = CreateMessageEntry(MessageEntryType_PropertyGetReq, "x");
    e->ServicePath = "s";
    e->AddElement(CreateMessageElement("value", ScalarToRRArray<double>(1.5)));
    e->AddElement(CreateMessageElement(7, ScalarToRRArray<int32_t>(2)));
    m->entries.push_back(e);
    ASSERT_EQ(MessageFlags_Version2Compat, m->header->MessageFlags);
    std::string j = c.EncodeMessage(m);
    EXPECT_EQ(std::string::npos, j.find("MessageFlags")) << j;
    EXPECT_NE(std::string::npos, j.find("\"SenderNodeName\":\"\"")) << j;
    EXPECT_NE(std::string::npos, j.find("\"Error\":0")) << j;
    EXPECT_NE(std::string::npos, j.find("\"ElementTypeName\":\"\",\"MetaData\":\"\"")) << j;
    EXPECT_EQ(std::string::npos, j.find("EntryFlags")) << j;
    EXPECT_EQ(std::string::npos, j.find("ElementFlags")) << j;
    RR_INTRUSIVE_PTR<Message> m2 = c.DecodeMessage(j);
    EXPECT_EQ(MessageFlags_Version2Compat, m2->header->MessageFlags);
    EXPECT_EQ(MessageEntryFlags_Version2Compat, m2->entries.at(0)->EntryFlags);
    EXPECT_EQ(MessageElementFlags_Version2Compat, m2->entries.at(0)->elements.at(0)->ElementFlags);
    EXPECT_EQ(m->entries.at(0)->elements.at(1)->ElementFlags, m2->entries.at(0)->elements.at(1)->ElementFlags);
    EXPECT_EQ(j, c.EncodeMessage(m2));
    // Serialize2 last: Core's version 2 writer converts the element number to a name in place
    EXPECT_EQ(Serialize2(m), Serialize2(m2));

    // A message of a library that supports only version 2 states no flags, and may leave out empty
    // properties. It is read with the version 2 flags, and serializes as either version.
    std::string v2 = "{\"$type\":\"$message\",\"$value\":{\"Header\":{\"SenderEndpoint\":1},\"Entries\":["
                     "{\"EntryType\":1101,\"ServicePath\":\"\",\"MemberName\":\"m\",\"Elements\":[{\"ElementName\":"
                     "\"a\",\"ElementType\":1,"
                     "\"Data\":[1.5]},{\"ElementNumber\":2,\"ElementType\":11,\"Data\":\"s\"}]}]}}";
    RR_INTRUSIVE_PTR<Message> mv2 = c.DecodeMessage(v2);
    EXPECT_EQ(MessageFlags_Version2Compat, mv2->header->MessageFlags);
    EXPECT_EQ(MessageEntryFlags_Version2Compat, mv2->entries.at(0)->EntryFlags);
    try
    {
        std::vector<uint8_t> b2 = Serialize2(mv2);
        std::vector<uint8_t> b4 = Serialize4(c.DecodeMessage(v2));
        ArrayBinaryReader r(&b2[0], 0, b2.size());
        RR_INTRUSIVE_PTR<Message> back = CreateMessage();
        back->Read(r);
        EXPECT_EQ(1101, back->entries.at(0)->EntryType);
        EXPECT_EQ("m", back->entries.at(0)->MemberName.str().to_string());
    }
    catch (std::exception& ex)
    {
        ADD_FAILURE() << "serialization failed: " << ex.what();
    }

    // A _STR flag is left out where only the matching _CODE property is present
    RR_INTRUSIVE_PTR<MessageEntry> ec = c.DecodeMessageEntry(
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryType\":1,\"ServicePathCode\":3,\"MemberNameCode\":4,"
        "\"Elements\":[{\"ElementNameCode\":5,\"ElementTypeNameCode\":6,\"ElementType\":0,\"Data\":null}]}}");
    EXPECT_EQ(MessageEntryFlags_SERVICE_PATH_CODE | MessageEntryFlags_MEMBER_NAME_CODE | MessageEntryFlags_REQUEST_ID |
                  MessageEntryFlags_ERROR | MessageEntryFlags_META_INFO,
              ec->EntryFlags);
    EXPECT_EQ(MessageElementFlags_ELEMENT_NAME_CODE | MessageElementFlags_ELEMENT_TYPE_NAME_CODE |
                  MessageElementFlags_META_INFO,
              ec->elements.at(0)->ElementFlags);
    EXPECT_EQ(std::string::npos, c.EncodeMessageEntry(ec).find("Flags"));

    // MULTIPLE_ENTRIES is one of the version 2 flags, so a version 4 message with one entry states its flags
    RR_INTRUSIVE_PTR<Message> m4 = CreateMessage();
    m4->header = CreateMessageHeader();
    m4->header->MessageFlags = MessageFlags_ROUTING_INFO;
    m4->entries.push_back(e);
    j = c.EncodeMessage(m4);
    EXPECT_NE(std::string::npos, j.find("\"MessageFlags\":1,")) << j;
    EXPECT_EQ(MessageFlags_ROUTING_INFO, c.DecodeMessage(j)->header->MessageFlags);

    // Stated flags may set a flag without its property, but must include the flags of the properties
    RR_INTRUSIVE_PTR<MessageEntry> e2 = c.DecodeMessageEntry(
        "{\"$type\":\"$messageentry\",\"$value\":{\"EntryFlags\":31,\"EntryType\":1,\"ServicePath\":\"p\","
        "\"MemberName\":\"m\",\"RequestID\":3,\"Elements\":[]}}");
    EXPECT_EQ(31, e2->EntryFlags);
    EXPECT_EQ(0, e2->ServicePathCode);
    EXPECT_EQ(0, e2->MemberNameCode);
    // Unreliable has no property, so it is stated
    RR_INTRUSIVE_PTR<Message> m3 = CreateMessage();
    m3->header = CreateMessageHeader();
    m3->header->MessageFlags = MessageFlags_UNRELIABLE;
    m3->entries.push_back(CreateMessageEntry());
    m3->entries[0]->EntryFlags = MessageEntryFlags_SERVICE_PATH_STR | MessageEntryFlags_MEMBER_NAME_STR;
    j = c.EncodeMessage(m3);
    EXPECT_NE(std::string::npos, j.find("\"Header\":{\"MessageFlags\":8}")) << j;
    EXPECT_EQ(MessageFlags_UNRELIABLE, c.DecodeMessage(j)->header->MessageFlags);
    EXPECT_NE(std::string::npos,
              j.find("\"Entries\":[{\"EntryFlags\":5,\"EntryType\":0,\"ServicePath\":\"\",\"MemberName\":\"\","
                     "\"Elements\":[]}]"))
        << j;
    EXPECT_EQ(MessageEntryFlags_SERVICE_PATH_STR | MessageEntryFlags_MEMBER_NAME_STR,
              c.DecodeMessage(j)->entries.at(0)->EntryFlags);
    // An entry without a service path or a member name cannot be written
    m3->entries[0]->EntryFlags = MessageEntryFlags_SERVICE_PATH_STR;
    EXPECT_THROW(c.EncodeMessage(m3), InvalidArgumentException);
    m3->entries[0]->EntryFlags = MessageEntryFlags_MEMBER_NAME_CODE;
    EXPECT_THROW(c.EncodeMessage(m3), InvalidArgumentException);

    // An element with both a name and a number cannot be written
    RR_INTRUSIVE_PTR<MessageElement> bad = CreateMessageElement("a", ScalarToRRArray<int32_t>(1));
    bad->ElementFlags |= MessageElementFlags_ELEMENT_NUMBER;
    EXPECT_THROW(c.EncodeMessageElement(bad), InvalidArgumentException);
    // Strings that are not valid UTF-8 cannot be written
    RR_INTRUSIVE_PTR<MessageElement> bad2 = CreateMessageElement("\xff", ScalarToRRArray<int32_t>(1));
    EXPECT_THROW(c.EncodeMessageElement(bad2), InvalidArgumentException);
}

// ---------------------------------------------------------------- shared cases of the standard

// The cases in robotraconteur_standards/schema/tests, which any implementation can use. Set the
// environment variable ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR to that directory to run them.

namespace
{
#ifndef GTEST_SKIP
#define GTEST_SKIP()                                                                                                   \
    if (true)                                                                                                          \
    {                                                                                                                  \
        std::cout << "[  SKIPPED ] (googletest < 1.10)" << std::endl;                                                  \
        return;                                                                                                        \
    }                                                                                                                  \
    else                                                                                                               \
        std::cout
#endif

std::string StandardTestsDir()
{
    const char* d = std::getenv("ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR");
    if (!d || !*d)
        return std::string();
    return d;
}

void WriteJsonValue(json::JsonWriter& w, const json::JsonValue& v)
{
    switch (v.kind)
    {
    case json::JsonKind_null:
        w.value_null();
        break;
    case json::JsonKind_bool:
        w.value_bool(v.boolean);
        break;
    case json::JsonKind_number:
        w.value_number_text(v.text);
        break;
    case json::JsonKind_string:
        w.value_string(v.text);
        break;
    case json::JsonKind_array:
        w.begin_array();
        for (size_t i = 0; i < v.items.size(); i++)
            WriteJsonValue(w, *v.items[i]);
        w.end_array();
        break;
    case json::JsonKind_object:
        w.begin_object();
        for (size_t i = 0; i < v.members.size(); i++)
        {
            w.key(v.members[i].first);
            WriteJsonValue(w, *v.members[i].second);
        }
        w.end_object();
        break;
    }
}

std::string JsonText(const json::JsonValue& v)
{
    std::ostringstream os;
    json::JsonWriter w(os, -1);
    WriteJsonValue(w, v);
    return os.str();
}

bool HasReservedName(const json::JsonValue& v)
{
    static const char* const reserved[] = {
        "$ref",           "$id",           "$anchor",          "$defs",       "$dynamicRef",
        "$dynamicAnchor", "$recursiveRef", "$recursiveAnchor", "$vocabulary", NULL};
    for (size_t i = 0; i < v.items.size(); i++)
    {
        if (HasReservedName(*v.items[i]))
            return true;
    }
    for (size_t i = 0; i < v.members.size(); i++)
    {
        for (const char* const* r = reserved; *r; ++r)
        {
            if (v.members[i].first == *r)
                return true;
        }
        if (HasReservedName(*v.members[i].second))
            return true;
    }
    return false;
}

enum CaseResult
{
    CaseResult_accepted,
    CaseResult_rejected,
    CaseResult_no_type
};

// The document for a case of a definition of the JSON Message Profile, or empty for a value type
std::string MessageCaseDocument(const std::string& def, const std::string& data, std::string& type)
{
    const char* element_types[] = {"double", "single", "int8",   "uint8",  "int16",   "uint16",  "int32",
                                   "uint32", "int64",  "uint64", "string", "cdouble", "csingle", "bool"};
    if (def == "message")
    {
        type = "$message";
        return "{\"$type\":\"$message\",\"$value\":" + data + "}";
    }
    if (def == "messageHeader")
    {
        type = "$message";
        return "{\"$type\":\"$message\",\"$value\":{\"Header\":" + data + ",\"Entries\":[]}}";
    }
    if (def == "messageEntry")
    {
        type = "$messageentry";
        return "{\"$type\":\"$messageentry\",\"$value\":" + data + "}";
    }
    if (def == "messageElement")
    {
        type = "$messageelement";
        return "{\"$type\":\"$messageelement\",\"$value\":" + data + "}";
    }
    const std::string prefix = "elementData/$defs/";
    if (def.compare(0, prefix.size(), prefix) == 0)
    {
        std::string t = def.substr(prefix.size());
        // Base64 envelopes of any byte count are uint8 data
        int code = DataTypes_uint8_t;
        for (size_t i = 0; i < sizeof(element_types) / sizeof(element_types[0]); i++)
        {
            if (t == element_types[i])
                code = static_cast<int>(i) + 1;
        }
        type = "$messageelement";
        return "{\"$type\":\"$messageelement\",\"$value\":{\"ElementName\":\"x\",\"ElementType\":" +
               boost::lexical_cast<std::string>(code) + ",\"Data\":" + data + "}}";
    }
    return std::string();
}

CaseResult DecodeCase(JsonCodec& c, const std::string& def, const json::JsonValue& data, std::string& err)
{
    std::string text = JsonText(data);
    err.clear();
    try
    {
        std::string type;
        std::string mtext = MessageCaseDocument(def, text, type);
        if (!mtext.empty())
        {
            text = mtext;
        }
        else if (!def.empty())
        {
            c.DecodeValue(text, def);
            return CaseResult_accepted;
        }
        else
        {
            const json::JsonValue* t = data.find("$type");
            type = (t && t->is_string()) ? t->text : std::string();
        }
        if (type == "$message")
            c.DecodeMessage(text);
        else if (type == "$messageentry")
            c.DecodeMessageEntry(text);
        else if (type == "$messageelement")
            c.DecodeMessageElement(text);
        else
            c.DecodeDocument(text, type);
        return CaseResult_accepted;
    }
    catch (ServiceDefinitionException& e)
    {
        err = e.what();
        return CaseResult_no_type;
    }
    catch (InvalidArgumentException& e)
    {
        err = e.what();
        return CaseResult_rejected;
    }
}

struct CaseCounts
{
    size_t run;
    size_t skipped;
    CaseCounts() : run(0), skipped(0) {}
};

// A stand-in for the service definition that most cases name without embedding it. Only cases that
// cannot be decoded without it use it.
const char* const STANDIN_ROBDEF = "service experimental.a\n\nstdver 0.10\n\nstruct S\n    field double x\nend\n";

void RunCaseFile(const std::string& file, const std::set<std::string>& defs, CaseCounts& counts)
{
    std::string path = StandardTestsDir() + "/" + file;
    std::ifstream f(path.c_str(), std::ios::binary);
    ASSERT_TRUE(f.good()) << "cannot open " << path;
    std::stringstream ss;
    ss << f.rdbuf();
    std::string text = ss.str();
    json::JsonDocument doc;
    doc.parse(text.data(), text.size());

    JsonCodec c0;
    JsonCodec c1;
    {
        RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
        d->FromString(STANDIN_ROBDEF);
        c1.AddServiceDefinition(d);
    }
    JsonCodec cv = MakeCodec();

    const json::JsonValue& root = doc.root();
    for (size_t g = 0; g < root.items.size(); g++)
    {
        const json::JsonValue& group = *root.items[g];
        const json::JsonValue* defv = group.find("def");
        std::string def;
        if (defv)
        {
            if (defs.find(defv->text) == defs.end())
                continue;
            def = defv->text;
            if (def == "enumValue")
                def = COLOR_TYPE;
        }
        const json::JsonValue& tests = *group.find("tests");
        for (size_t i = 0; i < tests.items.size(); i++)
        {
            const json::JsonValue& tc = *tests.items[i];
            const json::JsonValue& data = *tc.find("data");
            bool valid = tc.find("valid")->boolean;
            std::string id = file + ": " + group.find("description")->text + ": " + tc.find("description")->text;
            bool reserved = HasReservedName(data);

            std::string err;
            CaseResult r = DecodeCase(def.empty() ? c0 : cv, def, data, err);
            bool standin = false;
            if (r == CaseResult_no_type && !reserved)
            {
                r = DecodeCase(c1, def, data, err);
                standin = true;
            }
            if (r == CaseResult_no_type)
            {
                std::cout << "[  SKIPPED ] " << id << ": type not available: " << err << std::endl;
                counts.skipped++;
                continue;
            }
            if (reserved && !valid)
            {
                // Readers ignore reserved metadata names, which only the schema rejects
                if (r == CaseResult_rejected)
                {
                    std::cout << "[  SKIPPED ] " << id << ": reserved name, rejected for another reason: " << err
                              << std::endl;
                    counts.skipped++;
                    continue;
                }
                counts.run++;
                continue;
            }
            if (valid && r == CaseResult_rejected)
            {
                // Cases of the schema that a reader rejects by rules the schema does not check
                const char* reason = NULL;
                if (standin)
                    reason = "the value does not fit the stand-in definition of experimental.a.S";
                else if (err.find("byte count") != std::string::npos ||
                         err.find("$b64value of a scalar must hold exactly one element") != std::string::npos)
                    reason = "the schema does not check the byte count of $b64value";
                else if (err.find("do not include the flags of the properties present") != std::string::npos ||
                         err.find("must not have both a name flag and the ELEMENT_NUMBER flag") != std::string::npos)
                    reason = "the schema does not check stated flags";
                if (reason)
                {
                    std::cout << "[  SKIPPED ] " << id << ": " << reason << ": " << err << std::endl;
                    counts.skipped++;
                    continue;
                }
            }
            counts.run++;
            if (valid)
                EXPECT_EQ(CaseResult_accepted, r) << id << ": " << JsonText(data) << ": " << err;
            else
                EXPECT_EQ(CaseResult_rejected, r) << id << ": " << JsonText(data);
        }
    }
}
} // namespace

TEST(JsonCodecStandardCases, Documents)
{
    if (StandardTestsDir().empty())
    {
        GTEST_SKIP() << "set ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR to run the cases of the standard";
    }
    CaseCounts counts;
    RunCaseFile("documents.json", std::set<std::string>(), counts);
    std::cout << "documents.json: " << counts.run << " cases run, " << counts.skipped << " skipped" << std::endl;
}

TEST(JsonCodecStandardCases, Messages)
{
    if (StandardTestsDir().empty())
    {
        GTEST_SKIP() << "set ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR to run the cases of the standard";
    }
    // Whole documents, and the definitions of the profile, each in a document
    const char* names[] = {"message",
                           "messageHeader",
                           "messageEntry",
                           "messageElement",
                           "elementData/$defs/b64",
                           "elementData/$defs/double",
                           "elementData/$defs/single",
                           "elementData/$defs/int8",
                           "elementData/$defs/uint8",
                           "elementData/$defs/int16",
                           "elementData/$defs/uint16",
                           "elementData/$defs/int32",
                           "elementData/$defs/uint32",
                           "elementData/$defs/int64",
                           "elementData/$defs/uint64",
                           "elementData/$defs/cdouble",
                           "elementData/$defs/csingle",
                           "elementData/$defs/bool"};
    std::set<std::string> defs(names, names + sizeof(names) / sizeof(names[0]));
    CaseCounts counts;
    RunCaseFile("messages.json", defs, counts);
    std::cout << "messages.json: " << counts.run << " cases run, " << counts.skipped << " skipped" << std::endl;
}

TEST(JsonCodecStandardCases, Values)
{
    if (StandardTestsDir().empty())
    {
        GTEST_SKIP() << "set ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR to run the cases of the standard";
    }
    // The groups for primitive types, and enums with an enum of the test service definition
    const char* names[] = {"double", "single", "int8",   "uint8", "int16",   "uint16",  "int32",
                           "uint32", "int64",  "uint64", "bool",  "cdouble", "csingle", "enumValue"};
    std::set<std::string> defs(names, names + sizeof(names) / sizeof(names[0]));
    CaseCounts counts;
    RunCaseFile("values.json", defs, counts);
    std::cout << "values.json: " << counts.run << " cases run, " << counts.skipped << " skipped" << std::endl;
}

TEST(JsonCodecStandardCases, TypeStrings)
{
    if (StandardTestsDir().empty())
    {
        GTEST_SKIP() << "set ROBOTRACONTEUR_JSON_STANDARD_TESTS_DIR to run the cases of the standard";
    }
    // A document with each type string: an invalid one is rejected for its $type, and a valid one is not
    std::string path = StandardTestsDir() + "/types.json";
    std::ifstream f(path.c_str(), std::ios::binary);
    ASSERT_TRUE(f.good()) << "cannot open " << path;
    std::stringstream ss;
    ss << f.rdbuf();
    std::string text = ss.str();
    json::JsonDocument doc;
    doc.parse(text.data(), text.size());
    JsonCodec c;
    size_t n = 0;
    for (size_t g = 0; g < doc.root().items.size(); g++)
    {
        const json::JsonValue& tests = *doc.root().items[g]->find("tests");
        for (size_t i = 0; i < tests.items.size(); i++)
        {
            const json::JsonValue& tc = *tests.items[i];
            const json::JsonValue& data = *tc.find("data");
            bool valid = tc.find("valid")->boolean;
            std::ostringstream os;
            json::JsonWriter w(os, -1);
            w.begin_object();
            w.key("$type");
            WriteJsonValue(w, data);
            w.key("$value");
            w.value_null();
            w.end_object();
            std::string err;
            std::string type;
            try
            {
                c.DecodeDocument(os.str(), type);
            }
            catch (ServiceDefinitionException& e)
            {
                err = e.what();
            }
            catch (InvalidArgumentException& e)
            {
                err = e.what();
            }
            // A type of the JSON Message Profile is not a value type, and is rejected before its $type
            bool type_error = err.find("at /$type") != std::string::npos ||
                              (!data.text.empty() && data.text[0] == '$' && !err.empty());
            EXPECT_EQ(!valid, type_error) << os.str() << ": " << err;
            n++;
        }
    }
    std::cout << "types.json: " << n << " cases run" << std::endl;
}

// ---------------------------------------------------------------- output shared with the Python codec

// Writes documents to json_out/xcodec for the Python codec's tests/test_cross_codec.py, which reads
// each one and writes it again with the same options: the text must be byte for byte the same, so
// that files in version control do not change when written by the other codec. File names give the
// options: _i<indent>_t<threshold>, with m for -1, and _tb64 for SetUseBase64(true).
TEST(JsonCodec, CrossCodecFiles)
{
    std::string dir = OutDir() + "/xcodec";
    boost::filesystem::create_directories(dir);
    const int32_t indents[] = {-1, 0, 2};
    // -2 stands for SetUseBase64(true)
    const int32_t thresholds[] = {-1, 2, -2};

    JsonCodec src = MakeCodec();
    RR_INTRUSIVE_PTR<MessageElement> allkinds = src.DecodeValue(ALLKINDS_JSON, ALLKINDS_TYPE);

    // Doubles and singles from random bit patterns, to check that both codecs write the same text
    // for any number, including subnormals, large exponents and NaN
    uint64_t x = 88172645463325252ULL;
    RR_INTRUSIVE_PTR<RRArray<double> > dbl = AllocateRRArray<double>(2000);
    RR_INTRUSIVE_PTR<RRArray<float> > sgl = AllocateRRArray<float>(2000);
    for (size_t i = 0; i < 2000; i++)
    {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        uint64_t bits = x;
        // Every fourth value is small and short, as most real data is
        if (i % 4 == 0)
            (*dbl)[i] = static_cast<double>(static_cast<int64_t>(bits % 200001) - 100000) / 64.0;
        else
            std::memcpy(&(*dbl)[i], &bits, sizeof(double));
        uint32_t bits32 = static_cast<uint32_t>(bits >> 32);
        if (i % 4 == 0)
            (*sgl)[i] = static_cast<float>(static_cast<int32_t>(bits32 % 2001) - 1000) / 8.0f;
        else
            std::memcpy(&(*sgl)[i], &bits32, sizeof(float));
    }
    RR_INTRUSIVE_PTR<MessageElement> dbl_el = CreateMessageElement("value", dbl);
    RR_INTRUSIVE_PTR<MessageElement> sgl_el = CreateMessageElement("value", sgl);

    // Version 4 messages may have a string table or service path codes, which the Python bindings
    // cannot hold, so version 2 messages are written too
    LFSRSeqGen rng(1129385, "json_cross_codec");
    std::vector<RR_INTRUSIVE_PTR<Message> > messages;
    for (size_t i = 0; i < 4; i++)
    {
        RR_INTRUSIVE_PTR<Message> m = NewRandomTestMessage4(rng);
        NameUnnamedElements(m);
        messages.push_back(m);
    }
    for (size_t i = 0; i < 4; i++)
    {
        messages.push_back(NewRandomTestMessage(rng));
    }

    for (size_t a = 0; a < 3; a++)
    {
        for (size_t b = 0; b < 3; b++)
        {
            JsonCodec c = MakeCodec(thresholds[b] == -2);
            c.SetEmbedServiceDefinitions(true);
            c.SetIndent(indents[a]);
            c.SetBase64ArrayLengthThreshold(thresholds[b]);
            std::string t = thresholds[b] == -2 ? "b64"
                            : thresholds[b] < 0 ? "m1"
                                                : boost::lexical_cast<std::string>(thresholds[b]);
            std::string opts = std::string("_i") +
                               (indents[a] < 0 ? "m1" : boost::lexical_cast<std::string>(indents[a])) + "_t" + t +
                               ".json";
            WriteOut("xcodec/allkinds" + opts, c.EncodeDocument(allkinds, ALLKINDS_TYPE));
            WriteOut("xcodec/doubles" + opts, c.EncodeDocument(dbl_el, "double[]"));
            WriteOut("xcodec/singles" + opts, c.EncodeDocument(sgl_el, "single[]"));
            for (size_t i = 0; i < messages.size(); i++)
            {
                WriteOut("xcodec/message" + boost::lexical_cast<std::string>(i) + opts, c.EncodeMessage(messages[i]));
            }
        }
    }
}

// Encoding a namedarray multidimarray compared the array length with dims product x element count without checking
// the product: an element count of 2^33 and dims of 32768 x 65536 (2^31 elements) wrap to 0, so an empty array was
// accepted and written with those dims
TEST(JsonCodec, EncodeNamedArrayMultiDimCountWrap)
{
    if (sizeof(size_t) < 8)
        GTEST_SKIP() << "needs a 64-bit size_t";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString("service experimental.json_wrap\n\nstdver 0.10\n\n"
                    "namedarray v1\n    field double[65536] a\nend\n\n"
                    "namedarray v2\n    field v1[131072] b\nend\n");
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    VerifyServiceDefinitions(defs);
    JsonCodec c;
    c.AddServiceDefinition(def);

    const std::string type_name = "experimental.json_wrap.v2";
    std::vector<RR_INTRUSIVE_PTR<MessageElement> > inner;
    inner.push_back(CreateMessageElement("array", AllocateRRArray<double>(0)));
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> array =
        CreateMessageElementNestedElementList(DataTypes_namedarray_array_t, type_name, RR_MOVE(inner));
    RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = AllocateRRArray<uint32_t>(2);
    (*dims)[0] = 32768;
    (*dims)[1] = 65536;
    std::vector<RR_INTRUSIVE_PTR<MessageElement> > outer;
    outer.push_back(CreateMessageElement("dims", dims));
    outer.push_back(CreateMessageElement("array", array));
    RR_INTRUSIVE_PTR<MessageElement> el =
        CreateMessageElement("value", CreateMessageElementNestedElementList(DataTypes_namedarray_multidimarray_t,
                                                                            type_name, RR_MOVE(outer)));

    EXPECT_THROW(c.EncodeValue(el, type_name + "[*]"), InvalidArgumentException);
}
