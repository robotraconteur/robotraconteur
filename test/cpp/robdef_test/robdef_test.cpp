
#include <limits>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/shared_array.hpp>

#include <gtest/gtest.h>
#include <RobotRaconteur/ServiceDefinition.h>
#include <RobotRaconteur/RobotRaconteurNode.h>
#include <boost/thread.hpp>
#include <boost/thread/barrier.hpp>
#include <boost/atomic.hpp>

using namespace RobotRaconteur;
using namespace std;

static std::string ReadFile(const std::string& fname)
{
    ifstream file(fname.c_str(), ios_base::in);

    if (!file.is_open())
        throw std::runtime_error("File not found");

    int8_t bom1, bom2, bom3;
    file >> bom1 >> bom2 >> bom3;
    if (!(bom1 == -17 && bom2 == -69 && bom3 == -65))
    {
        file.seekg(0, ifstream::beg);
    }

    stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return buffer.str();
}

TEST(RobDef, RobDefTest)
{
    RobotRaconteurNode::s()->SetLogLevel(RobotRaconteur_LogLevel_Debug);

    std::vector<std::string> robdef_filenames;
    robdef_filenames.push_back("com.robotraconteur.testing.TestService1.robdef");
    robdef_filenames.push_back("com.robotraconteur.testing.TestService2.robdef");
    robdef_filenames.push_back("com.robotraconteur.testing.TestService3.robdef");

    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
    BOOST_FOREACH (const std::string& fname, robdef_filenames)
    {
        std::string robdef_text;
        ASSERT_NO_THROW(robdef_text = ReadFile(ROBOTRACONTEUR_TEST_ROBDEF_DIR "/" + fname));
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(def->FromString(robdef_text));
        defs.push_back(def);
        std::string robdef_text2 = def->ToString();
        RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(def2->FromString(robdef_text2));
        defs2.push_back(def2);
    }

    ASSERT_NO_THROW(VerifyServiceDefinitions(defs));

    for (size_t i = 0; i < defs.size(); i++)
    {
        EXPECT_TRUE(CompareServiceDefinitions(defs[i], defs2[i]));
    }

    BOOST_FOREACH (RR_SHARED_PTR<ServiceDefinition> def, defs)
    {
        BOOST_FOREACH (RR_SHARED_PTR<ConstantDefinition> c, def->Constants)
        {
            if (c->Name == "strconst")
            {
                std::string strconst = c->ValueToString();
                std::cout << "strconst " << strconst << std::endl;

                std::string strconst2 = ConstantDefinition::EscapeString(strconst);
                std::string strconst3 = ConstantDefinition::UnescapeString(strconst2);

                EXPECT_EQ(strconst3, strconst);
            }

            if (c->Name == "int32const")
            {
                std::cout << "int32const: " << c->ValueToScalar<int32_t>() << std::endl;
            }

            if (c->Name == "int32const_array")
            {
                RR_INTRUSIVE_PTR<RRArray<int32_t> > a = c->ValueToArray<int32_t>();
                std::cout << "int32const_array: " << a->size() << std::endl;
            }

            if (c->Name == "doubleconst_array")
            {
                RR_INTRUSIVE_PTR<RRArray<double> > a = c->ValueToArray<double>();
                std::cout << "doubleconst_array: " << a->size() << std::endl;
            }

            if (c->Name == "structconst")
            {
                std::vector<ConstantDefinition_StructField> s = c->ValueToStructFields();
                BOOST_FOREACH (const ConstantDefinition_StructField& f, s)
                {
                    std::cout << f.Name << ": " << f.ConstantRefName << " ";
                }

                std::cout << std::endl;
            }
        }
    }

    RR_SHARED_PTR<ServiceDefinition> def1 = TryFindByName(defs, "com.robotraconteur.testing.TestService1");
    if (def1)
    {
        RR_SHARED_PTR<ServiceEntryDefinition> entry = TryFindByName(def1->Objects, "testroot");
        ASSERT_TRUE(entry);

        RR_SHARED_PTR<PropertyDefinition> p1 = rr_cast<PropertyDefinition>(TryFindByName(entry->Members, "d1"));
        EXPECT_EQ(p1->Direction(), MemberDefinition_Direction_both);

        RR_SHARED_PTR<PipeDefinition> p2 = rr_cast<PipeDefinition>(TryFindByName(entry->Members, "p1"));
        EXPECT_EQ(p2->Direction(), MemberDefinition_Direction_both);
        EXPECT_FALSE(p2->IsUnreliable());

        RR_SHARED_PTR<WireDefinition> w1 = rr_cast<WireDefinition>(TryFindByName(entry->Members, "w1"));
        EXPECT_EQ(w1->Direction(), MemberDefinition_Direction_both);

        RR_SHARED_PTR<MemoryDefinition> m1 = rr_cast<MemoryDefinition>(TryFindByName(entry->Members, "m1"));
        EXPECT_EQ(m1->Direction(), MemberDefinition_Direction_both);
    }

    RR_SHARED_PTR<ServiceDefinition> def2 = TryFindByName(defs, "com.robotraconteur.testing.TestService3");
    if (def2)
    {
        RR_SHARED_PTR<ServiceEntryDefinition> entry = TryFindByName(def2->Objects, "testroot3");
        ASSERT_TRUE(entry);

        RR_SHARED_PTR<PropertyDefinition> p1 = rr_cast<PropertyDefinition>(TryFindByName(entry->Members, "readme"));
        EXPECT_EQ(p1->Direction(), MemberDefinition_Direction_readonly);

        RR_SHARED_PTR<PropertyDefinition> p2 = rr_cast<PropertyDefinition>(TryFindByName(entry->Members, "writeme"));
        EXPECT_EQ(p2->Direction(), MemberDefinition_Direction_writeonly);

        RR_SHARED_PTR<PipeDefinition> p3 = rr_cast<PipeDefinition>(TryFindByName(entry->Members, "unreliable1"));
        EXPECT_EQ(p3->Direction(), MemberDefinition_Direction_readonly);
        EXPECT_TRUE(p3->IsUnreliable());

        RR_SHARED_PTR<WireDefinition> w1 = rr_cast<WireDefinition>(TryFindByName(entry->Members, "peekwire"));
        EXPECT_EQ(w1->Direction(), MemberDefinition_Direction_readonly);

        RR_SHARED_PTR<WireDefinition> w2 = rr_cast<WireDefinition>(TryFindByName(entry->Members, "pokewire"));
        EXPECT_EQ(w2->Direction(), MemberDefinition_Direction_writeonly);

        RR_SHARED_PTR<MemoryDefinition> m1 = rr_cast<MemoryDefinition>(TryFindByName(entry->Members, "readmem"));
        EXPECT_EQ(m1->Direction(), MemberDefinition_Direction_readonly);
    }
}

TEST(RobDef, IntegerArrayConstantValue)
{
    TypeDefinition t;
    t.FromString("int32[]");
    EXPECT_TRUE(ConstantDefinition::VerifyTypeAndValue(t, "{1, -2, 0x3}"));
    EXPECT_TRUE(ConstantDefinition::VerifyTypeAndValue(t, "{}"));
    EXPECT_FALSE(ConstantDefinition::VerifyTypeAndValue(t, "{:1, 2}"));
    EXPECT_FALSE(ConstantDefinition::VerifyTypeAndValue(t, "{1, :2}"));
}

TEST(RobDef, FromStringRecordsFirstLine)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString("# comment\nservice example.firstline\n\nstdver 0.10\n");
    EXPECT_EQ(def->ParseInfo.Line, "service example.firstline");
}

