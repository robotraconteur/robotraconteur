package com.robotraconteur.javatest;

import com.robotraconteur.testing.TestService1.*;
import com.robotraconteur.testing.TestService2.*;
import com.robotraconteur.testing.TestService3.*;

import java.util.*;

import com.robotraconteur.*;
import com.robotraconteur.Pipe.PipeEndpoint;

import java.util.concurrent.*;

public class ServiceTestClient2
{

    public final void RunFullTest(String url)
    {
        testVerifyUnsignedArrayLength();
        MemoryClientAttachTest.run();
        testEnumContainers();
        testNamedArrayStubLength();
        PackVarTypeUInt16Test.run();
        testMemoryReadReplyLength();
        testNodeIDEquality();
        SubscriptionMethodNamesTest.run();
        testScalarUnpackCount();
        testServiceFactoryServiceDefParseError();
        TimeSpecEqualsTest.run();
        testSubscriptionManagerDefaultDetails();
        testServiceFactoryCompareNamespace();
        ComplexHashCodeTest.run();
        testTypeIDFromString();

        connectService(url);

        RRAssert.areEqual(r.get_testenum1_prop(), testenum1.anothervalue);

        r.set_testenum1_prop(testenum1.hexval1);
        r.get_o4();
        testWirePeekPoke();
        asyncTestWirePeekPoke();
        testWireLastValueSentTime();

        testEnums();
        testPods();

        testGenerators();
        testMemories();

        testNamedArrays();

        testNamedArrayMemories();

        testComplex();

        testComplexMemories();

        testNoLock();

        testBools();
        testBoolMemories();

        testExceptionParams();

        disconnectService();

        testAsyncConnectListenerStub(url);

        testWireSubscriptionWaitTimeout();

        testSubscriptionConnectedClients(url);

        testSubscriptionAsyncDefaultClient(url);
    }

    public void testWireSubscriptionWaitTimeout()
    {
        // No service at this URL, so the wait must return false once the timeout expires
        ServiceSubscription sub =
            RobotRaconteurNode.s().subscribeService("rr+tcp://localhost:1/?service=RobotRaconteurTestService2");
        try
        {
            final WireSubscription<int[]> w = sub.<int[]>subscribeWire("peekwire");
            final boolean[] res = new boolean[] {true, false};
            Thread t = new Thread(new Runnable() {
                public void run()
                {
                    res[0] = w.waitInValueValid(100);
                    res[1] = true;
                }
            });
            t.setDaemon(true);
            t.start();
            try
            {
                t.join(10000);
            }
            catch (InterruptedException e)
            {}
            RRAssert.isTrue(res[1]);
            RRAssert.isFalse(res[0]);
            w.close();
        }
        finally
        {
            sub.close();
        }
    }

    public void testSubscriptionConnectedClients(String url)
    {
        ServiceSubscription sub = RobotRaconteurNode.s().subscribeService(url);
        try
        {
            testroot3 c = sub.<testroot3>getDefaultClientWait(10000);
            Map<ServiceSubscriptionClientID, Object> clients = sub.getConnectedClients();
            RRAssert.areEqual(clients.size(), 1);
            for (Object o : clients.values())
            {
                RRAssert.isTrue(o instanceof testroot3);
                RRAssert.isTrue(o == c);
            }
        }
        finally
        {
            sub.close();
        }
    }

    public static void testVerifyUnsignedArrayLength()
    {
        // Fixed and maximum length checks used by the generated code for uint8[N], uint16[N], ... members
        DataTypeUtil.verifyArrayLength(new UnsignedBytes(4), 4, false);
        DataTypeUtil.verifyArrayLength(new UnsignedShorts(3), 4, true);
        DataTypeUtil.verifyArrayLength(new UnsignedInts(2), 2, false);
        DataTypeUtil.verifyArrayLength(new UnsignedLongs(1), 1, false);
        DataTypeUtil.verifyArrayLength(new double[4], 4, false);
        boolean err = false;
        try
        {
            DataTypeUtil.verifyArrayLength(new UnsignedBytes(5), 4, false);
        }
        catch (DataTypeException e)
        {
            err = true;
        }
        RRAssert.isTrue(err);
        err = false;
        try
        {
            DataTypeUtil.verifyArrayLength(new UnsignedInts(5), 4, true);
        }
        catch (DataTypeException e)
        {
            err = true;
        }
        RRAssert.isTrue(err);
    }

    // The generated namedarray stub must reject a numeric array whose length does not fit the namedarray (C# does)
    public static void testNamedArrayStubLength()
    {
        transform_stub st = new transform_stub();
        RRAssert.isTrue(st.getNamedArrayFromNumericArray(new double[14]).length == 2);
        st.getNamedArrayStructFromNumericArray(new double[7]);
        boolean err = false;
        try
        {
            st.getNamedArrayFromNumericArray(new double[10]);
        }
        catch (DataTypeException e)
        {
            err = true;
        }
        RRAssert.isTrue(err);
        err = false;
        try
        {
            st.getNamedArrayStructFromNumericArray(new double[8]);
        }
        catch (DataTypeException e)
        {
            err = true;
        }
        RRAssert.isTrue(err);
        pixel_stub px = new pixel_stub();
        err = false;
        try
        {
            px.getNamedArrayFromNumericArray(new UnsignedBytes(4));
        }
        catch (DataTypeException e)
        {
            err = true;
        }
        RRAssert.isTrue(err);
    }

