package com.robotraconteur.javatest;

import com.robotraconteur.*;

// packVarType listed every unsigned wrapper type except UnsignedShort and UnsignedShorts, so a uint16 varvalue could be
// unpacked but packing one threw "Could not pack varvalue".
public class PackVarTypeUInt16Test
{
    public static void run()
    {
        RobotRaconteurNode node = RobotRaconteurNode.s();

        MessageElement m1 = MessageElementUtil.newMessageElementDispose(
            "value", node.packVarType(new UnsignedShorts(new short[] {1, -2})));
        Object v1 = node.unpackVarType(m1);
        RRAssert.isTrue(v1 instanceof UnsignedShorts);
        RRAssert.areEqual(((UnsignedShorts)v1).get(0).value, (short)1);
        RRAssert.areEqual(((UnsignedShorts)v1).get(1).value, (short)-2);

        MessageElement m2 =
            MessageElementUtil.newMessageElementDispose("value", node.packVarType(new UnsignedShort((short)7)));
        Object v2 = node.unpackVarType(m2);
        RRAssert.isTrue(v2 instanceof UnsignedShorts);
        RRAssert.areEqual(((UnsignedShorts)v2).get(0).value, (short)7);
    }
}