// this, self, and Me are reserved in every segment of a service name, also for the names reserved for Robot Raconteur,
// which are exempt from the rules on reserved prefixes only
TEST(RobDef, ReservedNamesInServiceNameSegments)
{
    const char* valid_defs[] = {
        "service example.thistle.selfish\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service RobotRaconteurTestService3.sub\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service RobotRaconteurServiceIndex\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service com.robotraconteur.objects.rrx\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service example.get_x.pipes\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
    };
    const char* invalid_defs[] = {
        "service com.this.x\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service this.d\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service a.self\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service Me.l0\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service RobotRaconteurTestService.this\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service experimental.pipe\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service object.x\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service com.end.x\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
        "service RobotRaconteurTestService.struct\n\nstdver 0.10\n\nstruct S\nfield int32 a\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, StdVerOnlyOnce)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_NO_THROW(def->FromString("service example.stdver\n\nstdver 0.10\n"));
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_THROW(def2->FromString("service example.stdver\n\nstdver 0.10\nstdver 0.9\n"),
                 ServiceDefinitionParseException);
}

TEST(RobDef, NumberOverflowThrowsParseException)
{
    RobotRaconteurVersion v;
    EXPECT_THROW(v.FromString("99999999999.0"), ServiceDefinitionParseException);
    RR_SHARED_PTR<TypeDefinition> t = RR_MAKE_SHARED<TypeDefinition>();
    EXPECT_THROW(t->FromString("double[99999999999] a"), ServiceDefinitionParseException);
    EXPECT_THROW(t->FromString("double[3000000000] a"), ServiceDefinitionParseException);
    EXPECT_THROW(t->FromString("double[99999999999-] a"), ServiceDefinitionParseException);
    EXPECT_THROW(t->FromString("double[2,99999999999] a"), ServiceDefinitionParseException);
    EXPECT_NO_THROW(t->FromString("double[2,3] a"));
}

// A negative value for an unsigned constant is out of range and must not wrap around. The value
// is rejected when the constant is parsed
TEST(RobDef, NegativeUnsignedConstantRejected)
{
    const char* valid_defs[] = {
        "constant uint16 A 65535\nconstant uint32 B 0xFFFFFFFF\nconstant uint64 C 18446744073709551615\nconstant int32 "
        "D -1\nconstant uint32[] E {0, 1, 0x2}\n",
        "constant uint8 A 255\nconstant uint8 B 0x0\nconstant uint8 C +5\nconstant uint8[] D {0, 0xFF}\n",
    };
    const char* invalid_defs[] = {
        "constant uint16 A -1\n",
        "constant uint32 A -1\n",
        "constant uint64 A -1\n",
        "constant uint32 A -0x1\n",
        "constant uint64 A -0x10\n",
        "constant uint8 A -1\n",
        "constant uint32[] A {1, -1}\n",
        "object O\nconstant uint16 A -2\nend\n",
        // uint8 converts through a wider type: a minus sign must still be rejected, also for zero
        "constant uint8 A -0\n",
        "constant uint8 A -0x0\n",
        "constant uint8[] A {1, -0}\n",
        "constant uint32 A -0\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.unsignedconst\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.unsignedconst\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, Int8Constants)
{
    std::string def_text = "service example.int8const\n\nstdver 0.10\n\n"
                           "constant uint8 u1 200\n"
                           "constant uint8 u2 0xC8\n"
                           "constant uint8 u3 5\n"
                           "constant int8 i1 -1\n"
                           "constant int8 i2 -128\n"
                           "constant uint8[] ua {10, 20, 255}\n"
                           "constant int8[] ia {-10, 127}\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    RR_SHARED_PTR<ConstantDefinition> c;
    c = TryFindByName(def->Constants, "u1");
    ASSERT_TRUE(c);
    EXPECT_EQ(c->ValueToScalar<uint8_t>(), 200);
    c = TryFindByName(def->Constants, "u2");
    ASSERT_TRUE(c);
    EXPECT_EQ(c->ValueToScalar<uint8_t>(), 200);
    c = TryFindByName(def->Constants, "u3");
    ASSERT_TRUE(c);
    EXPECT_EQ(c->ValueToScalar<uint8_t>(), 5);
    c = TryFindByName(def->Constants, "i1");
    ASSERT_TRUE(c);
    EXPECT_EQ(c->ValueToScalar<int8_t>(), -1);
    c = TryFindByName(def->Constants, "i2");
    ASSERT_TRUE(c);
    EXPECT_EQ(c->ValueToScalar<int8_t>(), -128);
    c = TryFindByName(def->Constants, "ua");
    ASSERT_TRUE(c);
    RR_INTRUSIVE_PTR<RRArray<uint8_t> > ua = c->ValueToArray<uint8_t>();
    ASSERT_EQ(ua->size(), 3u);
    EXPECT_EQ((*ua)[0], 10);
    EXPECT_EQ((*ua)[1], 20);
    EXPECT_EQ((*ua)[2], 255);
    c = TryFindByName(def->Constants, "ia");
    ASSERT_TRUE(c);
    RR_INTRUSIVE_PTR<RRArray<int8_t> > ia = c->ValueToArray<int8_t>();
    ASSERT_EQ(ia->size(), 2u);
    EXPECT_EQ((*ia)[0], -10);
    EXPECT_EQ((*ia)[1], 127);

    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_THROW(def2->FromString("service example.int8const2\n\nstdver 0.10\n\nconstant uint8 u1 256\n"),
                 ServiceDefinitionParseException);
    RR_SHARED_PTR<ServiceDefinition> def3 = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_THROW(def3->FromString("service example.int8const3\n\nstdver 0.10\n\nconstant int8 i1 128\n"),
                 ServiceDefinitionParseException);
}

// object and varobject are only valid as objref types
TEST(RobDef, ObjectTypesOnlyInObjRef)
{
    const char* valid_defs[] = {
        "object O\nobjref varobject a\nobjref O b\nobjref O{int32} c\nend\n",
    };
    const char* invalid_defs[] = {
        "struct S\nfield varobject a\nend\n",      "struct S\nfield object a\nend\n",
        "object O\nproperty varobject a\nend\n",   "object O\nproperty object a\nend\n",
        "object O\nfunction varobject f()\nend\n", "object O\nfunction void f(object a)\nend\n",
        "object O\nevent ev(varobject a)\nend\n",  "object O\npipe varobject p\nend\n",
        "object O\nwire object w\nend\n",          "object O\nproperty varobject{list} a\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.objecttypes\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.objecttypes\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, ObjRefArrayWithContainerRejected)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    RR_SHARED_PTR<ServiceEntryDefinition> entry = RR_MAKE_SHARED<ServiceEntryDefinition>(def);
    RR_SHARED_PTR<ObjRefDefinition> o = RR_MAKE_SHARED<ObjRefDefinition>(entry);
    EXPECT_NO_THROW(o->FromString("objref varobject[] x"));
    RR_SHARED_PTR<ObjRefDefinition> o2 = RR_MAKE_SHARED<ObjRefDefinition>(entry);
    EXPECT_THROW(o2->FromString("objref varobject[]{string} x"), ServiceDefinitionParseException);
}

// Memory members cannot have a container type
// A maximum array length must be positive. [0-] was stored the same as [], so memory and objref members accepted
// it and printed it back as [].
TEST(RobDef, ZeroMaxArrayLengthRejected)
{
    const char* valid_defs[] = {
        "object O\nmemory int32[] m\nobjref O[] o\nproperty double[3-] p\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nmemory int32[0-] m\nend\n",     "object O\nobjref O[0-] o\nend\n",
        "object O\nobjref varobject[0-] o\nend\n", "struct S\nfield double[0-] a\nend\n",
        "object O\nproperty double[0-] p\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.zeromax\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.zeromax\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, MemoryContainerRejected)
{
    const char* valid_defs[] = {
        "object O\nmemory double[] m\nmemory int32[*] m2\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nmemory double[]{list} m\nend\n",
        "object O\nmemory double[]{int32} m\nend\n",
        "object O\nmemory double[]{string} m\nend\n",
        "object O\nmemory int32[*]{list} m\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.memorycontainer\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.memorycontainer\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, PipeUnreliableOptionPerPipe)
{
    std::string def_text = "service example.unreliableoption\n\n"
                           "object obj\n"
                           "option pipe p1 unreliable\n"
                           "option pipe p2 unreliable\n"
                           "pipe double p1\n"
                           "pipe double p2\n"
                           "pipe double p3\n"
                           "end\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    RR_SHARED_PTR<ServiceEntryDefinition> obj = TryFindByName(def->Objects, "obj");
    ASSERT_TRUE(obj);
    RR_SHARED_PTR<PipeDefinition> p1 = rr_cast<PipeDefinition>(TryFindByName(obj->Members, "p1"));
    RR_SHARED_PTR<PipeDefinition> p2 = rr_cast<PipeDefinition>(TryFindByName(obj->Members, "p2"));
    RR_SHARED_PTR<PipeDefinition> p3 = rr_cast<PipeDefinition>(TryFindByName(obj->Members, "p3"));
    EXPECT_TRUE(p1->IsUnreliable());
    EXPECT_TRUE(p2->IsUnreliable());
    EXPECT_FALSE(p3->IsUnreliable());
}

TEST(RobDef, PipeUnreliableModifierAndOptionWarning)
{
    std::string def_text = "service example.unreliablemodifier\n\n"
                           "object obj\n"
                           "option pipe q2 unreliable\n"
                           "pipe double q1 [unreliable]\n"
                           "pipe double q2 [unreliable]\n"
                           "end\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    ASSERT_NO_THROW(VerifyServiceDefinitions(defs, warnings));
    size_t combination_warnings = 0;
    for (size_t i = 0; i < warnings.size(); i++)
    {
        if (warnings[i].ShortMessage == "Invalid member modifier combination: [unreliable]")
            combination_warnings++;
    }
    // Only q2 has both the modifier and the legacy option
    EXPECT_EQ(combination_warnings, 1u);
}

// Modifiers must be unique, or have different parameters when the name is repeated. A repeated known modifier
// already gave a warning; a repeated unknown modifier with the same parameters gave none.
TEST(RobDef, RepeatedUnknownModifierWarning)
{
    const char* defs_text[] = {
        "object O\nproperty int32 a [m(1), m(1)]\nend\n", "object O\nproperty int32 a [m(1), m( 1 )]\nend\n",
        "object O\nproperty int32 a [m, m]\nend\n",       "object O\nproperty int32 a [m(1), m(2)]\nend\n",
        "object O\nproperty int32 a [m, n]\nend\n",
    };
    const size_t expected_warnings[] = {1, 1, 1, 0, 0};
    for (size_t i = 0; i < sizeof(defs_text) / sizeof(defs_text[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(
            def->FromString(std::string("service example.repeatedmodifier\n\nstdver 0.10\n\n") + defs_text[i]));
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        std::vector<ServiceDefinitionParseException> warnings;
        ASSERT_NO_THROW(VerifyServiceDefinitions(defs, warnings)) << defs_text[i];
        size_t combination_warnings = 0;
        for (size_t j = 0; j < warnings.size(); j++)
        {
            if (warnings[j].ShortMessage.find("Invalid member modifier combination") == 0)
                combination_warnings++;
        }
        EXPECT_EQ(combination_warnings, expected_warnings[i]) << defs_text[i];
    }
}

TEST(RobDef, PhysicalActionModifiers)
{
    std::string def_text = "service example.physicalaction\n\n"
                           "stdver 0.10\n\n"
                           "object obj\n"
                           "property double p1 [actuates]\n"
                           "property double p2 [influences, nolockread]\n"
                           "function void f1() [actuates, influences]\n"
                           "pipe double q1 [writeonly, actuates]\n"
                           "wire double w1 [writeonly, actuates]\n"
                           "memory double[] m1 [influences]\n"
                           "property double p3 [readonly, actuates]\n"
                           "wire double w2 [influences, readonly]\n"
                           "function void f2() [actuates, actuates]\n"
                           "event e1() [actuates]\n"
                           "callback void c1() [influences]\n"
                           "objref obj o1 [actuates]\n"
                           "end\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    ASSERT_NO_THROW(VerifyServiceDefinitions(defs, warnings));

    std::map<std::string, size_t> counts;
    for (size_t i = 0; i < warnings.size(); i++)
    {
        counts[warnings[i].ShortMessage]++;
    }
    EXPECT_EQ(counts["Invalid member modifier combination: [readonly,actuates]"], 1u);
    EXPECT_EQ(counts["Invalid member modifier combination: [readonly,influences]"], 1u);
    EXPECT_EQ(counts["Invalid member modifier combination: [actuates]"], 1u);
    // Events, callbacks, and objrefs do not take the physical action modifiers
    EXPECT_EQ(counts["Unknown member modifier: [actuates]"], 2u);
    EXPECT_EQ(counts["Unknown member modifier: [influences]"], 1u);
    EXPECT_EQ(warnings.size(), 6u);
}

TEST(RobDef, ExceptionMessagesIncludeLocation)
{
    ServiceDefinitionParseInfo info;
    info.ServiceName = "example.messages";
    info.LineNumber = 12;
    info.Line = "object foo";

    ServiceDefinitionParseException e1("parse problem", info);
    EXPECT_EQ(std::string(e1.what()), "Parse error on line 12 in example.messages: parse problem");
    EXPECT_EQ(e1.ToString(), "Parse error on line 12 in example.messages: parse problem");

    ServiceDefinitionVerifyException e2("verify problem", info);
    EXPECT_EQ(std::string(e2.what()), "Verify error on line 12 in example.messages: verify problem");
    EXPECT_EQ(e2.ToString(), "Verify error on line 12 in example.messages: verify problem");
}

TEST(RobDef, ExceptionDefinitionKeepsService)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString("service example.exceptionservice\n\nstdver 0.10\n\nexception MyError\n"));
    ASSERT_EQ(def->Exceptions.size(), 1u);
    EXPECT_EQ(def->Exceptions[0]->Name, "MyError");
    EXPECT_EQ(def->Exceptions[0]->service.lock(), def);
}

// A type must not be aliased more than once. A repeated import is only a warning, since released
// service definitions contain them
TEST(RobDef, DuplicateImportAndAliasRejected)
{
    const char* extra_defs[] = {
        "service example.imported\n\nstdver 0.10\n\nstruct A\nfield int32 a\nend\nstruct B\nfield int32 b\nend\n",
    };
    const char* valid_defs[] = {
        "import example.imported\n\nusing example.imported.A\nusing example.imported.B as C\n\nstruct S\nfield A "
        "a\nfield C c\nend\n",
    };
    const char* invalid_defs[] = {
        "import example.imported\n\nusing example.imported.A\nusing example.imported.A as C\n\nstruct S\nfield int32 "
        "a\nend\n",
        "import example.imported\n\nusing example.imported.A as C\nusing example.imported.A as D\n\nstruct S\nfield "
        "int32 a\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        for (size_t j = 0; j < sizeof(extra_defs) / sizeof(extra_defs[0]); j++)
        {
            RR_SHARED_PTR<ServiceDefinition> d2 = RR_MAKE_SHARED<ServiceDefinition>();
            d2->FromString(extra_defs[j]);
            defs.push_back(d2);
        }
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.dupimport\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        for (size_t j = 0; j < sizeof(extra_defs) / sizeof(extra_defs[0]); j++)
        {
            RR_SHARED_PTR<ServiceDefinition> d2 = RR_MAKE_SHARED<ServiceDefinition>();
            d2->FromString(extra_defs[j]);
            defs.push_back(d2);
        }
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.dupimport\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, DuplicateImportWarning)
{
    RR_SHARED_PTR<ServiceDefinition> imported = RR_MAKE_SHARED<ServiceDefinition>();
    imported->FromString("service example.imported\n\nstdver 0.10\n\nstruct A\nfield int32 a\nend\n");
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString("service example.dupimport\n\nstdver 0.10\n\nimport example.imported\nimport "
                    "example.imported\n\nstruct S\nfield example.imported.A a\nend\n");
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(imported);
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs, warnings));
    bool found = false;
    for (size_t i = 0; i < warnings.size(); i++)
    {
        if (std::string(warnings[i].what()).find("more than once") != std::string::npos)
            found = true;
    }
    EXPECT_TRUE(found);
}

// using brings imported types into scope. A constant is not a type, and imported constants cannot be used, so using a
// constant is rejected. Exceptions are types and can be used.
TEST(RobDef, UsingConstantRejected)
{
    const char* extra_defs[] = {
        "service example.imported\n\nstdver 0.10\n\nconstant int32 C 5\nexception E\n\nstruct A\nfield int32 a\nend\n",
    };
    const char* valid_defs[] = {
        "import example.imported\n\nusing example.imported.A\nusing example.imported.E\n\nstruct S\nfield A a\nend\n",
    };
    const char* invalid_defs[] = {
        "import example.imported\n\nusing example.imported.C\n\nstruct S\nfield int32 a\nend\n",
        "import example.imported\n\nusing example.imported.C as K\n\nstruct S\nfield int32 a\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        for (size_t j = 0; j < sizeof(extra_defs) / sizeof(extra_defs[0]); j++)
        {
            RR_SHARED_PTR<ServiceDefinition> d2 = RR_MAKE_SHARED<ServiceDefinition>();
            d2->FromString(extra_defs[j]);
            defs.push_back(d2);
        }
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.usingconst\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        for (size_t j = 0; j < sizeof(extra_defs) / sizeof(extra_defs[0]); j++)
        {
            RR_SHARED_PTR<ServiceDefinition> d2 = RR_MAKE_SHARED<ServiceDefinition>();
            d2->FromString(extra_defs[j]);
            defs.push_back(d2);
        }
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.usingconst\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, UsingAsMultipleBlanks)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    RR_SHARED_PTR<UsingDefinition> u1 = RR_MAKE_SHARED<UsingDefinition>(def);
    ASSERT_NO_THROW(u1->FromString("using c.d  as e"));
    EXPECT_EQ(u1->QualifiedName, "c.d");
    EXPECT_EQ(u1->UnqualifiedName, "e");
    RR_SHARED_PTR<UsingDefinition> u2 = RR_MAKE_SHARED<UsingDefinition>(def);
    ASSERT_NO_THROW(u2->FromString("using c.d as  e"));
    EXPECT_EQ(u2->QualifiedName, "c.d");
    EXPECT_EQ(u2->UnqualifiedName, "e");
    RR_SHARED_PTR<UsingDefinition> u3 = RR_MAKE_SHARED<UsingDefinition>(def);
    ASSERT_NO_THROW(u3->FromString("using c.d as\te"));
    EXPECT_EQ(u3->UnqualifiedName, "e");
}

// An implementing object must declare the constants of the implemented object
TEST(RobDef, ImplementsChecksConstants)
{
    const char* valid_defs[] = {
        "object A\nconstant int32 C 1\nconstant string S \"s\"\nproperty int32 p\nend\n\nobject B\nimplements "
        "A\nconstant int32 C 1\nconstant string S \"s\"\nconstant double D 2.5\nproperty int32 p\nend\n",
        "object A\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant int32 C 1\nproperty int32 p\nend\n",
    };
    const char* invalid_defs[] = {
        "object A\nconstant int32 C 1\nproperty int32 p\nend\n\nobject B\nimplements A\nproperty int32 p\nend\n",
        "object A\nconstant int32 C 1\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant int32 C 2\nproperty "
        "int32 p\nend\n",
        "object A\nconstant int32 C 1\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant uint32 C 1\nproperty "
        "int32 p\nend\n",
        "object A\nconstant int32 C 1\nend\n\nobject B\nimplements A\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.implconst\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.implconst\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

// Blanks inside a modifier or a constant value are not significant, so an implementing object may write them
// differently. Blanks inside a string constant are part of the value.
TEST(RobDef, ImplementsIgnoresBlanks)
{
    const char* valid_defs[] = {
        "object A\nproperty double x [m(1,2)]\nend\n\nobject B\nimplements A\nproperty double x [m( 1 , 2 )]\nend\n",
        "object A\nconstant int32[] C {1,2}\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant int32[] C { 1, "
        "2 }\nproperty int32 p\nend\n",
        "object A\nconstant int32 K 1\nconstant struct S {a:K}\nproperty int32 p\nend\n\nobject B\nimplements "
        "A\nconstant int32 K 1\nconstant struct S { a: K }\nproperty int32 p\nend\n",
        "object A\nconstant int32[] C {1, 2}\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant int32[] C {1, "
        "\\\n    2}\nproperty int32 p\nend\n",
        "object A\nconstant string S \"a \\\" b\"\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant string S "
        "\"a \\\" b\"\nproperty int32 p\nend\n",
    };
    const char* invalid_defs[] = {
        "object A\nconstant string S \"a b\"\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant string S "
        "\"ab\"\nproperty int32 p\nend\n",
        "object A\nproperty double x [m(1,2)]\nend\n\nobject B\nimplements A\nproperty double x [m(12)]\nend\n",
        "object A\nconstant int32[] C {1,2}\nproperty int32 p\nend\n\nobject B\nimplements A\nconstant int32[] C "
        "{12}\nproperty int32 p\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.implblanks\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.implblanks\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, RecursiveImplementsNotThroughRoot)
{
    std::string def_text = "service example.implementscycle\n\nstdver 0.10\n\n"
                           "object A\n"
                           "implements B\n"
                           "end\n\n"
                           "object B\n"
                           "implements C\n"
                           "end\n\n"
                           "object C\n"
                           "implements B\n"
                           "end\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_THROW(VerifyServiceDefinitions(defs), ServiceDefinitionVerifyException);
}

TEST(RobDef, VerifyImportsChainNotExponential)
{
    // Each definition imports all earlier definitions. Without memoization the import tree has 2^N nodes.
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    for (int i = 0; i < 40; i++)
    {
        std::stringstream ss;
        ss << "service example.importchain" << i << "\n\nstdver 0.10\n\n";
        for (int j = 0; j < i; j++)
        {
            ss << "import example.importchain" << j << "\n";
        }
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(def->FromString(ss.str()));
        defs.push_back(def);
    }
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));
}

TEST(RobDef, VerifyImportsCycleStillDetected)
{
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    RR_SHARED_PTR<ServiceDefinition> d1 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(d1->FromString("service example.importcycle1\n\nstdver 0.10\nimport example.importcycle2\n"));
    RR_SHARED_PTR<ServiceDefinition> d2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(d2->FromString("service example.importcycle2\n\nstdver 0.10\nimport example.importcycle3\n"));
    RR_SHARED_PTR<ServiceDefinition> d3 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(d3->FromString("service example.importcycle3\n\nstdver 0.10\nimport example.importcycle2\n"));
    defs.push_back(d1);
    defs.push_back(d2);
    defs.push_back(d3);
    EXPECT_THROW(VerifyServiceDefinitions(defs), ServiceDefinitionVerifyException);
}

TEST(RobDef, EstimatePodPackedElementSizeRecursivePod)
{
    // Definitions pulled from a service are not verified, so EstimatePodPackedElementSize must not
    // recurse forever on a recursive pod
    std::string def_text = "service example.recursivepod\n\nstdver 0.10\n\n"
                           "pod A\nfield A a\nend\n\n"
                           "pod B\nfield C c\nend\n\n"
                           "pod C\nfield B[2] b\nend\n\n"
                           "pod D\nfield double[2,3] x\nfield int32 y\nend\n\n"
                           "pod E\nfield D d1\nfield D[3] d2\nend\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);

    RR_SHARED_PTR<ServiceEntryDefinition> a = TryFindByName(def->Pods, "A");
    RR_SHARED_PTR<ServiceEntryDefinition> b = TryFindByName(def->Pods, "B");
    RR_SHARED_PTR<ServiceEntryDefinition> d = TryFindByName(def->Pods, "D");
    RR_SHARED_PTR<ServiceEntryDefinition> e = TryFindByName(def->Pods, "E");
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);
    ASSERT_TRUE(d);
    ASSERT_TRUE(e);
    EXPECT_ANY_THROW(EstimatePodPackedElementSize(a, defs));
    EXPECT_ANY_THROW(EstimatePodPackedElementSize(b, defs));
    size_t d_size = 0;
    EXPECT_NO_THROW(d_size = EstimatePodPackedElementSize(d, defs));
    EXPECT_GT(d_size, 6 * sizeof(double) + sizeof(int32_t));
    size_t e_size = 0;
    EXPECT_NO_THROW(e_size = EstimatePodPackedElementSize(e, defs));
    EXPECT_GT(e_size, 4 * d_size);
}

static EnumDefinitionValue MakeEnumDefinitionValue(const std::string& name, int32_t value)
{
    EnumDefinitionValue v;
    v.Name = name;
    v.Value = value;
    return v;
}

// VerifyValues must handle empty and single-value enums, and still find duplicate names and values. It used
// Values.end()-- (a no-op on a temporary that decremented the end iterator of an empty vector)
TEST(RobDef, EnumVerifyValues)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    EnumDefinition e(def);
    EXPECT_TRUE(e.VerifyValues());

    e.Values.push_back(MakeEnumDefinitionValue("a", 1));
    EXPECT_TRUE(e.VerifyValues());

    e.Values.push_back(MakeEnumDefinitionValue("b", 2));
    e.Values.push_back(MakeEnumDefinitionValue("c", 3));
    EXPECT_TRUE(e.VerifyValues());

    e.Values.push_back(MakeEnumDefinitionValue("d", 3));
    EXPECT_FALSE(e.VerifyValues());

    e.Values.back() = MakeEnumDefinitionValue("a", 4);
    EXPECT_FALSE(e.VerifyValues());
}

TEST(RobDef, OptionBeforeStdver)
{
    // stdver must come right after the service line, also when an option precedes it
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        EXPECT_THROW(def->FromString("service a.b\noption foo\nstdver 0.9.2\n"), ServiceDefinitionParseException);
    }
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        EXPECT_THROW(def->FromString("service a.b\noption foo\nstdver 0.9\n"), ServiceDefinitionParseException);
    }

    // Options without stdver, or after a stdver < 0.9.2, are still accepted (deprecated)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        EXPECT_NO_THROW(def->FromString("service a.b\noption foo\n"));
        EXPECT_EQ(def->Options.size(), 1u);
    }
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        EXPECT_NO_THROW(def->FromString("service a.b\nstdver 0.9\noption foo\n"));
        EXPECT_EQ(def->Options.size(), 1u);
        RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
        EXPECT_NO_THROW(def2->FromString(def->ToString()));
        EXPECT_EQ(def2->Options.size(), 1u);
    }
}

// Commas separate enum values: one comma may end a line when another value follows, and no comma may follow the
// last value. All trailing commas used to be removed, so a = 0,, and a comma before end were accepted.
TEST(RobDef, EnumTrailingCommaRejected)
{
    const char* valid_defs[] = {
        "enum E\na = 0,\nb = 1\nend\n",
        "enum E\na = 0, b = 1\nend\n",
        "enum E\na = 0 ,\nb\nend\n",
        "enum E\na = 0,\n\n## doc\nb,\n    c = 5\nend\n",
    };
    const char* invalid_defs[] = {
        "enum E\na = 0,,\nb = 1\nend\n",    "enum E\na = 0,,\nend\n",        "enum E\na = 0, ,\nb = 1\nend\n",
        "enum E\na = 0,\n,\nb = 1\nend\n",  "enum E\na = 0, b = 1,\nend\n",  "enum E\na = 0,\nend\n",
        "enum E\na = 0,\nb = 1 ,\n\nend\n", "enum E\na = 0\n, b = 1\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.enumcommas\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.enumcommas\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, EnumMinInt32HexRoundTrip)
{
    // The most negative hex enum value is printed by negating it, which must not overflow int32_t
    std::string def_text = "service test.enummin\n\nenum E\n    a = -0x80000000,\n    b = 0x7fffffff\nend\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString(def_text);
    ASSERT_EQ(def->Enums.size(), 1U);
    ASSERT_EQ(def->Enums.at(0)->Values.size(), 2U);
    EXPECT_EQ(def->Enums.at(0)->Values.at(0).Value, (std::numeric_limits<int32_t>::min)());
    std::string def_str = def->ToString();
    EXPECT_NE(def_str.find("a = -0x80000000"), std::string::npos);
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    def2->FromString(def_str);
    EXPECT_EQ(def2->Enums.at(0)->Values.at(0).Value, (std::numeric_limits<int32_t>::min)());
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}

// Documentation comment lines are removed before line continuations are joined, so a documentation comment that
// ends in a backslash does not swallow the next line. Inside a block it used to, and the next field, constant, enum
// value or end silently disappeared.
TEST(RobDef, DocstringBackslashInBlock)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    ASSERT_NO_THROW({
        def->FromString("service example.docbackslash\n\nstdver 0.10\n\n"
                        "enum E\n## enum doc \\\na = 1,\nb = 2\nend\n\n"
                        "struct S\n## path C:\\\nconstant int32 C 3\n## doc \\\nfield int32 a\n"
                        "field int32 b\n## last \\\nend\n\n"
                        "object O\n## member doc \\\nproperty int32 p\nend\n");
        VerifyServiceDefinitions(defs);
    });
    ASSERT_EQ(def->Enums.size(), 1u);
    ASSERT_EQ(def->Enums[0]->Values.size(), 2u);
    EXPECT_EQ(def->Enums[0]->Values[0].Name, "a");
    ASSERT_EQ(def->Structures.size(), 1u);
    ASSERT_EQ(def->Structures[0]->Constants.size(), 1u);
    ASSERT_EQ(def->Structures[0]->Members.size(), 2u);
    EXPECT_EQ(def->Structures[0]->Members[0]->Name, "a");
    EXPECT_NE(def->Structures[0]->Members[0]->DocString.find("doc \\"), std::string::npos);
    ASSERT_EQ(def->Objects.size(), 1u);
    ASSERT_EQ(def->Objects[0]->Members.size(), 1u);
    EXPECT_EQ(def->Objects[0]->Members[0]->Name, "p");
}

TEST(RobDef, LineContinuationLineNumbers)
{
    // The lines joined by a line continuation were counted as one line, so every later line number was low
    std::string def_text = "service example.continuation\n" // 1
                           "\n"                             // 2
                           "stdver 0.10\n"                  // 3
                           "\n"                             // 4
                           "constant double[] c {1, \\\n"   // 5
                           " 2}\n"                          // 6
                           "object O\n"                     // 7
                           "function void f(double a, \\\n" // 8
                           "  double b, \\\n"               // 9
                           "  double c)\n"                  // 10
                           "property double p\n"            // 11
                           "end\n";                         // 12
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    ASSERT_EQ(def->Objects.size(), 1u);
    EXPECT_EQ(def->Objects[0]->ParseInfo.LineNumber, 7);
    ASSERT_EQ(def->Objects[0]->Members.size(), 2u);

    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    try
    {
        def2->FromString(def_text + "struct S\nfield !bad\nend\n");
        FAIL() << "Expected ServiceDefinitionParseException";
    }
    catch (ServiceDefinitionParseException& e)
    {
        EXPECT_EQ(e.ParseInfo.LineNumber, 14);
    }
}

// A line that is joined by a continuation is a statement, even if it would otherwise be a comment line. A line that is
// only a backslash followed by a comment line used to be read as a comment inside a block.
TEST(RobDef, ContinuationIntoCommentLineRejected)
{
    const char* valid_defs[] = {
        "struct S\nfield int32 a\n# comment \\\nfield int32 b\nend\n",
        "struct S\nfield int32 \\\na\nend\n",
    };
    const char* invalid_defs[] = {
        "struct S\nfield int32 a\n\\\n# not a comment after joining\nend\n",
        "struct S\nfield int32 a\n\\\n## not documentation\nend\n",
        "\\\n# top level\nstruct S\nfield int32 a\nend\n",
        "struct S\nfield int32 a \\\n# note\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.continuationcomment\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.continuationcomment\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, RecursionCheckUsesQualifiedNames)
{
    // A pod or namedarray that contains a type with the same name from another service definition is not
    // recursive
    RR_SHARED_PTR<ServiceDefinition> def1 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def1->FromString("service example.samename1\n\nstdver 0.10\n\n"
                                     "pod A\nfield double x\nend\n\n"
                                     "namedarray V\nfield double x\nfield double y\nend\n"));
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def2->FromString("service example.samename2\n\nstdver 0.10\n\nimport example.samename1\n\n"
                                     "pod A\nfield example.samename1.A a\nend\n\n"
                                     "namedarray V\nfield example.samename1.V v\nfield double z\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def1);
    defs.push_back(def2);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));
    EXPECT_EQ(GetNamedArrayElementTypeAndCount(def2->NamedArrays.at(0), defs).get<1>(), 3u);

    // Recursion is still detected
    RR_SHARED_PTR<ServiceDefinition> def3 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def3->FromString("service example.samename3\n\nstdver 0.10\n\n"
                                     "pod A\nfield B b\nend\n\npod B\nfield A a\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs3;
    defs3.push_back(def3);
    EXPECT_THROW(VerifyServiceDefinitions(defs3), ServiceDefinitionVerifyException);
    RR_SHARED_PTR<ServiceDefinition> def4 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def4->FromString("service example.samename4\n\nstdver 0.10\n\n"
                                     "namedarray V\nfield W w\nend\n\nnamedarray W\nfield V v\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs4;
    defs4.push_back(def4);
    EXPECT_THROW(VerifyServiceDefinitions(defs4), ServiceDefinitionVerifyException);
}

TEST(RobDef, EnumImplicitValueOverflow)
{
    // The implicit value after 2147483647 overflowed int32_t
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_THROW(def->FromString("service example.enumoverflow\n\nstdver 0.10\n\nenum E\na = 2147483647,\nb\nend\n"),
                 ServiceDefinitionParseException);
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(
        def2->FromString("service example.enumoverflow\n\nstdver 0.10\n\nenum E\na = 2147483646,\nb\nend\n"));
    EXPECT_EQ(def2->Enums.at(0)->Values.at(1).Value, 2147483647);
}

TEST(RobDef, NamedArrayElementCountNotZero)
{
    // A zero length field gave the namedarray an element count of zero
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(
        def->FromString("service example.namedarrayzero\n\nstdver 0.10\n\nnamedarray N\nfield double[0] a\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_THROW(GetNamedArrayElementTypeAndCount(def->NamedArrays.at(0), defs), ServiceDefinitionException);
    EXPECT_THROW(VerifyServiceDefinitions(defs), ServiceDefinitionVerifyException);

    // 65536^4 elements wrapped to an element count of zero
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def2->FromString("service example.namedarraywrap\n\nstdver 0.10\n\n"
                                     "namedarray N1\nfield double[65536] a\nend\n"
                                     "namedarray N2\nfield N1[65536] a\nend\n"
                                     "namedarray N3\nfield N2[65536] a\nend\n"
                                     "namedarray N4\nfield N3[65536] a\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
    defs2.push_back(def2);
    if (sizeof(size_t) == 8)
    {
        boost::tuple<DataTypes, size_t> c3 = GetNamedArrayElementTypeAndCount(def2->NamedArrays.at(2), defs2);
        EXPECT_EQ(c3.get<1>(), static_cast<size_t>(1) << 48);
    }
    EXPECT_THROW(GetNamedArrayElementTypeAndCount(def2->NamedArrays.at(3), defs2), ServiceDefinitionException);
    EXPECT_THROW(VerifyServiceDefinitions(defs2), ServiceDefinitionVerifyException);

    // Ordinary namedarrays are unchanged
    RR_SHARED_PTR<ServiceDefinition> def3 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def3->FromString("service example.validnamedarray\n\nstdver 0.10\n\n"
                                     "namedarray V\nfield double x\nfield double[3] y\nend\n"
                                     "namedarray T\nfield V[2] v\nfield V w\nfield double s\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs3;
    defs3.push_back(def3);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs3));
    EXPECT_EQ(GetNamedArrayElementTypeAndCount(def3->NamedArrays.at(1), defs3).get<1>(), 13u);
}

static bool RobDefTest_ParseMember(const std::string& member, std::vector<std::string>* modifiers = NULL,
                                   size_t* param_count = NULL)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    try
    {
        def->FromString("service example.commalist\n\nstdver 0.10\n\nobject O\n" + member + "\nend\n");
    }
    catch (ServiceDefinitionParseException&)
    {
        return false;
    }
    RR_SHARED_PTR<MemberDefinition> m = def->Objects.at(0)->Members.at(0);
    if (modifiers)
        *modifiers = m->Modifiers;
    RR_SHARED_PTR<FunctionDefinition> f = RR_DYNAMIC_POINTER_CAST<FunctionDefinition>(m);
    if (param_count && f)
        *param_count = f->Parameters.size();
    return true;
}

TEST(RobDef, ModifierCountLimits)
{
    // At most 32 modifiers on a member and 16 parameters on a modifier: the modifier checks are not all linear in
    // these counts, and the parameter pattern backtracked exponentially on a long failing list (CORE-V140-22..24)
    std::string mods;
    for (int i = 0; i < 32; i++)
    {
        mods += (i ? "," : "") + std::string("m") + boost::lexical_cast<std::string>(i);
    }
    std::vector<std::string> modifiers;
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [" + mods + "]", &modifiers));
    EXPECT_EQ(modifiers.size(), 32u);
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [" + mods + ",m32]"));

    std::string params = "1";
    for (int i = 1; i < 16; i++)
    {
        params += ",1";
    }
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [x(" + params + ")]", &modifiers));
    ASSERT_EQ(modifiers.size(), 1u);
    EXPECT_EQ(modifiers[0], "x(" + params + ")");
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(" + params + ",1)]"));

    // The worst failing list under the limits stays fast without relying on the pattern
    std::string bad = "x(" + params.substr(2) + ",+)";
    std::string bad_mods = bad;
    for (int i = 1; i < 32; i++)
    {
        bad_mods += "," + bad;
    }
    boost::posix_time::ptime start = boost::posix_time::microsec_clock::universal_time();
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [" + bad_mods + "]"));
    double elapsed = (boost::posix_time::microsec_clock::universal_time() - start).total_milliseconds() / 1000.0;
    EXPECT_LT(elapsed, 2.0);
}

// Modifier names and name parameters are NAMEs: keywords and the reserved names this, self, and Me are rejected
TEST(RobDef, ModifierNamesNotKeywords)
{
    const char* valid_defs[] = {
        "object O\nconstant int32 K 1\nproperty int32 a [readonly, m(K, 2), rr_custom, get_x]\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nproperty int32 a [function]\nend\n",          "object O\nproperty int32 a [m(void)]\nend\n",
        "object O\nproperty int32 a [import(1), urgent]\nend\n", "object O\nproperty int32 a [self]\nend\n",
        "object O\nproperty int32 a [m(this)]\nend\n",           "struct S\nfield int32 a [int16]\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.modifiernames\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.modifiernames\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, MemberCommaLists)
{
    // The accepted forms of parameter and modifier lists
    size_t param_count = 100;
    EXPECT_TRUE(RobDefTest_ParseMember("function void f()", NULL, &param_count));
    EXPECT_EQ(param_count, 0u);
    EXPECT_TRUE(RobDefTest_ParseMember("function void f(  )", NULL, &param_count));
    EXPECT_EQ(param_count, 0u);
    EXPECT_TRUE(
        RobDefTest_ParseMember("function void f( double a ,double[3,3] b,  varvalue{string} c )", NULL, &param_count));
    EXPECT_EQ(param_count, 3u);
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(double a,)"));
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(double a, )"));
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(,double a)"));
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(double a,,double b)"));
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(double a double b)"));
    EXPECT_FALSE(RobDefTest_ParseMember("function void f(double a;)"));

    std::vector<std::string> modifiers;
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [readonly]", &modifiers));
    ASSERT_EQ(modifiers.size(), 1u);
    EXPECT_EQ(modifiers[0], "readonly");
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [ readonly ,urgent(1, 2), nolock ]", &modifiers));
    ASSERT_EQ(modifiers.size(), 3u);
    EXPECT_EQ(modifiers[0], "readonly");
    EXPECT_EQ(modifiers[1], "urgent(1, 2)");
    EXPECT_EQ(modifiers[2], "nolock");
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly,]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [,readonly]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly,,nolock]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly nolock]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly_]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p []"));
}

TEST(RobDef, MemberCommaListsLong)
{
    // Long lists used to take one stack frame and one pass over the remaining text per element
    std::stringstream modifiers_ss;
    modifiers_ss << "property double p [";
    for (int i = 0; i < 400000; i++)
    {
        modifiers_ss << (i ? "," : "") << "a";
    }
    modifiers_ss << "]";
    // The whole list is still parsed before the limit of 32 modifiers rejects it
    EXPECT_FALSE(RobDefTest_ParseMember(modifiers_ss.str()));

    std::stringstream params_ss;
    params_ss << "function void f(";
    for (int i = 0; i < 3000; i++)
    {
        params_ss << (i ? ", " : "") << "double a" << i;
    }
    params_ss << ")";
    size_t param_count = 0;
    EXPECT_TRUE(RobDefTest_ParseMember(params_ss.str(), NULL, &param_count));
    EXPECT_EQ(param_count, 3000u);
}

TEST(RobDef, MemberParseInfoKeptAndTypeLineIsTypeText)
{
    // Members passed their own ParseInfo to the format helper, which cleared it with Reset() before copying it back,
    // so every member and member type had line number 0 and no service name, and member errors had no location
    std::stringstream ss;
    ss << "service example.memberinfo\n" // 1
       << "\n"                           // 2
       << "stdver 0.10\n"                // 3
       << "\n"                           // 4
       << "object O\n"                   // 5
       << "property double p\n"          // 6
       << "function double f(";          // 7
    for (int i = 0; i < 2000; i++)
    {
        ss << (i ? ", " : "") << "double a" << i;
    }
    ss << ")\nend\n";
    std::string def_text = ss.str();
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(def_text));
    RR_SHARED_PTR<MemberDefinition> p = def->Objects.at(0)->Members.at(0);
    EXPECT_EQ(p->ParseInfo.LineNumber, 6);
    EXPECT_EQ(p->ParseInfo.ServiceName, "example.memberinfo");
    EXPECT_EQ(p->ParseInfo.Line, "property double p");

    RR_SHARED_PTR<FunctionDefinition> f =
        RR_DYNAMIC_POINTER_CAST<FunctionDefinition>(def->Objects.at(0)->Members.at(1));
    ASSERT_TRUE(f);
    EXPECT_EQ(f->ParseInfo.LineNumber, 7);
    EXPECT_EQ(f->ReturnType->ParseInfo.LineNumber, 7);
    EXPECT_EQ(f->ReturnType->ParseInfo.ServiceName, "example.memberinfo");
    ASSERT_EQ(f->Parameters.size(), 2000u);
    EXPECT_EQ(f->Parameters[1999]->ParseInfo.LineNumber, 7);
    EXPECT_EQ(f->Parameters[1999]->ParseInfo.ServiceName, "example.memberinfo");

    // Each parameter type keeps its own text, not a copy of the member line, so the memory used stays linear in the
    // number of parameters
    EXPECT_EQ(f->Parameters[0]->ParseInfo.Line, "double a0");
    EXPECT_EQ(f->Parameters[1999]->ParseInfo.Line, "double a1999");
    size_t line_total = 0;
    for (size_t i = 0; i < f->Parameters.size(); i++)
    {
        line_total += f->Parameters[i]->ParseInfo.Line.size();
    }
    EXPECT_LT(line_total, def_text.size());
    // Count the capacity too: assigning a short type text to a copy of the member line kept the member line's buffer
    // (CORE-V140-29). Short strings report their inline capacity, so allow a small multiple of the definition size
    size_t line_capacity = 0;
    for (size_t i = 0; i < f->Parameters.size(); i++)
    {
        line_capacity += f->Parameters[i]->ParseInfo.Line.capacity();
    }
    EXPECT_LT(line_capacity, 4 * def_text.size());

    // Verify errors for members and member types report the service name and line
    const char* verify_cases[][2] = {
        {"object O\nproperty double p\nproperty double get_x\nend\n",
         "Verify error on line 7 in example.memberverify: Name \"get_x\" is reserved or invalid"},
        {"object O\nproperty double p\nfunction void f(double a, Unknown b)\nend\n",
         "Verify error on line 7 in example.memberverify: could not resolve named type \"Unknown\""},
    };
    for (size_t i = 0; i < 2; i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(
            def2->FromString(std::string("service example.memberverify\n\nstdver 0.10\n\n") + verify_cases[i][0]));
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
        defs2.push_back(def2);
        try
        {
            VerifyServiceDefinitions(defs2);
            ADD_FAILURE() << "Expected ServiceDefinitionVerifyException: " << verify_cases[i][0];
        }
        catch (ServiceDefinitionVerifyException& e)
        {
            EXPECT_EQ(std::string(e.what()), verify_cases[i][1]);
        }
    }

    // Member format errors report the service name and line (an event with a return type)
    RR_SHARED_PTR<ServiceDefinition> def3 = RR_MAKE_SHARED<ServiceDefinition>();
    try
    {
        def3->FromString("service example.eventformat\n\nstdver 0.10\n\nobject O\nevent double e(double a)\nend\n");
        ADD_FAILURE() << "Expected ServiceDefinitionParseException";
    }
    catch (ServiceDefinitionParseException& e)
    {
        EXPECT_EQ(e.ParseInfo.LineNumber, 6);
        EXPECT_EQ(e.ParseInfo.ServiceName, "example.eventformat");
    }

    // A type parsed on its own reports its own text
    TypeDefinition t;
    try
    {
        t.FromString("double[x a");
        ADD_FAILURE() << "Expected ServiceDefinitionParseException";
    }
    catch (ServiceDefinitionParseException& e)
    {
        EXPECT_EQ(std::string(e.what()), "Parse error in \"double[x a\": Could not parse type \"double[x a\"");
    }
}

TEST(RobDef, VerifyUniqueNamesLargeDefinition)
{
    // The uniqueness checks compared every name with every other name. The service definition limits now reject
    // the 200000 enum values and 100000 properties this test used, so it checks the largest blocks that are accepted
    // and that the large definition is rejected
    for (int large = 0; large < 2; large++)
    {
        std::stringstream ss;
        ss << "service example.uniquenames\n\nstdver 0.10\n\nenum E\n";
        for (int i = 0; i < (large ? 200000 : 511); i++)
        {
            ss << "v" << i << " = " << i << ",\n";
        }
        ss << "vlast = -1\nend\n\nobject O\n";
        for (int i = 0; i < (large ? 100000 : 512); i++)
        {
            ss << "property double p" << i << "\n";
        }
        ss << "end\n";
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(def->FromString(ss.str()));
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        if (large)
        {
            EXPECT_THROW(VerifyServiceDefinitions(defs), ServiceDefinitionVerifyException);
        }
        else
        {
            EXPECT_NO_THROW(VerifyServiceDefinitions(defs));
        }
    }
}

TEST(RobDef, VerifyUniqueNamesStillChecked)
{
    const char* invalid_defs[] = {
        "enum E\na = 1,\nb = 2,\na = 3\nend\n",
        "enum E\na = 1,\nb = 2,\nc = 1\nend\n",
        "object O\nproperty double a\nproperty double b\nfunction void a()\nend\n",
        "object O\nfunction void f(double a, int32 b, double a)\nend\n",
        "object O\nconstant double a 1\nproperty double b\nproperty double a\nend\n",
        "struct S\nfield double a\nfield double b\nfield double a\nend\n",
        "constant double a 1\nstruct a\nfield double b\nend\n",
        "struct S\nfield double b\nend\nobject S\nend\n",
        "exception E\nenum E\na = 1\nend\n",
    };
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.duplicatenames\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

// A varvalue cannot be an array or a multidimensional array. A sequence of varvalues is a varvalue{list}.

// Function, event and callback parameter names follow the same rules as other names
TEST(RobDef, ParameterNamesVerified)
{
    const char* valid_defs[] = {
        "object O\nfunction void f(int32 a, double b_c)\nend\n",
        "object O\nevent ev(int32 value)\ncallback void cb(int32 value)\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nfunction void f(int32 this)\nend\n",  "object O\nfunction void f(int32 rr_a)\nend\n",
        "object O\nfunction void f(int32 a_)\nend\n",    "object O\nfunction void f(int32 _a)\nend\n",
        "object O\nfunction void f(int32 get_a)\nend\n", "object O\nfunction void f(int32 wire)\nend\n",
        "object O\nevent ev(int32 async_a)\nend\n",      "object O\ncallback void cb(int32 RobotRaconteurA)\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.paramnames\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.paramnames\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

// The void return of a generator function takes no array or container suffix, as for any other function
TEST(RobDef, GeneratorVoidReturnSuffixRejected)
{
    const char* valid_defs[] = {
        "object O\nfunction void f(int32{generator} g)\nfunction double{generator} h(int32{generator} g)\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nfunction void[] f(int32{generator} g)\nend\n",
        "object O\nfunction void[]{string} f(int32{generator} g)\nend\n",
        "object O\nfunction void{list} f(int32{generator} g)\nend\n",
        "object O\nfunction void[*] f(int32{generator} g)\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.genvoid\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.genvoid\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, VarValueArrayRejected)
{
    const char* valid_defs[] = {
        "struct S\nfield varvalue a\nend\n",
        "struct S\nfield varvalue{list} a\nend\n",
        "struct S\nfield varvalue{int32} a\nend\n",
        "struct S\nfield varvalue{string} a\nend\n",
        "object O\nproperty varvalue{list} a\nfunction varvalue f(varvalue{list} b)\nend\n",
    };
    const char* invalid_defs[] = {
        "struct S\nfield varvalue[] a\nend\n",
        "struct S\nfield varvalue[3] a\nend\n",
        "struct S\nfield varvalue[3-] a\nend\n",
        "struct S\nfield varvalue[*] a\nend\n",
        "struct S\nfield varvalue[2,2] a\nend\n",
        "struct S\nfield varvalue[]{list} a\nend\n",
        "object O\nproperty varvalue[] a\nend\n",
        "object O\nfunction varvalue[] f()\nend\n",
        "object O\nfunction void f(varvalue[] b)\nend\n",
        "object O\nwire varvalue[] w\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.varvaluearray\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.varvaluearray\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

// Each of the following definitions has a chain of N types where every type uses the earlier types through
// more than one path. Walking every path takes 2^N steps, so the verifier must visit each type once.

// The generator parameter (the last parameter of a generator function) follows the same name rules as the other
// parameters, and its name must be unique among them
TEST(RobDef, GeneratorParameterNameVerified)
{
    const char* valid_defs[] = {
        "object O\nfunction void f(int32 a, double{generator} b)\nfunction double{generator} g(int32{generator} "
        "values)\nend\n",
    };
    const char* invalid_defs[] = {
        "object O\nfunction void f(int32{generator} this)\nend\n",
        "object O\nfunction void f(int32{generator} wire)\nend\n",
        "object O\nfunction void f(int32{generator} rr_a)\nend\n",
        "object O\nfunction void f(int32{generator} a_)\nend\n",
        "object O\nfunction void f(int32{generator} get_a)\nend\n",
        "object O\nfunction void f(int32 a, double{generator} a)\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.genparamname\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.genparamname\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, VerifyImplementsChainNotExponential)
{
    std::stringstream ss;
    ss << "service example.implementschain\n\nstdver 0.10\n\n";
    for (int i = 0; i < 40; i++)
    {
        ss << "object O" << i << "\n";
        for (int j = 0; j < i; j++)
        {
            ss << "implements O" << j << "\n";
        }
        ss << "end\n\n";
    }
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(ss.str()));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    // An inherited type that is not implemented directly is still rejected
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def2->FromString("service example.implementsmissing\n\nstdver 0.10\n\n"
                                     "object A\nend\n\nobject B\nimplements A\nend\n\n"
                                     "object C\nimplements B\nend\n\nobject D\nimplements B\nimplements A\nend\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
    defs2.push_back(def2);
    EXPECT_THROW(VerifyServiceDefinitions(defs2), ServiceDefinitionVerifyException);
}

// Struct constants must be declared with the struct keyword
// String and structure constants take no array or container suffix, the same as numeric constants
TEST(RobDef, StringStructConstantContainerRejected)
{
    const char* valid_defs[] = {
        "constant string S \"x\"\nconstant int32 C 1\nconstant struct K {a: C}\n",
    };
    const char* invalid_defs[] = {
        "constant string{list} S \"x\"\n",
        "constant string{int32} S \"x\"\n",
        "constant string{generator} S \"x\"\n",
        "constant int32 C 1\nconstant struct{string} K {a: C}\n",
        "constant int32 C 1\nconstant struct{list} K {a: C}\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.constcontainer\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.constcontainer\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, StructConstantKeywordRequired)
{
    const char* valid_defs[] = {
        "constant int32 A 1\nconstant struct S {a: A}\n",
        "object O\nconstant int32 A 1\nconstant struct S {a: A}\nend\n",
    };
    const char* invalid_defs[] = {
        "constant int32 A 1\nconstant Foo S {a: A}\n",
        "constant int32 A 1\nconstant T S {a: A}\n\nstruct T\nfield int32 a\nend\n",
        "constant int32 A 1\nconstant example.structconst.T S {a: A}\n",
        "object O\nconstant int32 A 1\nconstant O S {a: A}\nend\n",
    };
    for (size_t i = 0; i < sizeof(valid_defs) / sizeof(valid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        EXPECT_NO_THROW({
            def->FromString(std::string("service example.structconst\n\nstdver 0.10\n\n") + valid_defs[i]);
            VerifyServiceDefinitions(defs);
        }) << valid_defs[i];
    }
    for (size_t i = 0; i < sizeof(invalid_defs) / sizeof(invalid_defs[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        bool rejected = false;
        try
        {
            def->FromString(std::string("service example.structconst\n\nstdver 0.10\n\n") + invalid_defs[i]);
            VerifyServiceDefinitions(defs);
        }
        catch (ServiceDefinitionVerifyException&)
        {
            rejected = true;
        }
        EXPECT_TRUE(rejected) << invalid_defs[i];
    }
}

TEST(RobDef, VerifyConstantStructChainNotExponential)
{
    std::stringstream ss;
    ss << "service example.constantchain\n\nstdver 0.10\n\nconstant double c0 1.0\n";
    ss << "constant struct s0 {a: c0, b: c0}\n";
    for (int i = 1; i < 40; i++)
    {
        ss << "constant struct s" << i << " {a: s" << (i - 1) << ", b: s" << (i - 1) << "}\n";
    }
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def->FromString(ss.str()));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    // A recursive struct constant is still rejected
    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(def2->FromString("service example.constantcycle\n\nstdver 0.10\n\nconstant double c0 1.0\n"
                                     "constant struct s0 {a: c0, b: s2}\nconstant struct s1 {a: s0, b: s0}\n"
                                     "constant struct s2 {a: s1, b: s1}\nconstant struct s3 {a: s2, b: s2}\n"));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
    defs2.push_back(def2);
    EXPECT_THROW(VerifyServiceDefinitions(defs2), ServiceDefinitionVerifyException);
}

static RR_SHARED_PTR<ServiceDefinition> RobDefTest_TypeChain(const std::string& keyword, int count)
{
    std::stringstream ss;
    ss << "service example.typechain" << keyword << "\n\nstdver 0.10\n\n";
    ss << keyword << " P0\nfield double a\nend\n\n";
    for (int i = 1; i < count; i++)
    {
        ss << keyword << " P" << i << "\nfield P" << (i - 1) << " a\nfield P" << (i - 1) << " b\nend\n\n";
    }
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString(ss.str());
    return def;
}

TEST(RobDef, VerifyPodChainNotExponential)
{
    RR_SHARED_PTR<ServiceDefinition> def = RobDefTest_TypeChain("pod", 40);
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    // The memoized size is the same as the size computed along every path
    RR_SHARED_PTR<ServiceDefinition> def_small = RobDefTest_TypeChain("pod", 3);
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs_small;
    defs_small.push_back(def_small);
    size_t s0 = EstimatePodPackedElementSize(def_small->Pods.at(0), defs_small);
    size_t s1 = EstimatePodPackedElementSize(def_small->Pods.at(1), defs_small);
    size_t s2 = EstimatePodPackedElementSize(def_small->Pods.at(2), defs_small);
    EXPECT_EQ(s0, 16u + 2u + 16u + 1u + 8u);
    EXPECT_EQ(s1, 16u + 2u + 2u * (16u + 1u + 23u + s0));
    EXPECT_EQ(s2, 16u + 2u + 2u * (16u + 1u + 23u + s1));

    // The packed size of P39 is above 2^39 bytes: computed on 64-bit, an overflow error with a 32-bit size_t
    if (sizeof(size_t) >= 8)
    {
        size_t s39 = 0;
        EXPECT_NO_THROW(s39 = EstimatePodPackedElementSize(def->Pods.at(39), defs));
        EXPECT_GT(s39, static_cast<size_t>(1) << 39);
    }
    else
    {
        EXPECT_THROW(EstimatePodPackedElementSize(def->Pods.at(39), defs), DataTypeException);
    }
}

TEST(RobDef, VerifyNamedArrayChainNotExponential)
{
    // 30 types: the element count of P29 is 2^29, which fits a 32-bit size_t; walking every path takes 2^30 steps
    RR_SHARED_PTR<ServiceDefinition> def = RobDefTest_TypeChain("namedarray", 30);
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    boost::tuple<DataTypes, size_t> c;
    EXPECT_NO_THROW(c = GetNamedArrayElementTypeAndCount(def->NamedArrays.at(29), defs));
    EXPECT_EQ(c.get<0>(), DataTypes_double_t);
    EXPECT_EQ(c.get<1>(), static_cast<size_t>(1) << 29);
}

static void RobDefTest_VerifyText(const std::string& text)
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString(text);
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    VerifyServiceDefinitions(defs);
}

TEST(RobDef, VerifyDuplicateImplementsComparedOnce)
{
    // No limit counts implements statements. Every repeated "implements A" compared all members of A with the
    // members of the object again, so this definition took about 20 seconds to verify
    std::stringstream ss;
    ss << "service example.implementsdup\n\nstdver 0.10\n\nobject A\n";
    for (int i = 0; i < 512; i++)
    {
        ss << "property double p" << i << "\n";
    }
    ss << "end\n\nobject B\n";
    for (int i = 0; i < 100000; i++)
    {
        ss << "implements A\n";
    }
    for (int i = 0; i < 512; i++)
    {
        ss << "property double p" << i << "\n";
    }
    ss << "end\n";
    EXPECT_NO_THROW(RobDefTest_VerifyText(ss.str()));

    // A member that does not match is still rejected when the implements statement is repeated
    EXPECT_THROW(RobDefTest_VerifyText("service example.implementsdup2\n\nstdver 0.10\n\n"
                                       "object A\nproperty double p\nend\n\n"
                                       "object B\nimplements A\nimplements A\nproperty int32 p\nend\n"),
                 ServiceDefinitionVerifyException);
}

static std::string RobDefTest_VerifyErrorText(const std::string& text)
{
    try
    {
        RobDefTest_VerifyText(text);
    }
    catch (ServiceDefinitionVerifyException& e)
    {
        return e.ShortMessage;
    }
    return "";
}

TEST(RobDef, InvalidNestedPodFieldVerifyException)
{
    // B is invalid and is declared after A, which uses it. The check of A for recursion reached B before B was
    // verified, and threw InternalErrorException with an empty message
    const std::string head = "service example.nestedpod\n\nstdver 0.10\n\n"
                             "enum E\na = 1\nend\n\nstruct S\nfield double x\nend\n\n"
                             "pod P\nfield double x\nend\n\n";
    EXPECT_THROW(RobDefTest_VerifyText(head + "pod A\nfield B b\nend\n\npod B\nfield S s\nend\n"),
                 ServiceDefinitionVerifyException);
    EXPECT_THROW(RobDefTest_VerifyText(head + "pod A\nfield B b\nend\n\npod B\nfield E e\nend\n"),
                 ServiceDefinitionVerifyException);
    // The same definitions in the other order were already rejected with a verify exception
    EXPECT_THROW(RobDefTest_VerifyText(head + "pod B\nfield S s\nend\n\npod A\nfield B b\nend\n"),
                 ServiceDefinitionVerifyException);

    // A namedarray gave a verify exception with no reason
    std::string msg =
        RobDefTest_VerifyErrorText(head + "namedarray A\nfield B b\nend\n\nnamedarray B\nfield P p\nend\n");
    EXPECT_NE(msg.find("numeric and namedarray"), std::string::npos) << msg;
}

static std::string RobDefTest_LimitsText(int structs, int fields, int enum_values)
{
    std::stringstream ss;
    ss << "service example.limits\n\nstdver 0.10\n\n";
    if (enum_values > 0)
    {
        ss << "enum E\n";
        for (int i = 0; i < enum_values; i++)
            ss << (i ? ",\n" : "") << "v" << i << (i ? "" : " = 0");
        ss << "\nend\n";
    }
    for (int s = 0; s < structs; s++)
    {
        ss << "struct s" << s << "\n";
        for (int i = 0; i < fields; i++)
            ss << "field double f" << i << "\n";
        ss << "end\n";
    }
    return ss.str();
}

TEST(RobDef, VerifyServiceDefinitionLimits)
{
    // Limits from the Service Definition Standard: 128 imports, 256 declarations, 512 elements in a block, 2048
    // fields, members and parameters in a definition, and 1024 definitions verified together
    EXPECT_NO_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(255, 1, 1)));
    EXPECT_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(256, 1, 1)), ServiceDefinitionVerifyException);

    EXPECT_NO_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(1, 512, 512)));
    EXPECT_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(1, 513, 0)), ServiceDefinitionVerifyException);
    EXPECT_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(1, 1, 513)), ServiceDefinitionVerifyException);

    EXPECT_NO_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(4, 512, 0)));
    EXPECT_THROW(RobDefTest_VerifyText(RobDefTest_LimitsText(4, 512, 0) + "struct t\nfield double a\nend\n"),
                 ServiceDefinitionVerifyException);
    // Parameters count too: 2047 fields and a function, alone (2048) or with two parameters (2050)
    std::stringstream fields;
    fields << "struct t\n";
    for (int i = 0; i < 511; i++)
        fields << "field double f" << i << "\n";
    fields << "end\n";
    std::string base = RobDefTest_LimitsText(3, 512, 0) + fields.str();
    EXPECT_NO_THROW(RobDefTest_VerifyText(base + "object o\nfunction void f()\nend\n"));
    EXPECT_THROW(RobDefTest_VerifyText(base + "object o\nfunction void f(double a, double b)\nend\n"),
                 ServiceDefinitionVerifyException);

    // 128 imports
    for (int n = 128; n <= 129; n++)
    {
        std::vector<RR_SHARED_PTR<ServiceDefinition> > idefs;
        std::stringstream main;
        main << "service example.importer\n\nstdver 0.10\n\n";
        for (int i = 0; i < n; i++)
        {
            RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
            d->FromString("service example.imported" + boost::lexical_cast<std::string>(i) + "\n\nstdver 0.10\n");
            idefs.push_back(d);
            main << "import example.imported" << i << "\n";
        }
        RR_SHARED_PTR<ServiceDefinition> m = RR_MAKE_SHARED<ServiceDefinition>();
        m->FromString(main.str());
        idefs.push_back(m);
        if (n == 128)
        {
            EXPECT_NO_THROW(VerifyServiceDefinitions(idefs));
        }
        else
        {
            try
            {
                VerifyServiceDefinitions(idefs);
                ADD_FAILURE() << "129 imports were accepted";
            }
            catch (ServiceDefinitionVerifyException& e)
            {
                EXPECT_NE(std::string(e.what()).find("imports"), std::string::npos) << e.what();
            }
        }
    }

    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    for (int i = 0; i < 1025; i++)
    {
        RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
        d->FromString("service example.limits" + boost::lexical_cast<std::string>(i) + "\n\nstdver 0.10\n");
        defs.push_back(d);
    }
    EXPECT_THROW(VerifyServiceDefinitions(defs), ServiceDefinitionVerifyException);
    defs.pop_back();
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs));

    // The resolving cost these limits bound: N structs and N fields that name the last one took N^2 steps. Over the
    // limits, such a definition is now rejected before any field is resolved
    std::stringstream ss;
    ss << "service example.namedlookup\n\nstdver 0.10\n\n";
    for (int i = 0; i < 120000; i++)
        ss << "struct s" << i << "\nfield double a\nend\n";
    ss << "struct big\n";
    for (int i = 0; i < 120000; i++)
        ss << "field s119999 f" << i << "\n";
    ss << "end\n";
    RR_SHARED_PTR<ServiceDefinition> big = RR_MAKE_SHARED<ServiceDefinition>();
    ASSERT_NO_THROW(big->FromString(ss.str()));
    std::vector<RR_SHARED_PTR<ServiceDefinition> > bigdefs;
    bigdefs.push_back(big);
    boost::posix_time::ptime start = boost::posix_time::microsec_clock::universal_time();
    EXPECT_THROW(VerifyServiceDefinitions(bigdefs), ServiceDefinitionVerifyException);
    double elapsed = (boost::posix_time::microsec_clock::universal_time() - start).total_milliseconds() / 1000.0;
    EXPECT_LT(elapsed, 2.0);
}

// A modifier parameter that is a name refers to a constant of the same block or of the service definition. A
// service level constant used to give a warning.
TEST(RobDef, ModifierParameterServiceConstant)
{
    const char* defs_text[] = {
        "constant int32 K 3\nobject O\nproperty int32 a [m(K)]\nend\n",
        "object O\nconstant int32 K 3\nproperty int32 a [m(K)]\nend\n",
        "object O\nproperty int32 a [m(nosuchconst)]\nend\n",
        "struct T\nconstant int32 K 3\nfield int32 b\nend\nobject O\nproperty int32 a [m(K)]\nend\n",
    };
    const size_t expected_warnings[] = {0, 0, 1, 1};
    for (size_t i = 0; i < sizeof(defs_text) / sizeof(defs_text[0]); i++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        ASSERT_NO_THROW(
            def->FromString(std::string("service example.modparamscope\n\nstdver 0.10\n\n") + defs_text[i]));
        std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
        defs.push_back(def);
        std::vector<ServiceDefinitionParseException> warnings;
        ASSERT_NO_THROW(VerifyServiceDefinitions(defs, warnings)) << defs_text[i];
        size_t param_warnings = 0;
        for (size_t j = 0; j < warnings.size(); j++)
        {
            if (warnings[j].ShortMessage ==
                "Could not verify modifier parameters: [m(" + std::string(i == 2 ? "nosuchconst" : "K") + ")]")
                param_warnings++;
        }
        EXPECT_EQ(param_warnings, expected_warnings[i]) << defs_text[i];
    }
}

TEST(RobDef, ModifierParametersNotExponential)
{
    // An integer modifier parameter matched both the integer and the floating point number in the modifier regex, so
    // a list that did not match was tried in 2^N ways until Boost.Regex gave up: seconds per kilobyte of definition.
    // The blanks after the first parameter could also be split two ways, quadratic in their number
    std::string ones;
    for (int i = 0; i < 5000; i++)
    {
        ones += "1,";
    }
    boost::posix_time::ptime start = boost::posix_time::microsec_clock::universal_time();
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(" + ones + "+)]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(1" + std::string(80000, ' ') + "+)]"));
    double elapsed = (boost::posix_time::microsec_clock::universal_time() - start).total_milliseconds() / 1000.0;
    EXPECT_LT(elapsed, 2.0);

    // The modifiers that matched still do, up to the limit of 16 parameters
    std::vector<std::string> modifiers;
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [x(" + ones.substr(0, 30) + "2)]", &modifiers));
    EXPECT_EQ(modifiers.size(), 1u);
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(" + ones + "2)]"));
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [x( 1 ,2,-3.5e2, 0x1F,+.5, abc), y(1. ,a)]", &modifiers));
    ASSERT_EQ(modifiers.size(), 2u);
    EXPECT_EQ(modifiers[0], "x( 1 ,2,-3.5e2, 0x1F,+.5, abc)");
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(1e,2)]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(0x,2)]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(01)]"));

    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString("service example.modifierparams\n\nstdver 0.10\n\nobject O\nconstant int32 c 1\n"
                    "property double p [x(1, 2.5, 0x1f, c)]\nend\n");
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs, warnings));
}