    // Enum lists and maps are List<int[]> / Map<K,int[]> in Java and must pack and unpack as int32 arrays
    public static void testEnumContainers()
    {
        if (!RobotRaconteurNode.s().isServiceTypeRegistered("experimental.gen_test_java_enum_containers"))
        {
            RobotRaconteurNode.s().registerServiceType(
                new experimental.gen_test_java_enum_containers.experimental__gen_test_java_enum_containersFactory());
        }
        experimental.gen_test_java_enum_containers.teststruct s =
            new experimental.gen_test_java_enum_containers.teststruct();
        s.e = experimental.gen_test_java_enum_containers.testenum.negvalue;
        s.l = new ArrayList<int[]>();
        s.l.add(new int[] {experimental.gen_test_java_enum_containers.testenum.value2.getValue()});
        s.l.add(new int[] {experimental.gen_test_java_enum_containers.testenum.negvalue.getValue()});
        s.m1 = new HashMap<Integer, int[]>();
        s.m1.put(7, new int[] {experimental.gen_test_java_enum_containers.testenum.value2.getValue()});
        s.m2 = new HashMap<String, int[]>();
        s.m2.put("a", new int[] {experimental.gen_test_java_enum_containers.testenum.value1.getValue()});
        MessageElementData m = RobotRaconteurNode.s().packStructure(s);
        experimental.gen_test_java_enum_containers.teststruct s2 =
            RobotRaconteurNode.s().<experimental.gen_test_java_enum_containers.teststruct>unpackStructure(m);
        RRAssert.isTrue(s2.e == experimental.gen_test_java_enum_containers.testenum.negvalue);
        RRAssert.areEqual(s2.l.size(), 2);
        RRAssert.areEqual(s2.l.get(0)[0], 5);
        RRAssert.areEqual(s2.l.get(1)[0], -3);
        RRAssert.areEqual(s2.m1.get(7)[0], 5);
        RRAssert.areEqual(s2.m2.get("a")[0], 0);
    }

    // The stub returned by asyncGetDefaultClient must be the one the subscription hands out later
    public void testSubscriptionAsyncDefaultClient(String url)
    {
        ServiceSubscription sub = RobotRaconteurNode.s().subscribeService(url);
        try
        {
            final Object[] c1 = new Object[2];
            final CountDownLatch done = new CountDownLatch(1);
            sub.asyncGetDefaultClient(new Action2<Object, RuntimeException>() {
                public void action(Object c, RuntimeException err)
                {
                    c1[0] = c;
                    c1[1] = err;
                    done.countDown();
                }
            }, 10000);
            try
            {
                RRAssert.isTrue(done.await(20, TimeUnit.SECONDS));
            }
            catch (InterruptedException e)
            {
                throw new RuntimeException(e);
            }
            RRAssert.isTrue(c1[1] == null);
            Object c2 = sub.getDefaultClient();
            RRAssert.isTrue(c1[0] == c2);

            // A sub object already returned by an objref must not get a second stub from a sub object subscription
            Object o4 = ((testroot3)c2).get_o4();
            SubObjectSubscription so = sub.subscribeSubObject("*.o4");
            Object o4b = so.getDefaultClientWait(10000);
            RRAssert.isTrue(o4 == o4b);
        }
        finally
        {
            sub.close();
        }
    }

    // A pod / namedarray memory read reply must hold exactly the requested elements
    static testpod2[] testpod2_array(int n)
    {
        testpod2[] a = new testpod2[n];
        for (int i = 0; i < n; i++)
        {
            a[i] = new testpod2();
            ServiceTest2_pod.fill_testpod2(a[i], 4583 + i);
        }
        return a;
    }

    public static void testMemoryReadReplyLength()
    {
        RRAssert.isTrue(!MemoryClientBufferTestAccess.podArrayReadRejected(new testpod2[2], testpod2_array(2), 2));
        RRAssert.isTrue(MemoryClientBufferTestAccess.podArrayReadRejected(new testpod2[2], testpod2_array(1), 2));
        RRAssert.isTrue(MemoryClientBufferTestAccess.podArrayReadRejected(new testpod2[2], testpod2_array(3), 2));

        RRAssert.isTrue(!MemoryClientBufferTestAccess.namedArrayReadRejected(
            new transform[2], ServiceTest2_pod.fill_transform_array(2, 8723), 2));
        RRAssert.isTrue(MemoryClientBufferTestAccess.namedArrayReadRejected(
            new transform[2], ServiceTest2_pod.fill_transform_array(3, 8723), 2));

        PodMultiDimArray buffer = new PodMultiDimArray(new int[] {2, 1}, new testpod2[2]);
        RRAssert.isTrue(!MemoryClientBufferTestAccess.<testpod2[]>podMultiDimArrayReadRejected(
            buffer, new PodMultiDimArray(new int[] {2, 1}, testpod2_array(2)), new long[] {2, 1}));
        RRAssert.isTrue(MemoryClientBufferTestAccess.<testpod2[]>podMultiDimArrayReadRejected(
            buffer, new PodMultiDimArray(new int[] {3, 1}, testpod2_array(3)), new long[] {2, 1}));
    }

