#include <gtest/gtest.h>
#include <RobotRaconteur.h>
#include <RobotRaconteur/Json.h>
#include <RobotRaconteur/DataTypesPacking.h>
#include <RobotRaconteur/IOUtils.h>
#include <boost/foreach.hpp>
#include <boost/filesystem.hpp>
#include <cstring>
#include <fstream>
#include <limits>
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

const char* const TEST_ROBDEF =
    "service experimental.json_test\n"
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
    "{\"a\":1,\"b\":[1,2,3],\"c\":[4],\"d\":{\"dims\":[2,2],\"array\":[1,2,3,4]},\"e\":{\"x\":1,\"y\":2,\"z\":3},"     \
    "\"f\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}"

// Canonical compact JSON for allkinds, as the writer writes it
const std::string ALLKINDS_JSON =
    "{\"d\":1.5,\"s\":0.1,\"i8\":-128,\"u8\":255,\"i16\":-32768,\"u16\":65535,\"i32\":-2147483648,"
    "\"u32\":4294967295,\"i64\":\"-9223372036854775808\",\"u64\":\"18446744073709551615\","
    "\"cd\":{\"real\":1,\"imag\":-0.5},\"cs\":{\"real\":0.25,\"imag\":\"NaN\"},\"b\":true,"
    "\"str\":\"h\xc3\xa9llo \\\"q\\\"\\n\xf0\x9f\x98\x80\","
    "\"da\":[1,2.5,\"Infinity\",\"-Infinity\",-0.0,1e+300,1e-7],\"df\":[1,2,3],\"ub\":[1,2],"
    "\"md\":{\"dims\":[2,2],\"array\":[1,2,3,4]},\"mdf\":{\"dims\":[2,2],\"array\":[1,2,3,4]},"
    "\"c\":\"green\",\"sub\":{\"name\":\"a\"},\"nullsub\":null,"
    "\"p\":" PP_JSON ",\"pa\":[" PP_JSON "," PP_JSON "],\"pm\":{\"dims\":[1,1],\"array\":[" PP_JSON "]},"
    "\"v\":{\"x\":1,\"y\":2,\"z\":3},\"va\":[{\"x\":1,\"y\":2,\"z\":3}],"
    "\"vm\":{\"dims\":[1,2],\"array\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]},"
    "\"ps\":{\"position\":{\"x\":1,\"y\":2,\"z\":3},\"orientation\":[1,0,0,0]},"
    "\"sl\":[\"a\",\"b\"],\"dm\":{\"-1\":1.5,\"7\":2},"
    "\"sm\":{\"%24k\":{\"name\":\"x\"},\"%25p\":{\"name\":\"y\"},\"plain\":null},"
    "\"vv1\":{\"$type\":\"double[]\",\"$value\":[1,2]},"
    "\"vv2\":{\"$type\":\"experimental.json_test.substruct\",\"$value\":{\"name\":\"z\"}},"
    "\"vv3\":{\"$type\":\"experimental.json_test.vec3[]\",\"$value\":[{\"x\":1,\"y\":2,\"z\":3}]},"
    "\"vv4\":{\"$type\":\"double[*]\",\"$value\":{\"dims\":[1,2],\"array\":[1,2]}},"
    "\"vv5\":{\"$type\":\"varvalue{string}\",\"$value\":{\"a\":{\"$type\":\"string\",\"$value\":\"b\"}}},"
    "\"vvnull\":null,"
    "\"vl\":[{\"$type\":\"string\",\"$value\":\"s\"},{\"$type\":\"int32[]\",\"$value\":[5]},null],"
    "\"dal\":[[1,2],[]],\"cl\":[\"red\",99]}";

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
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> la =
        RR_DYNAMIC_POINTER_CAST<MessageElementNestedElementList>(da);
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
    const char* valid[] = {"{}", "[]", "0", "-0", "1.5e-3", "\"\\u00e9\\ud83d\\ude00\"", "null", " [true,false] ",
                           "{\"a\":{\"b\":[1,{\"c\":null}]}}"};
    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); i++)
    {
        json::JsonDocument d;
        EXPECT_NO_THROW(d.parse(valid[i], std::strlen(valid[i]))) << valid[i];
    }
    const char* invalid[] = {"",           "// c\n1",      "/* c */ 1",     "[1,]",        "{\"a\":1,}",
                             "01",         "1.",           ".5",            "+1",          "NaN",
                             "Infinity",   "[1 2]",        "{\"a\" 1}",     "{a:1}",       "'a'",
                             "\"\\ud800\"", "\"\\udc00\"", "\"\\u12\"",     "\"\\x\"",     "\"a\nb\"",
                             "\"\xff\"",   "\"\xc0\xaf\"", "\"\xed\xa0\x80\"", "1 2",       "{\"a\":1,\"a\":2}",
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
    json::JsonWriter w(os, 0);
    for (int i = 0; i < 512; i++)
        w.begin_array();
    EXPECT_THROW(w.begin_array(), json::JsonError);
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
    EXPECT_EQ("100", json::FormatDouble(100.0));
    EXPECT_EQ("1e+21", json::FormatDouble(1e21));
    EXPECT_EQ("0.000001", json::FormatDouble(1e-6));
    EXPECT_EQ("1e-7", json::FormatDouble(1e-7));
    EXPECT_EQ("1.5e-7", json::FormatDouble(1.5e-7));
    EXPECT_EQ("123456789012345680000", json::FormatDouble(123456789012345678901.0));
    EXPECT_EQ("5e-324", json::FormatDouble(5e-324));
    EXPECT_EQ("1.7976931348623157e+308", json::FormatDouble(1.7976931348623157e308));
    EXPECT_EQ("0.3333333333333333", json::FormatDouble(1.0 / 3.0));
    EXPECT_EQ("0.33333334", json::FormatSingle(1.0f / 3.0f));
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
    EXPECT_EQ("0", c.EncodeValue(c.DecodeValue("-0", "int32"), "int32"));
    // Enums by number, name and object, preferring the number
    std::string ct = "experimental.json_test.color";
    EXPECT_EQ("\"blue\"", c.EncodeValue(c.DecodeValue("10", ct), ct));
    EXPECT_EQ("\"blue\"", c.EncodeValue(c.DecodeValue("\"blue\"", ct), ct));
    EXPECT_EQ("\"red\"", c.EncodeValue(c.DecodeValue("{\"value\":1,\"name\":\"blue\"}", ct), ct));
    EXPECT_EQ("-3", c.EncodeValue(c.DecodeValue("{\"value\":-3}", ct), ct));
    // Envelopes with metadata and a matching $type
    EXPECT_EQ("1.5", c.EncodeValue(c.DecodeValue("{\"$type\":\"double\",\"$value\":1.5,\"$units\":\"s\"}", "double"),
                                   "double"));
    EXPECT_EQ("1.5", c.EncodeValue(c.DecodeValue("{\"$b64value\":\"AAAAAAAA+D8=\"}", "double"), "double"));
    // Pod fixed multidimarray field as a flat array
    std::string pp_flat = "{\"a\":1,\"b\":[1,2,3],\"c\":[4],\"d\":[1,2,3,4],\"e\":{\"x\":1,\"y\":2,\"z\":3},"
                          "\"f\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4,\"y\":5,\"z\":6}]}";
    EXPECT_EQ(PP_JSON, c.EncodeValue(c.DecodeValue(pp_flat, "experimental.json_test.pp"), "experimental.json_test.pp"));
    // Unknown structure fields with valid names are ignored
    EXPECT_EQ("{\"name\":\"a\"}", c.EncodeValue(c.DecodeValue("{\"name\":\"a\",\"extra_1\":[1]}",
                                                              "experimental.json_test.substruct"),
                                                "experimental.json_test.substruct"));
    // Envelopes deeper inside values
    EXPECT_EQ("[1,2]", c.EncodeValue(c.DecodeValue("{\"$value\":[1,2]}", "double[]"), "double[]"));
    EXPECT_EQ("[\"a\"]", c.EncodeValue(c.DecodeValue("[{\"$value\":\"a\",\"$note\":1}]", "string{list}"),
                                       "string{list}"));
    // Concrete types in varvalue other than the canonical ones
    EXPECT_EQ("[{\"$type\":\"double[]\",\"$value\":[2]}]",
              c.EncodeValue(c.DecodeValue("[{\"$type\":\"double\",\"$value\":2}]", "varvalue{list}"),
                            "varvalue{list}"));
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

// ---------------------------------------------------------------- documents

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
    EXPECT_NO_THROW(c.DecodeDocument(
        "{\"$schema\":\"https://robotraconteur.com/schemas/json/1.7/robotraconteur.schema.json\","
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
    EXPECT_EQ(MessageFlags_Version2Compat, m->header->MessageFlags);
    RR_INTRUSIVE_PTR<MessageElement> el = m->entries.at(0)->elements.at(0);
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> l = el->CastDataToNestedList(DataTypes_structure_t);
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
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        if (std::strstr(bad[i], "$messageelement"))
            EXPECT_THROW(c.DecodeMessageElement(bad[i]), InvalidArgumentException) << bad[i];
        else
            EXPECT_THROW(c.DecodeMessage(bad[i]), InvalidArgumentException) << bad[i];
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