TEST(RobDef, ModifierListStandardGrammar)
{
    // The standard grammar: modifiers ::= '[' S? modifier (S? ',' S? modifier)* S? ']' and
    // modifier ::= NAME ('(' S? modifier_param (S? ',' S? modifier_param)* S? ')')?
    // A blank before a later comma or before ']' was rejected, and a trailing comma was accepted
    std::vector<std::string> modifiers;
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [readonly ]", &modifiers));
    ASSERT_EQ(modifiers.size(), 1u);
    EXPECT_EQ(modifiers[0], "readonly");
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [\treadonly ,\turgent\t]", &modifiers));
    ASSERT_EQ(modifiers.size(), 2u);
    EXPECT_EQ(modifiers[1], "urgent");
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [x(1, 2 , 3)]", &modifiers));
    ASSERT_EQ(modifiers.size(), 1u);
    EXPECT_EQ(modifiers[0], "x(1, 2 , 3)");
    EXPECT_TRUE(RobDefTest_ParseMember("property double p [ x( 1 ,2\t,\t3 ) , y ]", &modifiers));
    ASSERT_EQ(modifiers.size(), 2u);
    EXPECT_EQ(modifiers[0], "x( 1 ,2\t,\t3 )");
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly,]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly, ]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [readonly, urgent ,]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x (1)]"));
    EXPECT_FALSE(RobDefTest_ParseMember("property double p [x(1 , )]"));

    // The verifier finds each parameter between the blanks: c is a constant, d is not
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString("service example.modifierblanks\n\nstdver 0.10\n\nobject O\nconstant int32 c 1\n"
                    "property double p [x(1 , 2.5 , c ), readonly ]\nproperty double q [x(1 , d )]\nend\n");
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    EXPECT_NO_THROW(VerifyServiceDefinitions(defs, warnings));
    size_t not_verified = 0;
    for (size_t i = 0; i < warnings.size(); i++)
    {
        if (warnings[i].ShortMessage.find("Could not verify modifier parameters") == 0)
        {
            not_verified++;
            EXPECT_EQ(warnings[i].ShortMessage, "Could not verify modifier parameters: [x(1 , d )]");
        }
    }
    EXPECT_EQ(not_verified, 1u);
}