    // Two NodeID objects for the same node must be equal keys; equals must not throw for other types
    public static void testNodeIDEquality()
    {
        NodeID a = NodeID.newUniqueID();
        NodeID b = new NodeID(a.toString());
        RRAssert.isTrue(a.equals((Object)b));
        RRAssert.isTrue(a.hashCode() == b.hashCode());
        RRAssert.isTrue(!a.equals((Object)NodeID.newUniqueID()));
        RRAssert.isTrue(!a.equals((Object)null));
        RRAssert.isTrue(!a.equals((Object) "x"));
        HashSet<NodeID> s = new HashSet<NodeID>();
        s.add(a);
        RRAssert.isTrue(s.contains(b));

        ServiceSubscriptionClientID c1 = new ServiceSubscriptionClientID(a, "s");
        ServiceSubscriptionClientID c2 = new ServiceSubscriptionClientID(b, "s");
        RRAssert.isTrue(c1.equals(c2));
        RRAssert.isTrue(c1.hashCode() == c2.hashCode());
        RRAssert.isTrue(!c1.equals(null));
        RRAssert.isTrue(!c1.equals("x"));
    }

    // Generated code must reject a scalar sent as an array with other than one element (C++ and C# do)
    public static void testScalarUnpackCount()
    {
        testroot3_skel skel = new testroot3_skel(new testroot3_impl());
        int[][] bad = new int[][] {new int[0], new int[] {1, 2}};
        for (int[] v : bad)
        {
            boolean err = false;
            MessageElement m = new MessageElement("value", v);
            try
            {
                skel.callSetProperty("unknown_modifier", m);
            }
            catch (DataTypeException e)
            {
                err = true;
            }
            finally
            {
                m.delete();
            }
            RRAssert.isTrue(err);
        }
        MessageElement m1 = new MessageElement("value", new int[] {1});
        try
        {
            skel.callSetProperty("unknown_modifier", m1);
        }
        finally
        {
            m1.delete();
        }

        // Scalar pod sent as a pod array of two
        testpod1 p1 = new testpod1();
        ServiceTest2_pod.fill_testpod1(p1, 85932659);
        testpod1 p2 = new testpod1();
        ServiceTest2_pod.fill_testpod1(p2, 2);
        MessageElement mp = MessageElementUtil.<testpod1>packPodArray("value", new testpod1[] {p1, p2});
        boolean err_pod = false;
        try
        {
            skel.callSetProperty("testpod1_prop", mp);
        }
        catch (DataTypeException e)
        {
            err_pod = true;
        }
        finally
        {
            mp.delete();
        }
        RRAssert.isTrue(err_pod);
    }

    // The client listener must receive the connected client, as it does with connectService
    public void testAsyncConnectListenerStub(String url)
    {
        final Object[] closed_client = new Object[1];
        final CountDownLatch closed = new CountDownLatch(1);
        final Object[] connected = new Object[2];
        final CountDownLatch connect_done = new CountDownLatch(1);
        RobotRaconteurNode.s().asyncConnectService(
            url, null, null,
            new Action3<ServiceStub, ClientServiceListenerEventType, Object>() {
                public void action(ServiceStub client, ClientServiceListenerEventType ev, Object param)
                {
                    if (ev == ClientServiceListenerEventType.ClientServiceListenerEventType_ClientClosed)
                    {
                        closed_client[0] = client;
                        closed.countDown();
                    }
                }
            },
            null,
            new Action2<Object, RuntimeException>() {
                public void action(Object c, RuntimeException err)
                {
                    connected[0] = c;
                    connected[1] = err;
                    connect_done.countDown();
                }
            },
            10000);
        try
        {
            RRAssert.isTrue(connect_done.await(20, TimeUnit.SECONDS));
            RRAssert.isTrue(connected[1] == null);
            RobotRaconteurNode.s().disconnectService(connected[0]);
            RRAssert.isTrue(closed.await(20, TimeUnit.SECONDS));
        }
        catch (InterruptedException e)
        {
            throw new RuntimeException(e);
        }
        RRAssert.isTrue(closed_client[0] == connected[0]);
    }

    // The definition was stored before it was parsed, so after a parse error the next call returned the
    // partially parsed definition
    public static void testServiceFactoryServiceDefParseError()
    {
        ServiceFactory f =
            new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory() {
                @Override public String defString()
                {
                    return "service example.invaliddef\n\nstdver 0.10\n\nobject O\nproperty !bad\nend\n";
                }
            };
        for (int i = 0; i < 2; i++)
        {
            boolean err = false;
            try
            {
                f.serviceDef();
            }
            catch (RobotRaconteurException e)
            {
                err = true;
            }
            RRAssert.isTrue(err);
        }
        ServiceFactory f2 =
            new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory();
        ServiceDefinition d1 = f2.serviceDef();
        RRAssert.isTrue(d1.getName().equals("com.robotraconteur.testing.TestService1"));
        RRAssert.isTrue(f2.serviceDef() == d1);
    }

