package com.robotraconteur.javatest;

import java.util.*;

import com.robotraconteur.*;
import com.robotraconteur.testing.TestService1.*;
import com.robotraconteur.testing.TestService3.*;

// Round trips values through JsonCodec
public class JsonTest
{
    public static void run()
    {
        JsonCodec codec = new JsonCodec();
        try
        {
            RRAssert.areEqual(codec.encodeValue(1.5, "double"), "1.5");
            double[] d1 = codec.<double[]>decodeValue("1.5", "double");
            RRAssert.areEqual(d1.length, 1);
            RRAssert.areEqual(d1[0], 1.5);

            double[] d = new double[] {1, 2.5};
            String j = codec.encodeValue(d, "double[]");
            RRAssert.areEqual(j, "[1.0,2.5]");
            RRAssert.isTrue(Arrays.equals(d, codec.<double[]>decodeValue(j, "double[]")));

            // BMP only: Java packs strings with GetStringUTFChars (modified UTF-8), which cannot carry characters
            // outside the BMP
            String s = "hello \u00e9 \u65e5\u672c";
            RRAssert.areEqual(codec.<String>decodeValue(codec.encodeValue(s, "string"), "string"), s);

            List<String> l = new ArrayList<String>(Arrays.asList("a", "b"));
            List<String> l2 = codec.<List<String>>decodeValue(codec.encodeValue(l, "string{list}"), "string{list}");
            RRAssert.isTrue(l.equals(l2));

            Map<Integer, String> m = new HashMap<Integer, String>();
            m.put(1, "a");
            m.put(5, "b");
            Map<Integer, String> m2 =
                codec.<Map<Integer, String>>decodeValue(codec.encodeValue(m, "string{int32}"), "string{int32}");
            RRAssert.isTrue(m.equals(m2));

            teststruct2 s1 = new teststruct2();
            s1.mydat = new double[] {3, 4};
            String type_s = "com.robotraconteur.testing.TestService1.teststruct2";
            teststruct2 s2 = codec.<teststruct2>decodeValue(codec.encodeValue(s1, type_s), type_s);
            RRAssert.isTrue(Arrays.equals(s1.mydat, s2.mydat));

            vector3 v = new vector3();
            v.x = 1;
            v.z = 3;
            String type_v = "com.robotraconteur.testing.TestService3.vector3";
            vector3[] v2 = codec.<vector3[]>decodeValue(codec.encodeValue(v, type_v), type_v);
            RRAssert.areEqual(v2[0].x, 1.0);
            RRAssert.areEqual(v2[0].z, 3.0);

            String type_e = "com.robotraconteur.testing.TestService3.testenum1";
            RRAssert.areEqual(codec.encodeValue(testenum1.anothervalue2.getValue(), type_e), "-2");
            int[] e2 = codec.<int[]>decodeValue("-2", type_e);
            RRAssert.areEqual(e2[0], -2);

            String doc = codec.encodeDocument(s1, type_s);
            JsonCodec.Document<teststruct2> s3 = codec.<teststruct2>decodeDocument(doc);
            RRAssert.areEqual(s3.type, type_s);
            RRAssert.isTrue(Arrays.equals(s1.mydat, s3.value.mydat));

            codec.setUseBase64(true);
            RRAssert.isTrue(codec.getUseBase64());
            RRAssert.isTrue(codec.encodeValue(d, "double[]").contains("$b64value"));
            RRAssert.isTrue(
                Arrays.equals(d, codec.<double[]>decodeValue(codec.encodeValue(d, "double[]"), "double[]")));
            codec.setUseBase64(false);
            codec.setBase64ArrayLengthThreshold(1);
            RRAssert.isTrue(codec.encodeValue(d, "double[]").contains("$b64value"));
            codec.setBase64ArrayLengthThreshold(-1);
            codec.setIndent(2);
            RRAssert.isTrue(codec.encodeDocument(d, "double[]").contains("\n"));
            codec.setIndent(-1);
            codec.setEmbedServiceDefinitions(true);
            RRAssert.isTrue(codec.encodeDocument(s1, type_s).contains("$robotraconteur-robdef"));

            boolean failed = false;
            try
            {
                codec.<double[]>decodeValue("[1,", "double[]");
            }
            catch (RobotRaconteurException e)
            {
                failed = e.errorCode == MessageErrorType.MessageErrorType_InvalidArgument;
            }
            RRAssert.isTrue(failed);
        }
        finally
        {
            codec.delete();
        }

        RRAssert.isTrue(RobotRaconteurJava.isStringName("abc"));
    }
}