TEST(RobDef, UnreliableModifierOptionsCheckedOnce)
{
    // Each unreliable modifier of a pipe compiled a regex for and matched every option of its object, and gave a
    // warning for each matching option: M modifiers and N options took M*N regexes and M*N warnings. A member has
    // at most 32 modifiers, so use the most
    std::stringstream ss;
    ss << "service example.unreliableoptions\n\nobject O\n";
    for (int i = 0; i < 300; i++)
    {
        ss << "option pipe p unreliable\n";
    }
    ss << "pipe double p [";
    for (int i = 0; i < 32; i++)
    {
        ss << (i ? "," : "") << "unreliable";
    }
    ss << "]\nend\n";
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    def->FromString(ss.str());
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    defs.push_back(def);
    std::vector<ServiceDefinitionParseException> warnings;
    ASSERT_NO_THROW(VerifyServiceDefinitions(defs, warnings));
    size_t combination_warnings = 0;
    for (size_t i = 0; i < warnings.size(); i++)
    {
        if (warnings[i].ShortMessage == "Invalid member modifier combination: [unreliable]")
            combination_warnings++;
    }
    // One for each matching option, and one for each repeated modifier
    EXPECT_EQ(combination_warnings, 300u + 31u);
}

TEST(RobDef, StringConstantRawControlCharacterRejected)
{
    // String constants are printable ASCII; other characters must be written as escapes. The constant check accepted
    // a raw tab, which ValueToString then could not read. Constants are checked when the definition is parsed
    RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
    EXPECT_THROW(def->FromString("service example.stringconst\n\nconstant string tab \"a\tb\"\n"),
                 ServiceDefinitionParseException);

    RR_SHARED_PTR<ServiceDefinition> def2 = RR_MAKE_SHARED<ServiceDefinition>();
    def2->FromString("service example.stringconst\n\nconstant string esc \"a\\tb\\\"\\u0041\"\n");
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs2;
    defs2.push_back(def2);
    ASSERT_NO_THROW(VerifyServiceDefinitions(defs2));
    EXPECT_EQ(def2->Constants.at(0)->ValueToString(), "a\tb\"A");
}