    // Details with UrlUsername and the other optional fields left null must be accepted
    public static void testSubscriptionManagerDefaultDetails()
    {
        ServiceSubscriptionManagerDetails details = new ServiceSubscriptionManagerDetails();
        details.Name = "sub1";
        details.ConnectionMethod =
            ServiceSubscriptionManager_CONNECTION_METHOD.ServiceSubscriptionManager_CONNECTION_METHOD_URL;
        details.Urls = new String[] {"rr+tcp://localhost:1/?service=missing"};
        details.Enabled = false;
        ServiceSubscriptionManager manager =
            new ServiceSubscriptionManager(new ServiceSubscriptionManagerDetails[] {details});
        RRAssert.isTrue(manager.getSubscription("sub1") != null);
        manager.close();
    }

    // compareNamespace compared the strings with ==
    public static void testServiceFactoryCompareNamespace()
    {
        ServiceFactory f =
            new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory();
        RRAssert.isTrue(f.compareNamespace("com.robotraconteur.testing.TestService1.teststruct1"));
        RRAssert.isTrue(!f.compareNamespace("com.robotraconteur.testing.TestService2.ostruct2"));
    }

    // typeIDFromString takes Class.toString() of the data
    public static void testTypeIDFromString()
    {
        Object[] v = new Object[] {new double[1],  new UnsignedInts(1), new UnsignedInt(1), new CDouble[1],
                                   new CSingle[1], new boolean[1],      Boolean.TRUE};
        DataTypes[] t =
            new DataTypes[] {DataTypes.DataTypes_double_t,  DataTypes.DataTypes_uint32_t,  DataTypes.DataTypes_uint32_t,
                             DataTypes.DataTypes_cdouble_t, DataTypes.DataTypes_csingle_t, DataTypes.DataTypes_bool_t,
                             DataTypes.DataTypes_bool_t};
        for (int i = 0; i < v.length; i++)
        {
            String s = v[i].getClass().toString();
            RRAssert.isTrue(DataTypeUtil.typeIDFromString_known(s));
            RRAssert.isTrue(DataTypeUtil.typeIDFromString(s) == t[i]);
        }
    }

    private testroot3 r;

    public final void connectService(String url)
    {
        r = (testroot3)RobotRaconteurNode.s().connectService(url);
    }

    public final void disconnectService()
    {
        RobotRaconteurNode.s().disconnectService(r);
    }

    public void testWireLastValueSentTime()
    {
        // The test service does not send values on w1, so the connection sends values but does not receive one
        Wire<int[]>.WireConnection c = r.get_w1().connect();
        try
        {
            c.setOutValue(new int[6]);
            TimeSpec t = c.getLastValueSentTime();
            RRAssert.isTrue(t != null);
        }
        finally
        {
            c.close();
        }
    }

    public void testWirePeekPoke()
    {
        int[] v = r.get_peekwire().peekInValue();
        RRAssert.areEqual(v[0], 56295674);

        int[] v_poke1 = new int[] {75738265};

        r.get_pokewire().pokeOutValue(v_poke1);
        int[] v2 = r.get_pokewire().peekOutValue();
        RRAssert.areEqual(v2[0], 75738265);

        Wire<int[]>.WireConnection w = r.get_pokewire().connect();
        for (int i = 0; i < 3; i++)
        {
            int[] v_setvalue1 = new int[] {8638356};
            w.setOutValue(v_setvalue1);
        }

        try
        {
            Thread.sleep(100);
        }
        catch (InterruptedException exp)
        {}

        int[] v3 = r.get_pokewire().peekOutValue();
        RRAssert.areEqual(v3[0], 8638356);
    }

    Object async_err_lock = new Object();
    RuntimeException async_err = null;
    CountDownLatch async_wait = new CountDownLatch(1);

    protected final void testAsync_err(Exception exp)
    {
        synchronized (async_err_lock)
        {
            if (async_err instanceof RuntimeException)
            {
                async_err = (RuntimeException)exp;
            }
            else
            {
                async_err = new RuntimeException("");
            }
            async_wait.countDown();
        }
    }

    public void asyncTestWirePeekPoke()
    {
        r.get_peekwire().asyncPeekInValue(new TestAsyncPeekPoke1());

        try
        {

            async_wait.await();
        }
        catch (InterruptedException e)
        {}

        synchronized (async_err_lock)
        {
            if (async_err != null)
                throw async_err;
        }
    }

    protected class TestAsyncPeekPoke1 implements Action3<int[], TimeSpec, RuntimeException>
    {
        public void action(int[] value, TimeSpec ts, RuntimeException exp)
        {
            if (exp != null)
            {
                testAsync_err(exp);
                return;
            }

            try
            {
                RRAssert.areEqual(value[0], 56295674);

                int[] v_out = new int[] {75738261};
                r.get_pokewire().asyncPokeOutValue(v_out, new TestAsyncPeekPoke2());
            }
            catch (Exception e)
            {
                testAsync_err(e);
            }
        }
    }

    protected class TestAsyncPeekPoke2 implements Action1<RuntimeException>
    {
        public void action(RuntimeException exp)
        {
            if (exp != null)
            {
                testAsync_err(exp);
                return;
            }

            try
            {
                r.get_pokewire().asyncPeekOutValue(new TestAsyncPeekPoke3());
            }
            catch (Exception e)
            {
                testAsync_err(e);
            }
        }
    }

