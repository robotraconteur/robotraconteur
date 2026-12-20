import RobotRaconteur as RR

_robdef = """
service experimental.service_constants

constant int32 myint 5
constant uint32 myhex 0x10
constant int16 myneg -3
constant double mydbl 2.5
constant int32[] myarr {1, 2}
constant string mystr "hello"
constant string tab_str "a\\tb"
constant int32[] empty_int_array {}
constant double[] empty_double_array { }
"""


def test_service_constants_types():
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceType(_robdef)
        c = node.GetConstants("experimental.service_constants")
        # Scalar integer constants are returned as int like floats, arrays and enums are converted
        assert c["myint"] == 5 and isinstance(c["myint"], int)
        assert c["myhex"] == 16
        assert c["myneg"] == -3
        assert c["mydbl"] == 2.5
        assert c["myarr"] == [1, 2]
        assert c["mystr"] == "hello"
        # A tab is written as an escape in a string constant, and an array constant can be empty
        assert c["tab_str"] == "a\tb"
        assert c["empty_int_array"] == []
        assert c["empty_double_array"] == []
    finally:
        node.Shutdown()


def test_service_constants_raw_tab_rejected():
    # String constants are printable ASCII: a raw tab must be written as \t
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        try:
            node.RegisterServiceType("service experimental.service_constants_tab\n\nconstant string s \"a\tb\"\n")
        except RR.ServiceDefinitionException:
            pass
        else:
            assert False, "a raw tab in a string constant was accepted"
    finally:
        node.Shutdown()