TEST(RobDef, TypeToStringZeroLengthArray)
{
    // A fixed array of length zero was written as double[], a variable length array, so two definitions that differ
    // only there had the same text
    const char* types[] = {"double[0] a", "double[] a", "double[3] a", "double[3-] a", "double[0,] a"};
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++)
    {
        TypeDefinition t;
        t.FromString(types[i]);
        EXPECT_EQ(types[i], t.ToString());
        TypeDefinition t2;
        t2.FromString(t.ToString());
        EXPECT_EQ(t.ArrayVarLength, t2.ArrayVarLength) << types[i];
        EXPECT_EQ(t.ArrayLength, t2.ArrayLength) << types[i];
    }
}

// Resolves or copies a shared type definition from one thread of RobDef.ResolveNamedTypeConcurrent. A functor, since
// tests also build as C++03
struct RobDefTest_ResolveNamedTypeWorker
{
    boost::barrier* start;
    boost::atomic<int>* resolved;
    RR_SHARED_PTR<TypeDefinition> type;
    bool copy;

    void operator()() const
    {
        start->wait();
        for (int j = 0; j < 20; j++)
        {
            if (copy)
            {
                RR_SHARED_PTR<TypeDefinition> c = type->Clone();
                (void)c;
            }
            else if (type->ResolveNamedType()->Name == "a")
            {
                (*resolved)++;
            }
        }
    }
};