    protected class TestAsyncPeekPoke3 implements Action3<int[], TimeSpec, RuntimeException>
    {
        public void action(int[] value, TimeSpec ts, RuntimeException exp)
        {
            if (exp != null)
            {
                testAsync_err(exp);
                return;
            }

            try
            {
                RRAssert.areEqual(value[0], 75738261);

                async_wait.countDown();

                System.out.println("Async wire peek-poke test complete");
            }
            catch (Exception e)
            {
                testAsync_err(e);
            }
        }
    }

    public void testEnums()
    {
        RRAssert.areEqual(r.get_testenum1_prop(), testenum1.anothervalue);

        r.set_testenum1_prop(testenum1.hexval1);
    }

    public void testPods()
    {
        testpod1 s1 = new testpod1();
        ServiceTest2_pod.fill_testpod1(s1, 563921043);
        ServiceTest2_pod.verify_testpod1(s1, 563921043);

        MessageElementData s1_m = RobotRaconteurNode.s().packStructure(s1);
        testpod1 s1_1 = RobotRaconteurNode.s().<testpod1[]>unpackStructure(s1_m)[0];
        ServiceTest2_pod.verify_testpod1(s1_1, 563921043);

        teststruct3 s2 = ServiceTest2_pod.fill_teststruct3(858362);
        ServiceTest2_pod.verify_teststruct3(s2, 858362);
        MessageElementData s2_m = RobotRaconteurNode.s().packStructure(s2);
        teststruct3 s2_1 = RobotRaconteurNode.s().<teststruct3>unpackStructure(s2_m);
        ServiceTest2_pod.verify_teststruct3(s2_1, 858362);

        testpod1 p1 = r.get_testpod1_prop();
        ServiceTest2_pod.verify_testpod1(p1, 563921043);
        testpod1 p2 = new testpod1();
        ServiceTest2_pod.fill_testpod1(p2, 85932659);
        r.set_testpod1_prop(p2);

        testpod1 f1 = r.testpod1_func2();
        ServiceTest2_pod.verify_testpod1(f1, 95836295);
        testpod1 f2 = new testpod1();
        ServiceTest2_pod.fill_testpod1(f2, 29546592);
        r.testpod1_func1(f2);

        ServiceTest2_pod.verify_teststruct3(r.get_teststruct3_prop(), 16483675);
        r.set_teststruct3_prop(ServiceTest2_pod.fill_teststruct3(858362));
    }

    // Needs the service from testroot3_impl in this process
    public void testGenerator3AsyncNextLoopback(String url)
    {
        connectService(url);
        try
        {
            synchronized (testroot3_impl.class)
            {
                testroot3_impl.gen_func3_next_count = 0;
            }
            Generator3<UnsignedBytes> g = r.gen_func3("test");
            final CountDownLatch done = new CountDownLatch(1);
            final RuntimeException[] err = new RuntimeException[1];
            g.asyncNext(new UnsignedBytes(new byte[] {1, 2}), new Action1<RuntimeException>() {
                public void action(RuntimeException e)
                {
                    err[0] = e;
                    done.countDown();
                }
            }, 10000);
            try
            {
                RRAssert.isTrue(done.await(20, TimeUnit.SECONDS));
            }
            catch (InterruptedException e)
            {
                throw new RuntimeException(e);
            }
            RRAssert.isTrue(err[0] == null);
            g.close();
            synchronized (testroot3_impl.class)
            {
                RRAssert.areEqual(testroot3_impl.gen_func3_next_count, 1);
            }
        }
        finally
        {
            disconnectService();
        }
    }

    public void testGenerators()
    {
        // Enum generator values are int[]
        Generator2<int[]> ge = r.enum_generator1();
        RRAssert.areEqual(ge.next()[0], testenum1.anothervalue.getValue());
        RRAssert.areEqual(ge.next()[0], testenum1.hexval1.getValue());
        ge.close();

        Generator1<UnsignedBytes, UnsignedBytes> g = r.gen_func4();
        for (int i = 0; i < 3; i++)
        {
            g.next(new UnsignedBytes(new byte[] {}));
        }
        UnsignedBytes b2 = g.next(new UnsignedBytes(new byte[] {2, 3, 4}));
        g.abort();
        try
        {
            g.next(new UnsignedBytes(new byte[] {2, 3, 4}));
        }
        catch (OperationAbortedException e)
        {}

        Generator2<double[]> g2 = r.gen_func1();
        List<double[]> res = g2.nextAll();
        System.out.println(res);

        Generator2<double[]> g3 = r.gen_func1();
        g3.next();
        g3.abort();
        try
        {
            g3.next();
        }
        catch (OperationAbortedException e)
        {
            System.out.println("Caught operation aborted");
        }

        Generator2<double[]> g4 = r.gen_func1();
        g4.next();
        g4.close();
        try
        {
            g4.next();
        }
        catch (StopIterationException e)
        {
            System.out.println("Caught operation aborted");
        }
    }

    public void testMemories()
    {
        test_m1();
        test_m2();
    }

    public void test_m1()
    {
        testpod2[] o1 = new testpod2[32];

        for (int i = 0; i < o1.length; i++)
        {
            o1[i] = new testpod2();
            ServiceTest2_pod.fill_testpod2(o1[i], 59174 + i);
        }

        RRAssert.areEqual(r.get_pod_m1().length(), 1024);

        r.get_pod_m1().write(52, o1, 3, 17);

        testpod2[] o2 = new testpod2[32];

        r.get_pod_m1().read(53, o2, 2, 16);

        for (int i = 2; i < 16; i++)
        {
            ServiceTest2_pod.verify_testpod2(o2[i], 59174 + i + 2);
        }
    }

    public void test_m2()
    {
        PodMultiDimArray s = new PodMultiDimArray(new int[] {3, 3}, new testpod2[9]);

        for (int i = 0; i < 9; i++)
        {
            ((testpod2[])s.pod_array)[i] = new testpod2();
            ServiceTest2_pod.fill_testpod2(((testpod2[])s.pod_array)[i], 75721 + i);
        }

        r.get_pod_m2().write(new long[] {0, 0}, s, new long[] {0, 0}, new long[] {3, 3});

        PodMultiDimArray s2 = new PodMultiDimArray(new int[] {3, 3}, new testpod2[9]);

        r.get_pod_m2().read(new long[] {0, 0}, s2, new long[] {0, 0}, new long[] {3, 3});

        for (int i = 0; i < 9; i++)
        {
            ServiceTest2_pod.verify_testpod2(((testpod2[])s2.pod_array)[i], 75721 + i);
        }
    }

    public void testNamedArrays()
    {
        transform a1 = new transform();
        ServiceTest2_pod.fill_transform(a1, 3956378);
        r.set_testnamedarray1(a1.translation);

        transform a1_1 = new transform();
        a1_1.rotation = a1.rotation;
        a1_1.translation = r.get_testnamedarray1();
        transform a1_2 = new transform();
        ServiceTest2_pod.fill_transform(a1_2, 74637);
        a1_1.rotation = a1_2.rotation;
        ServiceTest2_pod.verify_transform(a1_1, 74637);

        transform a2 = new transform();
        ServiceTest2_pod.fill_transform(a2, 827635);
        r.set_testnamedarray2(a2);

        transform a2_1 = r.get_testnamedarray2();
        ServiceTest2_pod.verify_transform(a2_1, 1294);

        r.set_testnamedarray3(ServiceTest2_pod.fill_transform_array(6, 19274));
        ServiceTest2_pod.verify_transform_array(r.get_testnamedarray3(), 8, 837512);

        r.set_testnamedarray4(ServiceTest2_pod.fill_transform_multidimarray(5, 2, 6385));
        ServiceTest2_pod.verify_transform_multidimarray(r.get_testnamedarray4(), 7, 2, 66134);

        r.set_testnamedarray5(ServiceTest2_pod.fill_transform_multidimarray(3, 2, 7732));
        ServiceTest2_pod.verify_transform_multidimarray(r.get_testnamedarray5(), 3, 2, 773142);
    }

    public void testNamedArrayMemories()
    {
        test_namedarray_m1();
        test_namedarray_m2();
    }

    public void test_namedarray_m1()
    {
        transform[] s = new transform[32];
        for (long i = 0; i < s.length; i++)
        {
            s[(int)i] = new transform();
            ServiceTest2_pod.fill_transform(s[(int)i], 79174 + i);
        }

        RRAssert.areEqual(r.get_namedarray_m1().length(), 512);
        r.get_namedarray_m1().write(23, s, 3, 21);

        transform[] s2 = new transform[32];
        r.get_namedarray_m1().read(24, s2, 2, 18);

        for (long i = 2; i < 18; i++)
        {
            ServiceTest2_pod.verify_transform(s2[(int)i], 79174 + i + 2);
        }
    }

    public void test_namedarray_m2()
    {
        NamedMultiDimArray s = new NamedMultiDimArray(new int[] {3, 3}, new transform[9]);
        transform[] s_array = (transform[])s.namedarray_array;
        for (long i = 0; i < s_array.length; i++)
        {
            s_array[(int)i] = new transform();
            ServiceTest2_pod.fill_transform(s_array[(int)i], 15721 + i);
        }

        r.get_namedarray_m2().write(new long[] {0, 0}, s, new long[] {0, 0}, new long[] {3, 3});

        NamedMultiDimArray s2 = new NamedMultiDimArray(new int[] {3, 3}, new transform[9]);
        r.get_namedarray_m2().read(new long[] {0, 0}, s2, new long[] {0, 0}, new long[] {3, 3});

        transform[] s2_array = (transform[])s2.namedarray_array;
        for (long i = 0; i < s2_array.length; i++)
            ServiceTest2_pod.fill_transform(s2_array[(int)i], 15721 + i);
    }

    static CDouble[] complexFromScalars(double[] a)
    {
        CDouble[] o = new CDouble[a.length / 2];
        for (int j = 0; j < o.length; j++)
            o[j] = new CDouble(a[j * 2], a[j * 2 + 1]);
        return o;
    }

    static CSingle[] complexFromScalars(float[] a)
    {
        CSingle[] o = new CSingle[a.length / 2];
        for (int j = 0; j < o.length; j++)
            o[j] = new CSingle(a[j * 2], a[j * 2 + 1]);
        return o;
    }