TEST(RobDef, ResolveNamedTypeConcurrent)
{
    // ResolveNamedType() caches its result in the type definition. Definitions are shared, for example the service
    // types registered with a node, so several threads can resolve and copy the same type at once. The cache was read
    // and written without a lock, a data race that ThreadSanitizer reports
    const std::string text = "service example.concurrent\n\nstdver 0.10\n\nstruct a\nfield double x\nend\n\n"
                             "struct b\nfield a y\nend\n";
    for (int iteration = 0; iteration < 50; iteration++)
    {
        RR_SHARED_PTR<ServiceDefinition> def = RR_MAKE_SHARED<ServiceDefinition>();
        def->FromString(text);
        RR_SHARED_PTR<ServiceEntryDefinition> b = def->Structures.at(1);
        RR_SHARED_PTR<TypeDefinition> type = rr_cast<PropertyDefinition>(b->Members.at(0))->Type;

        boost::barrier start(4);
        boost::thread_group threads;
        boost::atomic<int> resolved(0);
        for (int i = 0; i < 4; i++)
        {
            RobDefTest_ResolveNamedTypeWorker worker;
            worker.start = &start;
            worker.resolved = &resolved;
            worker.type = type;
            worker.copy = (i == 3);
            threads.create_thread(worker);
        }
        threads.join_all();
        EXPECT_EQ(60, resolved.load());
    }
}