    void testComplex()
    {
        CDouble c1_1 = new CDouble(5.708705e+01, -2.328294e-03);
        RRAssert.areEqual(r.get_c1(), c1_1);

        CDouble c1_2 = new CDouble(5.708705e+01, -2.328294e-03);
        r.set_c1(c1_2);

        CDouble[] c2_1 = r.get_c2();
        double[] c2_1_1 = TestVectors.getDoubles("ts3.c2.to_client");
        ca(c2_1, complexFromScalars(c2_1_1));

        double[] c2_2_1 = TestVectors.getDoubles("ts3.c2.to_service");

        r.set_c2(complexFromScalars(c2_2_1));

        MultiDimArray c3_1 = r.get_c3();
        int[] c3_1_1 = TestVectors.getUInt32s("ts3.c3.to_client.dims");
        double[] c3_1_2 = TestVectors.getDoubles("ts3.c3.to_client");
        ca(c3_1.dims, c3_1_1);
        ca((CDouble[])c3_1.array, complexFromScalars(c3_1_2));

        int[] c3_2_1 = TestVectors.getUInt32s("ts3.c3.to_service.dims");
        double[] c3_2_2 = TestVectors.getDoubles("ts3.c3.to_service");
        r.set_c3(new MultiDimArray(c3_2_1, complexFromScalars(c3_2_2)));

        List<CDouble[]> c5_1 = r.get_c5();
        double[] c5_1_1 = TestVectors.getDoubles("ts3.c5.to_client");
        ca(c5_1.get(0), complexFromScalars(c5_1_1));

        List<CDouble[]> c5_2 = new ArrayList<CDouble[]>();
        double[] c5_2_1 = TestVectors.getDoubles("ts3.c5.to_service");
        c5_2.add(complexFromScalars(c5_2_1));
        r.set_c5(c5_2);

        CSingle c7_1 = new CSingle(-5.527021e-18f, -9.848457e+03f);
        RRAssert.areEqual(r.get_c7(), c7_1);

        CSingle c7_2 = new CSingle(9.303345e-12f, -3.865684e-05f);
        r.set_c7(c7_2);

        CSingle[] c8_1 = r.get_c8();
        float[] c8_1_1 = TestVectors.getFloats("ts3.c8.to_client");
        ca(c8_1, complexFromScalars(c8_1_1));

        float[] c8_2_1 = TestVectors.getFloats("ts3.c8.to_service");
        r.set_c8(complexFromScalars(c8_2_1));

        MultiDimArray c9_1 = r.get_c9();
        int[] c9_1_1 = TestVectors.getUInt32s("ts3.c9.to_client.dims");
        float[] c9_1_2 = TestVectors.getFloats("ts3.c9.to_client");
        ca(c9_1.dims, c9_1_1);
        ca((CSingle[])c9_1.array, complexFromScalars(c9_1_2));

        int[] c9_2_1 = TestVectors.getUInt32s("ts3.c9.to_service.dims");
        float[] c9_2_2 = TestVectors.getFloats("ts3.c9.to_service");
        r.set_c9(new MultiDimArray(c9_2_1, complexFromScalars(c9_2_2)));
    }

    void testComplexMemories()
    {
        double[] c_m1_1 = TestVectors.getDoubles("ts3.client.c_m1_1");
        r.get_c_m1().write(10, complexFromScalars(c_m1_1), 0, 8);

        CDouble[] c_m1_3 = new CDouble[8];
        r.get_c_m1().read(10, c_m1_3, 0, 8);

        ca(complexFromScalars(c_m1_1), c_m1_3, 8);

        long[] z = new long[] {0, 0};
        long[] c = new long[] {3, 3};

        int[] c_m2_1 = TestVectors.getUInt32s("ts3.client.c_m2_2.dims");
        double[] c_m2_2 = TestVectors.getDoubles("ts3.client.c_m2_2");
        MultiDimArray c_m2_3 = new MultiDimArray(c_m2_1, complexFromScalars(c_m2_2));
        r.get_c_m2().write(z, c_m2_3, z, c);

        MultiDimArray c_m2_4 = new MultiDimArray(c_m2_1, new CDouble[9]);
        r.get_c_m2().read(z, c_m2_4, z, c);

        ca(c_m2_3.dims, c_m2_4.dims);
        ca((CDouble[])c_m2_3.array, (CDouble[])c_m2_4.array);
    }

    public void testNoLock()
    {
        obj5 o5 = r.get_nolock_test();
        boolean errthrown = false;
        try
        {
            o5.get_p1();
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        o5.get_p2();
        o5.set_p2(0);
        o5.get_p3();

        errthrown = false;
        try
        {
            o5.set_p3(0);
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        errthrown = false;
        try
        {
            o5.f1();
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        o5.f2();

        errthrown = false;
        try
        {
            o5.get_q1().connect(-1).close();
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        o5.get_q2().connect(-1).close();

        errthrown = false;
        try
        {
            o5.get_w1().connect().close();
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        o5.get_w2().connect().close();

        errthrown = false;
        try
        {
            o5.get_m1().length();
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);

        int[] b1 = new int[100];

        o5.get_m2().length();
        o5.get_m2().read(0, b1, 0, 10);
        o5.get_m2().write(0, b1, 0, 10);

        o5.get_m3().length();
        o5.get_m3().read(0, b1, 0, 10);

        errthrown = false;
        try
        {
            o5.get_m3().write(0, b1, 0, 10);
        }
        catch (ObjectLockedException e)
        {
            System.out.println(e.toString());
            errthrown = true;
        }
        RRAssert.isTrue(errthrown);
    }

    public void testBools()
    {
        r.set_b1(true);
        RRAssert.areEqual(r.get_b1(), true);

        r.set_b2(new boolean[] {true, false, false, true, true, true, false, true});
        ca(r.get_b2(), new boolean[] {true, false, true, true, false, true, false});

        MultiDimArray b3_1 = r.get_b3();
        ca(b3_1.dims, new int[] {2, 2});
        ca((boolean[])b3_1.array, new boolean[] {false, true, true, false});
        r.set_b3(new MultiDimArray(new int[] {2, 1}, new boolean[] {true, false}));

        List<boolean[]> b4_1 = r.get_b4();
        RRAssert.areEqual(b4_1.get(0)[0], true);
        List<boolean[]> b4_2 = new ArrayList<boolean[]>();
        b4_2.add(new boolean[] {true});
        r.set_b4(b4_2);

        List<boolean[]> b5_1 = r.get_b5();
        ca(b5_1.get(0), new boolean[] {false, true, false, false});
        List<boolean[]> b5_2 = new ArrayList<boolean[]>();
        b5_2.add(new boolean[] {true, false});
        r.set_b5(b5_2);

        List<MultiDimArray> b6_1 = r.get_b6();
        ca(b6_1.get(0).dims, new int[] {2, 2});
        ca((boolean[])b6_1.get(0).array, new boolean[] {false, true, true, false});
        List<MultiDimArray> b6_2 = new ArrayList<MultiDimArray>();
        b6_2.add(new MultiDimArray(new int[] {2, 1}, new boolean[] {true, false}));
        r.set_b6(b6_2);
    }

    public void testBoolMemories()
    {
        ArrayMemory<boolean[]> c_m5 = r.get_c_m5();
        boolean[] v1_1 = {true, false, false, true, true, false, false, false, true, true};
        c_m5.write(100, v1_1, 1, 8);
        boolean[] v2 = new boolean[10];
        c_m5.read(99, v2, 0, 10);
        for (int i = 1; i < 9; i++)
        {
            RRAssert.areEqual(v2[i], v1_1[i]);
        }

        MultiDimArrayMemory<boolean[]> c_m6 = r.get_c_m6();
        MultiDimArray v3 = new MultiDimArray(new int[] {2, 5}, v1_1);
        c_m6.write(new long[] {0, 0}, v3, new long[] {0, 0}, new long[] {2, 5});

        MultiDimArray v4 = new MultiDimArray(new int[] {2, 5}, new boolean[10]);
        c_m6.read(new long[] {0, 0}, v4, new long[] {0, 0}, new long[] {2, 5});
        ca(v3.dims, v4.dims);
        ca((boolean[])v3.array, (boolean[])v4.array);
    }

    public final void ca(CDouble[] v1, CDouble[] v2)
    {
        RRAssert.areEqual(v1.length, v2.length);
        for (int i = 0; i < v1.length; i++)
        {
            RRAssert.areEqual(v1[i], v2[i]);
        }
    }

    public final void ca(CDouble[] v1, CDouble[] v2, int len)
    {
        RRAssert.areEqual(v1.length, v2.length);

        for (int i = 0; i < len; i++)
        {
            RRAssert.areEqual(v1[i], v2[i]);
        }
    }

    public final void ca(CSingle[] v1, CSingle[] v2)
    {
        RRAssert.areEqual(v1.length, v2.length);
        for (int i = 0; i < v1.length; i++)
        {
            RRAssert.areEqual(v1[i], v2[i]);
        }
    }

    public final void ca(int[] v1, int[] v2)
    {
        RRAssert.areEqual(v1.length, v2.length);
        for (int i = 0; i < v1.length; i++)
        {
            RRAssert.areEqual(v1[i], v2[i]);
        }
    }

    public final void ca(boolean[] v1, boolean[] v2)
    {
        RRAssert.areEqual(v1.length, v2.length);
        for (int i = 0; i < v1.length; i++)
        {
            RRAssert.areEqual(v1[i], v2[i]);
        }
    }

    private void testExceptionParams()
    {

        boolean exp2_caught = false;
        try
        {
            r.test_exception_params2();
        }
        catch (com.robotraconteur.testing.TestService3.test_exception4 exp)
        {
            exp2_caught = true;
            RRAssert.areEqual(exp.getMessage(), "test error2");
            RRAssert.areEqual(exp.errorSubName, "my_error2");
            RRAssert.areNotEqual(exp.errorParam, null);
            HashMap<String, Object> param_map = (HashMap<String, Object>)(exp.errorParam);
            RRAssert.areEqual(param_map.size(), 2);
            RRAssert.areEqual(((int[])param_map.get("param1"))[0], 30);
            RRAssert.areEqual(((String)param_map.get("param2")), "40");
        }

        RRAssert.isTrue(exp2_caught);

        System.out.println("testExceptionParams complete");
    }
}
