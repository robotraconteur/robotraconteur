using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using RobotRaconteur;
using System.IO;

using com.robotraconteur.testing.TestService1;
using com.robotraconteur.testing.TestService2;
using com.robotraconteur.testing.TestService3;
using com.robotraconteur.testing.TestService5;

using System.Threading.Tasks;

namespace RobotRaconteurNETTest
{
// RobotRaconteurNodeSetup creates every ServiceFactory found in the loaded assemblies with the default
// constructor, so that instance must stay a valid TestService1 factory
class InvalidDefStringFactory
    : com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory
{
    bool invalid;

    public InvalidDefStringFactory() : this(false)
    {}

    public InvalidDefStringFactory(bool invalid)
    {
        this.invalid = invalid;
    }

    public override string DefString()
    {
        if (!invalid)
            return base.DefString();
        return "service example.invaliddef\n\nstdver 0.10\n\nobject O\nproperty !bad\nend\n";
    }
}

class TestCustomAuthenticator : IUserAuthenticator
{
    PasswordFileUserAuthenticator native_authenticator =
        new PasswordFileUserAuthenticator("testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock\n");

    public AuthenticatedUser AuthenticateUser(string username, Dictionary<string, object> credentials,
                                              ServerContext context)
    {
        if (!credentials.ContainsKey("password"))
            throw new AuthenticationException("Password required");
        return native_authenticator.AuthenticateUser(username, credentials, context);
    }
}

static class TestServiceListenerContext
{
    public static int events = 0;
    public static int null_contexts = 0;

    public static void RegisterService()
    {
        ServerContext context =
            RobotRaconteurNode.s.RegisterService("RobotRaconteurTestService", "com.robotraconteur.testing.TestService1",
                                                 new RobotRaconteurTest_testroot(null));
        context.AddServerServiceListener(Listener);
    }

    static void Listener(ServerContext context, ServerServiceListenerEventType ev, object parameter)
    {
        events++;
        if (context == null)
            null_contexts++;
    }
}

class Program
{
    static void Main(string[] args)
    {

        string exepath = System.IO.Path.GetDirectoryName(System.Reflection.Assembly.GetExecutingAssembly().Location);
        MultiDimArrayTest.testdatapath = System.IO.Path.Combine(exepath, System.IO.Path.Combine("..", "testdata"));

        RobotRaconteurNode.s.SetExceptionHandler(delegate(Exception e) { Console.WriteLine(e.ToString()); });

        string command = "loopback";

        if (args.Length >= 1)
        {
            command = args[0];
        }

        if (command == "messageelement_scalar")
        {
            using (var m = new MessageElement("v", (ulong)18446744073709551615UL))
            {
                RRAssert.IsTrue(m.ElementType == DataTypes.uint64_t);
                RRAssert.AreEqual(((ulong[])m.Data)[0], 18446744073709551615UL);
            }
            using (var m = new MessageElement("v", (long)-5))
            {
                RRAssert.IsTrue(m.ElementType == DataTypes.int64_t);
                RRAssert.AreEqual(((long[])m.Data)[0], -5L);
            }
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "monitor_lock")
        {
            TcpTransport t = new TcpTransport();
            t.StartServer(0);
            var port = t.GetListenPort();
            RobotRaconteurNode.s.RegisterTransport(t);
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());
            RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
            sup.RegisterServices(t);
            string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService";

            testroot r1 = (testroot)RobotRaconteurNode.s.ConnectService(url);
            testroot r2 = (testroot)RobotRaconteurNode.s.ConnectService(url);
            sub1 o1_1 = r1.get_o1();
            sub1 o1_2 = r2.get_o1();
            using (var l1 = new RobotRaconteurNode.ScopedMonitorLock(o1_1, 5000))
            {
                // A second client cannot take the monitor lock while the first holds it
                RRAssert.ThrowsException<Exception>(
                    delegate() { using (var l2 = new RobotRaconteurNode.ScopedMonitorLock(o1_2, 500)) {} });
            }
            // Dispose released the first lock, so the second client can lock now
            using (var l3 = new RobotRaconteurNode.ScopedMonitorLock(o1_2, 5000))
            {}
            RobotRaconteurNode.s.DisconnectService(r1);
            RobotRaconteurNode.s.DisconnectService(r2);
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_release_client")
        {
            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                var port = setup.TcpTransport.GetListenPort();
                RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
                sup.RegisterServices(setup.TcpTransport);
                string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2";

                var subscription = RobotRaconteurNode.s.SubscribeService(url);
                var c = (com.robotraconteur.testing.TestService3.testroot3)subscription.GetDefaultClientWait(10000);
                subscription.ClaimClient(c);
                subscription.ReleaseClient(c);
                // A released client is managed by the subscription again, so updating the URL with
                // close_connected disconnects it (claimed clients are left connected)
                subscription.UpdateServiceURL(url, null, null, null, true);
                bool disconnected = false;
                for (int i = 0; i < 100; i++)
                {
                    try
                    {
                        var v = c.testenum1_prop;
                    }
                    catch (Exception)
                    {
                        disconnected = true;
                        break;
                    }
                    System.Threading.Thread.Sleep(100);
                }
                RRAssert.IsTrue(disconnected);
                subscription.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_manager_default_details")
        {
            using (var setup = new ClientNodeSetup())
            {
                // UrlUsername, UrlCredentials, ServiceTypes and Filter are left at their defaults (null)
                var details = new ServiceSubscriptionManagerDetails();
                details.Name = "sub1";
                details.ConnectionMethod = ServiceSubscriptionManager_CONNECTION_METHOD.CONNECTION_METHOD_URL;
                details.Urls = new string[] { "rr+tcp://localhost:1/?service=missing" };
                details.Enabled = false;
                var manager = new ServiceSubscriptionManager(new ServiceSubscriptionManagerDetails[] { details });
                RRAssert.IsTrue(manager.GetSubscription("sub1") != null);
                var details2 = new ServiceSubscriptionManagerDetails();
                details2.Name = "sub2";
                details2.Enabled = false;
                manager.AddSubscription(details2);
                RRAssert.IsTrue(manager.GetSubscription("sub2") != null);
                manager.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "servicefactory_servicedef_parse_error")
        {
            // The definition was stored before it was parsed, so after a parse error the next call returned the
            // partially parsed definition
            var f = new InvalidDefStringFactory(true);
            for (int i = 0; i < 2; i++)
            {
                bool err = false;
                try
                {
                    f.ServiceDef();
                }
                catch (RobotRaconteurException)
                {
                    err = true;
                }
                RRAssert.IsTrue(err);
            }
            var f2 = new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory();
            var d1 = f2.ServiceDef();
            RRAssert.IsTrue(d1.Name == "com.robotraconteur.testing.TestService1");
            RRAssert.IsTrue(Object.ReferenceEquals(f2.ServiceDef(), d1));
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "async_connect_listener_stub")
        {
            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                var port = setup.TcpTransport.GetListenPort();
                RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
                sup.RegisterServices(setup.TcpTransport);
                string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2";

                // The listener must receive the connected client, as it does with ConnectService
                object closed_client = null;
                var closed = new System.Threading.ManualResetEvent(false);
                RobotRaconteurNode.ClientServiceListenerDelegate listener =
                    delegate(ServiceStub client, ClientServiceListenerEventType ev, object param)
                {
                    if (ev == ClientServiceListenerEventType.ClientClosed)
                    {
                        closed_client = client;
                        closed.Set();
                    }
                };
                var c = RobotRaconteurNode.s.AsyncConnectService(url, null, null, listener, null, 10000).Result;
                RobotRaconteurNode.s.DisconnectService(c);
                RRAssert.IsTrue(closed.WaitOne(10000));
                RRAssert.IsTrue(Object.ReferenceEquals(closed_client, c));

                var c2 =
                    RobotRaconteurNode.s.AsyncConnectService(new string[] { url }, null, null, listener, null, 10000)
                        .Result;
                closed.Reset();
                RobotRaconteurNode.s.DisconnectService(c2);
                RRAssert.IsTrue(closed.WaitOne(10000));
                RRAssert.IsTrue(Object.ReferenceEquals(closed_client, c2));
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_manager_remove_no_close")
        {
            using (var setup = new ClientNodeSetup())
            {
                var details = new ServiceSubscriptionManagerDetails();
                details.Name = "sub1";
                details.ConnectionMethod = ServiceSubscriptionManager_CONNECTION_METHOD.CONNECTION_METHOD_URL;
                details.Urls = new string[] { "rr+tcp://localhost:1/?service=missing" };
                details.UrlUsername = "";
                details.Enabled = false;
                var manager = new ServiceSubscriptionManager(new ServiceSubscriptionManagerDetails[] { details });
                var s1 = manager.GetSubscription("sub1");
                RRAssert.IsTrue(s1 != null);
                // The removed subscription is no longer managed, even when it is left open
                manager.RemoveSubscription("sub1", false);
                manager.AddSubscription(details);
                var s2 = manager.GetSubscription("sub1");
                RRAssert.IsTrue(s2 != null);
                RRAssert.IsTrue(!Object.ReferenceEquals(s1, s2));
                s1.Close();
                manager.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_connect_failed_throw")
        {
            using (var setup = new ClientNodeSetup())
            {
                // Nothing listens on port 1: every attempt fails and the handler throws each time
                var subscription = RobotRaconteurNode.s.SubscribeService("rr+tcp://localhost:1/?service=missing");
                subscription.ConnectRetryDelay = 100;
                int count = 0;
                subscription.ClientConnectFailed += (sub, id, url, err) =>
                {
                    System.Threading.Interlocked.Increment(ref count);
                    throw new InvalidOperationException("handler error");
                };
                for (int i = 0; i < 200 && System.Threading.Volatile.Read(ref count) < 3; i++)
                {
                    System.Threading.Thread.Sleep(100);
                }
                RRAssert.IsTrue(System.Threading.Volatile.Read(ref count) >= 3);
                subscription.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_disconnect_stub")
        {
            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                var port = setup.TcpTransport.GetListenPort();
                RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
                sup.RegisterServices(setup.TcpTransport);
                string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2";

                // No ClientDisconnected handler: the stub of a disconnected client must still be dropped
                var subscription = RobotRaconteurNode.s.SubscribeService(url);
                var stubs_field = typeof(ServiceSubscription)
                                      .GetField("client_stubs", System.Reflection.BindingFlags.NonPublic |
                                                                    System.Reflection.BindingFlags.Instance);
                var stubs = (Dictionary<int, object>)stubs_field.GetValue(subscription);
                var c1 = subscription.GetDefaultClientWait(10000);
                RRAssert.IsTrue(stubs.Count == 1);
                subscription.UpdateServiceURL(url, null, null, null, true);
                bool ok = false;
                for (int i = 0; i < 100; i++)
                {
                    object c2;
                    if (subscription.TryGetDefaultClientWait(out c2, 1000) && !Object.ReferenceEquals(c2, c1))
                    {
                        int n;
                        lock (subscription)
                        {
                            n = stubs.Count;
                        }
                        if (n == 1)
                        {
                            ok = true;
                            break;
                        }
                    }
                    System.Threading.Thread.Sleep(100);
                }
                RRAssert.IsTrue(ok);
                subscription.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "subscription_async_default_client")
        {
            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                var port = setup.TcpTransport.GetListenPort();
                RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
                sup.RegisterServices(setup.TcpTransport);
                string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2";

                // The stub returned by AsyncGetDefaultClient must be the one the subscription hands out later
                var subscription = RobotRaconteurNode.s.SubscribeService(url);
                var c1 = subscription.AsyncGetDefaultClient(10000).Result;
                var c2 = subscription.GetDefaultClient();
                RRAssert.IsTrue(Object.ReferenceEquals(c1, c2));
                foreach (var c3 in subscription.GetConnectedClients().Values)
                {
                    RRAssert.IsTrue(Object.ReferenceEquals(c1, c3));
                }

                // A sub object already returned by an objref must not get a second stub from a sub object
                // subscription
                var o4 = ((com.robotraconteur.testing.TestService3.testroot3)c2).get_o4();
                var so = subscription.SubscribeSubObject("*.o4");
                var o4b = so.GetDefaultClientWait(10000);
                RRAssert.IsTrue(Object.ReferenceEquals(o4, o4b));
                subscription.Close();
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "exit_without_shutdown")
        {
            // Main set an exception handler; returning without RobotRaconteurNode.s.Shutdown() must not crash
            // when the native node is destroyed at process exit
            var v = new RobotRaconteurVersion(1, 2, 3, 4);
            Console.WriteLine("Test completed " + v.ToString());
            return;
        }

        if (command == "varvalue_bool_complex")
        {
            var b = new bool[] { true, false, true };
            using (var m = MessageElementUtil.PackVarType("b", b))
            {
                RRAssert.IsTrue(m.ElementType == DataTypes.bool_t);
                var b2 = (bool[])RobotRaconteurNode.s.UnpackVarType(m);
                RRAssert.IsTrue(b.SequenceEqual(b2));
            }
            var cd = new CDouble[] { new CDouble(1.5, -2.5), new CDouble(3, 4) };
            using (var m = MessageElementUtil.PackVarType("cd", cd))
            {
                RRAssert.IsTrue(m.ElementType == DataTypes.cdouble_t);
                var cd2 = (CDouble[])RobotRaconteurNode.s.UnpackVarType(m);
                RRAssert.IsTrue(cd.SequenceEqual(cd2));
            }
            var cs = new CSingle[] { new CSingle(1.5f, -2.5f) };
            using (var m = MessageElementUtil.PackVarType("cs", cs))
            {
                RRAssert.IsTrue(m.ElementType == DataTypes.csingle_t);
                var cs2 = (CSingle[])RobotRaconteurNode.s.UnpackVarType(m);
                RRAssert.IsTrue(cs.SequenceEqual(cs2));
            }
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "json")
        {
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService3.com__robotraconteur__testing__TestService3Factory());

            using (var codec = new JsonCodec())
            {
                RRAssert.AreEqual(codec.EncodeValue<double>(1.5, "double"), "1.5");
                RRAssert.AreEqual(codec.DecodeValue<double>("1.5", "double"), 1.5);

                var d = new double[] { 1, 2.5 };
                string j = codec.EncodeValue(d, "double[]");
                RRAssert.AreEqual(j, "[1.0,2.5]");
                RRAssert.IsTrue(d.SequenceEqual(codec.DecodeValue<double[]>(j, "double[]")));

                // Non-ASCII text, including a character outside the BMP: string values cross as UTF-8,
                // not in the ANSI code page
                string su = "hello \u00e9 \u65e5\u672c \U0001F600";
                RRAssert.AreEqual(codec.DecodeValue<string>(codec.EncodeValue(su, "string"), "string"), su);
                string su_type;
                RRAssert.AreEqual(codec.DecodeDocument<string>(codec.EncodeDocument(su, "string"), out su_type), su);

                var l = new List<string> { "a", "b" };
                var l2 = codec.DecodeValue<List<string>>(codec.EncodeValue(l, "string{list}"), "string{list}");
                RRAssert.IsTrue(l.SequenceEqual(l2));

                var m = new Dictionary<int, string> { { 1, "a" }, { 5, "b" } };
                var m2 =
                    codec.DecodeValue<Dictionary<int, string>>(codec.EncodeValue(m, "string{int32}"), "string{int32}");
                RRAssert.AreEqual(m2.Count, 2);
                RRAssert.AreEqual(m2[5], "b");

                string type_s = "com.robotraconteur.testing.TestService1.teststruct2";
                var s1 = new teststruct2();
                s1.mydat = new double[] { 3, 4 };
                var s2 = codec.DecodeValue<teststruct2>(codec.EncodeValue(s1, type_s), type_s);
                RRAssert.IsTrue(s1.mydat.SequenceEqual(s2.mydat));

                string type_v = "com.robotraconteur.testing.TestService3.vector3";
                var v = new vector3();
                v.x = 1;
                v.z = 3;
                var v2 = codec.DecodeValue<vector3>(codec.EncodeValue(v, type_v), type_v);
                RRAssert.AreEqual(v2.x, 1.0);
                RRAssert.AreEqual(v2.z, 3.0);

                string type_e = "com.robotraconteur.testing.TestService3.testenum1";
                RRAssert.AreEqual(codec.EncodeValue(testenum1.anothervalue2, type_e), "-2");
                RRAssert.IsTrue(codec.DecodeValue<testenum1>("-2", type_e) == testenum1.anothervalue2);

                object vv = new int[] { 1, 2 };
                var vv2 = (int[])codec.DecodeValue<object>(codec.EncodeValue(vv, "int32[]"), "int32[]");
                RRAssert.IsTrue(vv2.SequenceEqual(new int[] { 1, 2 }));

                string doc = codec.EncodeDocument(s1, type_s);
                string doc_type;
                var s3 = codec.DecodeDocument<teststruct2>(doc, out doc_type);
                RRAssert.AreEqual(doc_type, type_s);
                RRAssert.IsTrue(s1.mydat.SequenceEqual(s3.mydat));
                var s4 = (teststruct2)codec.DecodeDocument<object>(doc, out doc_type);
                RRAssert.IsTrue(s1.mydat.SequenceEqual(s4.mydat));

                codec.UseBase64 = true;
                RRAssert.IsTrue(codec.UseBase64);
                RRAssert.IsTrue(codec.EncodeValue(d, "double[]").Contains("$b64value"));
                RRAssert.IsTrue(
                    d.SequenceEqual(codec.DecodeValue<double[]>(codec.EncodeValue(d, "double[]"), "double[]")));
                codec.UseBase64 = false;
                codec.Base64ArrayLengthThreshold = 1;
                RRAssert.IsTrue(codec.EncodeValue(d, "double[]").Contains("$b64value"));
                codec.Base64ArrayLengthThreshold = -1;
                codec.Indent = 2;
                RRAssert.IsTrue(codec.EncodeDocument(d, "double[]").Contains("\n"));
                codec.Indent = -1;
                codec.EmbedServiceDefinitions = true;
                RRAssert.IsTrue(codec.EncodeDocument(s1, type_s).Contains("$robotraconteur-robdef"));

                bool failed = false;
                try
                {
                    codec.DecodeValue<double[]>("[1,", "double[]");
                }
                catch (ArgumentException)
                {
                    failed = true;
                }
                RRAssert.IsTrue(failed);
            }

            RRAssert.IsTrue(RobotRaconteurNET.IsStringName("abc"));

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "service_listener_event_type")
        {
            RRAssert.AreEqual(Enum.GetName(typeof(ServerServiceListenerEventType), 1), "ServiceClosed");
            RRAssert.AreEqual(Enum.GetName(typeof(ServerServiceListenerEventType), 2), "ClientConnected");
            RRAssert.AreEqual(Enum.GetName(typeof(ServerServiceListenerEventType), 3), "ClientDisconnected");
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "version_equals")
        {
            var v1 = new RobotRaconteurVersion(1, 2, 3, 4);
            var v2 = new RobotRaconteurVersion(1, 2, 3, 4);
            var v3 = new RobotRaconteurVersion(1, 2, 3, 5);
            RobotRaconteurVersion vnull = null;
            RRAssert.IsTrue(v1 == v2);
            RRAssert.IsFalse(v1 == v3);
            RRAssert.IsTrue(v1 != v3);
            RRAssert.IsFalse(v1 == null);
            RRAssert.IsTrue(v1 != null);
            RRAssert.IsFalse(null == v1);
            RRAssert.IsTrue(vnull == null);
            RRAssert.IsFalse(vnull != null);
            RRAssert.IsTrue(v1.Equals(v2));
            RRAssert.IsFalse(v1.Equals(v3));
            RRAssert.IsFalse(v1.Equals(null));
            RRAssert.IsFalse(v1.Equals("1.2.3.4"));
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "custom_authenticator")
        {
            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                var port = setup.TcpTransport.GetListenPort();
                var testservice = new testroot3_impl();
                Dictionary<string, string> policies = new Dictionary<string, string>();
                policies.Add("requirevaliduser", "true");
                var security = new ServiceSecurityPolicy(new TestCustomAuthenticator(), policies);
                RobotRaconteurNode.s.RegisterService("RobotRaconteurTestService2_auth",
                                                     "com.robotraconteur.testing.TestService3", testservice, security);
                string url = "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2_auth";

                // Valid login: the C# authenticator receives the credentials and calls the native
                // PasswordFileUserAuthenticator
                var cred1 = new Dictionary<string, object>();
                cred1.Add("password", "testpass1");
                var c1 = (com.robotraconteur.testing.TestService3.testroot3)RobotRaconteurNode.s.ConnectService(
                    url, "testuser1", cred1);
                var v1 = c1.testenum1_prop;
                RobotRaconteurNode.s.DisconnectService(c1);

                // Invalid login: the authenticator throws, the client gets an error
                var cred2 = new Dictionary<string, object>();
                cred2.Add("password", "wrongpassword");
                RRAssert.ThrowsException<Exception>(delegate() {
                    var c2 = (com.robotraconteur.testing.TestService3.testroot3)RobotRaconteurNode.s.ConnectService(
                        url, "testuser1", cred2);
                    var v2 = c2.testenum1_prop;
                });
                RobotRaconteurNode.s.CloseService("RobotRaconteurTestService2_auth");
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "nodesetup_preregistered")
        {
            // A service type registered before the node setup must not make the setup fail
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            using (var setup = new ClientNodeSetup())
            {
                RRAssert.IsTrue(
                    RobotRaconteurNode.s.IsServiceTypeRegistered("com.robotraconteur.testing.TestService1"));
                RRAssert.IsTrue(
                    RobotRaconteurNode.s.IsServiceTypeRegistered("com.robotraconteur.testing.TestService3"));
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "director_return_copy")
        {
            DirectorReturnTest.Run();
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "service_listener_context")
        {
            // The listener must receive the context even if the caller does not keep it
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());
            // Use another thread so no reference to the context stays on this stack
            var register_thread = new System.Threading.Thread(TestServiceListenerContext.RegisterService);
            register_thread.Start();
            register_thread.Join();
            for (int i = 0; i < 10; i++)
            {
                GC.Collect();
                GC.WaitForPendingFinalizers();
            }
            RobotRaconteurNode.s.CloseService("RobotRaconteurTestService");
            RobotRaconteurNode.s.Shutdown();
            RRAssert.AreEqual(TestServiceListenerContext.events, 1);
            RRAssert.AreEqual(TestServiceListenerContext.null_contexts, 0);
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "loopback")
        {

            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            TcpTransport t = new TcpTransport();
            t.StartServer(0);
            t.EnableNodeDiscoveryListening();
            t.EnableNodeAnnounce();

            var port = t.GetListenPort();

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            // MultiDimArrayTest.Test();

            RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
            sup.RegisterServices(t);

            int count = 1;

            if (args.Length >= 2)
            {
                count = int.Parse(args[1]);
            }

            for (int i = 0; i < count; i++)
            {

                ServiceTestClient c = new ServiceTestClient();
                c.RunFullTest("rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService",
                              "rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService_auth");
                // System.Threading.Thread.Sleep(100);
            }

            /* c = new ServiceTestClient();
             c.RunFullTest("tcp://localhost:2323/{0}/RobotRaconteurTestService",
             "tcp://localhost:2323/{0}/RobotRaconteurTestService_auth"); System.Threading.Thread.Sleep(1000);*/

            /*System.Threading.Thread.Sleep(10000);

            ServiceInfo2[] services = RobotRaconteurNode.s.FindServiceByType("RobotRaconteurTestService.testroot", new
            string[] { "tcp" });*/

            try
            {
                object o = RobotRaconteurNode.s.ConnectService("rr+tcp://localhost:" + port.ToString() +
                                                               "/?service=RobotRaconteurTestService");
            }
            catch
            {}

            // System.Threading.Thread.Sleep(17000);

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "managed")
        {
            // ManagedTransport wrapper test. With no further arguments, checks argument validation
            // and CreateFromEnvironment. With "<broker socket> <scheme> <server nodename>", runs the
            // full service test against a test server attached to an external broker.
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();
            string[][] bad_schemes = { new string[] {}, new string[] { "Bad Scheme" }, new string[] { "rr+tcp" },
                                       new string[] { "rr+a", "rr+a" } };
            foreach (var s in bad_schemes)
            {
                try
                {
                    var t = new ManagedTransport(RobotRaconteurNode.s, "/nonexistent/broker.sock", new vectorstring(s));
                    t.Start();
                    throw new Exception("ManagedTransport accepted invalid schemes");
                }
                catch (ArgumentException)
                {}
            }
            if (Environment.GetEnvironmentVariable("ROBOTRACONTEUR_MANAGED_BROKERS") == null &&
                ManagedTransport.CreateFromEnvironment(RobotRaconteurNode.s).Count != 0)
            {
                throw new Exception("CreateFromEnvironment returned transports");
            }

            if (args.Length >= 4)
            {
                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());
                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService3.com__robotraconteur__testing__TestService3Factory());
                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService5.com__robotraconteur__testing__TestService5Factory());
                var opts = new map_strstr();
                opts["role"] = "client";
                var t = new ManagedTransport(RobotRaconteurNode.s, args[1], new vectorstring(new string[] { args[2] }),
                                             opts);
                RobotRaconteurNode.s.RegisterTransport(t);
                t.Start();
                if (!t.IsBrokerConnected())
                    throw new Exception("ManagedTransport not connected to broker");
                string url = args[2] + ":///?nodename=" + args[3] + "&service=RobotRaconteurTestService";
                var stest = new ServiceTestClient();
                stest.RunFullTest(url, url + "_auth");

                object o = RobotRaconteurNode.s.ConnectService(url);
                if (!t.IsSecurePeerIdentityVerified(o))
                    throw new Exception("Managed peer identity not verified");
                Console.WriteLine("Managed peer: " + t.GetSecurePeerIdentity(o) + " " +
                                  t.GetConnectionAttributes(o)["mode"]);
                RobotRaconteurNode.s.DisconnectService(o);
                t.Close();
            }
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Managed test completed");
            return;
        }

        if (command == "loopback2")
        {

            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService2", 0,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {
                // MultiDimArrayTest.Test();

                var port = setup.TcpTransport.GetListenPort();

                RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
                sup.RegisterServices(setup.TcpTransport);

                ServiceTestClient2 c = new ServiceTestClient2();
                c.RunFullTest("rr+tcp://localhost:" + port.ToString() + "/?service=RobotRaconteurTestService2");
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "loopback3")
        {

            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            using (var setup = new ServerNodeSetup("com.robotraconteur.testing.TestService3", 4567,
                                                   RobotRaconteurNodeSetupFlags.ENABLE_TCP_TRANSPORT |
                                                       RobotRaconteurNodeSetupFlags.TCP_TRANSPORT_START_SERVER))
            {

                RobotRaconteurTestServiceSupport3 sup = new RobotRaconteurTestServiceSupport3();
                sup.RegisterServices();

                ServiceTestClient3 c = new ServiceTestClient3();
                c.RunFullTest("rr+tcp://localhost:4567/?service=RobotRaconteurTestService3");
            }
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "client")
        {

            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string url = args[1];
            string url_auth = args[2];

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            HardwareTransport t4 = new HardwareTransport();
            RobotRaconteurNode.s.RegisterTransport(t4);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            // MultiDimArrayTest.Test();

            RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
            sup.RegisterServices(t);

            int count = 1;

            if (args.Length >= 4)
            {
                count = int.Parse(args[3]);
            }

            for (int i = 0; i < count; i++)
            {

                ServiceTestClient c = new ServiceTestClient();
                c.RunFullTest(url, url_auth);
                // System.Threading.Thread.Sleep(100);
            }

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "client2")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string url = args[1];

            TcpTransport t = new TcpTransport();

            t.EnableNodeDiscoveryListening();

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService3.com__robotraconteur__testing__TestService3Factory());

            // MultiDimArrayTest.Test();

            RobotRaconteurTestServiceSupport2 sup = new RobotRaconteurTestServiceSupport2();
            sup.RegisterServices(t);

            ServiceTestClient2 c = new ServiceTestClient2();
            c.RunFullTest(url);

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "client3")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string url = args[1];

            TcpTransport t = new TcpTransport();

            t.EnableNodeDiscoveryListening();

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService5.com__robotraconteur__testing__TestService5Factory());

            ServiceTestClient3 c = new ServiceTestClient3();
            c.RunFullTest(url);

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");
            return;
        }

        if (command == "server")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            int port;
            if (args[1] == "sharer")
            {
                port = -1;
            }
            else
            {
                port = Int32.Parse(args[1]);
            }
            string name = args[2];

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);
            t2.StartServerAsNodeName(name);

            TcpTransport t = new TcpTransport();
            t.EnableNodeAnnounce();
            if (port > 0)
            {
                t.StartServer(port);
            }
            else
            {
                t.StartServerUsingPortSharer();
            }

            try
            {
                t.LoadTlsNodeCertificate();
            }
            catch (Exception)
            {
                Console.WriteLine("warning: Could not load local node certificate");
            }

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService3.com__robotraconteur__testing__TestService3Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService5.com__robotraconteur__testing__TestService5Factory());

            RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
            sup.RegisterServices(t);

            RobotRaconteurTestServiceSupport2 sup2 = new RobotRaconteurTestServiceSupport2();
            sup2.RegisterServices(t);

            RobotRaconteurTestServiceSupport2 sup3 = new RobotRaconteurTestServiceSupport2();
            sup3.RegisterServices(t);

            Console.WriteLine("Server started, press enter to quit");
            Console.ReadLine();
            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test complete, no error detected");
            return;
        }

        if (command == "findservicebytype")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string type = args[1];
            // cSpell: ignore tschemes
            string[] tschemes = args[2].Split(new char[] { ',' });

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            System.Threading.Thread.Sleep(6000);

            ServiceInfo2[] ret = RobotRaconteurNode.s.FindServiceByType(type, tschemes);

            foreach (ServiceInfo2 r in ret)
            {
                print_ServiceInfo2(r);
            }

            var t1 = RobotRaconteurNode.s.AsyncFindServiceByType(type, tschemes);
            t1.Wait();
            var ret2 = t1.Result;
            {
                foreach (ServiceInfo2 r in ret2)
                {
                    print_ServiceInfo2(r);
                }
            }

            System.Threading.Thread.Sleep(10000);
            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "findnodebyid")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            NodeID id = new NodeID(args[1]);
            string[] tschemes = args[2].Split(new char[] { ',' });

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            System.Threading.Thread.Sleep(6000);

            NodeInfo2[] ret = RobotRaconteurNode.s.FindNodeByID(id, tschemes);

            foreach (NodeInfo2 r in ret)
            {
                print_NodeInfo2(r);
            }

            var ts1 = RobotRaconteurNode.s.AsyncFindNodeByID(id, tschemes);
            ts1.Wait();
            var ret2 = ts1.Result;
            {
                foreach (NodeInfo2 r in ret2)
                {
                    print_NodeInfo2(r);
                }
            }

            System.Threading.Thread.Sleep(10000);
            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "findnodebyname")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string name = args[1];
            string[] tschemes = args[2].Split(new char[] { ',' });

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            System.Threading.Thread.Sleep(6000);

            NodeInfo2[] ret = RobotRaconteurNode.s.FindNodeByName(name, tschemes);

            foreach (NodeInfo2 r in ret)
            {
                print_NodeInfo2(r);
            }

            var ts1 = RobotRaconteurNode.s.AsyncFindNodeByName(name, tschemes);
            ts1.Wait();
            var ret2 = ts1.Result;
            {
                foreach (NodeInfo2 r in ret2)
                {
                    print_NodeInfo2(r);
                }
            }

            System.Threading.Thread.Sleep(10000);
            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "stresstestclient")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string url1 = args[1];

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            servicetest_count = 0;
            servicetest_keepgoing = true;

            object obj = RobotRaconteurNode.s.ConnectService(url1);
            async_testroot o = (async_testroot)obj;
            testroot o2 = (testroot)obj;
            o.async_func3(1, 2).ContinueWith(ts1 => servicetest2(o, ts1));

            Pipe<double>.PipeEndpoint p = o2.broadcastpipe.Connect(-1);
            p.PacketReceivedEvent += servicetest7;
            Wire<double>.WireConnection w = o2.broadcastwire.Connect();
            RobotRaconteur.Timer tt =
                RobotRaconteurNode.s.CreateTimer(40, delegate(TimerEvent ev) { servicetest5(p, w, ev); });
            tt.Start();

            Console.WriteLine("Press enter to quit");
            Console.ReadLine();
            servicetest_keepgoing = false;
            tt.Stop();
            RobotRaconteurNode.s.Shutdown();

            return;
        }

        if (command == "latencytestclient" || command == "latencytestclient2")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            string url1 = args[1];

            LocalTransport t2 = new LocalTransport();
            RobotRaconteurNode.s.RegisterTransport(t2);

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            servicetest_count = 0;
            servicetest_keepgoing = true;

            object obj = RobotRaconteurNode.s.ConnectService(url1);
            async_testroot o = (async_testroot)obj;
            testroot o2 = (testroot)obj;

            var o3 = o2.get_o1();

            int iters = 100000;

            var d = new double[10];

            DateTime start;
            DateTime end;

            if (command == "latencytestclient")
            {
                start = DateTime.UtcNow;
                for (int i = 0; i < iters; i++)
                {
                    o3.d1 = d;
                }
                end = DateTime.UtcNow;
            }
            else
            {
                start = DateTime.UtcNow;
                for (int i = 0; i < iters; i++)
                {
                    var dummy = o2.struct1;
                }
                end = DateTime.UtcNow;
            }

            var diff = (end - start).Ticks / (TimeSpan.TicksPerMillisecond / 1000);

            double period = ((double)diff) / ((double)iters);

            Console.WriteLine("Period = {0}", period);

            RobotRaconteurNode.s.Shutdown();

            return;
        }

        if (command == "peeridentity")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            if (args.Length < 2)
            {
                Console.WriteLine("Usage for peeridentity:  RobotRaconteurTest peeridentity url [nodeid]");
                return;
            }

            var url1 = args[1];
            Console.WriteLine(url1);
            var c = new TcpTransport();

            if (args.Length > 2)
            {
                var nodeid = args[2];

                var id = new NodeID(nodeid);

                RobotRaconteurNode.s.NodeID = id;

                try
                {
                    c.LoadTlsNodeCertificate();
                }
                catch (Exception)
                {
                    Console.WriteLine("warning: Could not load local node certificate");
                }
            }

            Console.WriteLine(RobotRaconteurNode.s.NodeID);
            var c2 = new LocalTransport();

            var c5 = new HardwareTransport();

            RobotRaconteurNode.s.RegisterTransport(c);
            RobotRaconteurNode.s.RegisterTransport(c2);

            RobotRaconteurNode.s.RegisterTransport(c5);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            var oo = (testroot)RobotRaconteurNode.s.ConnectService(url1);
            oo.func3(1.0, 2.3);

            if (c.IsTransportConnectionSecure(oo))
            {
                Console.WriteLine("Connection is secure");

                if (c.IsSecurePeerIdentityVerified(oo))
                {
                    Console.WriteLine("Peer identity is verified: " + c.GetSecurePeerIdentity(oo));
                }
                else
                {
                    Console.WriteLine("Peer identity is not verified");
                }
            }
            else
            {
                Console.WriteLine("Connection is not secure");
            }

            RobotRaconteurNode.s.Shutdown();

            Console.WriteLine("Test completed, no errors detected");
            return;
        }

        if (command == "multidimarraytest")
        {
            MultiDimArrayTest.Test();
            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "subscribertest")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            if (args.Length < 2)
            {
                Console.WriteLine("Usage for subscribertest:  RobotRaconteurTest subscribertest servicetype");
                return;
            }

            var servicetype = args[1];

            LocalTransport t2 = new LocalTransport();
            t2.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t2);

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            HardwareTransport t3 = new HardwareTransport();
            RobotRaconteurNode.s.RegisterTransport(t3);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            var subscription = RobotRaconteurNode.s.SubscribeServiceByType(new string[] { servicetype });

            subscription.ClientConnected += delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
            {
                Console.WriteLine("Client connected: " + d.NodeID.ToString() + ", " + d.ServiceName);
                testroot e1 = (testroot)e;
                Console.WriteLine("d1 = " + e1.d1);
            };

            subscription.ClientDisconnected += delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
            {
                Console.WriteLine("Client disconnected: " + d.NodeID.ToString() + ", " + d.ServiceName);
            };

            var wire_subscription = subscription.SubscribeWire<double>("broadcastwire");
            wire_subscription.WireValueChanged += delegate(WireSubscription<double> c, double d, TimeSpec e) {
                // Console.WriteLine("Wire value changed: " + d);
            };

            var pipe_subscription = subscription.SubscribePipe<double>("broadcastpipe");
            pipe_subscription.PipePacketReceived += delegate(PipeSubscription<double> c)
            {
                double val;
                while (c.TryReceivePacket(out val))
                {
                    Console.WriteLine("Received pipe packet: " + val);
                }
            };

            System.Threading.Thread.Sleep(6000);

            var connected_clients = subscription.GetConnectedClients();

            foreach (var c in connected_clients)
            {
                Console.WriteLine("Client: " + c.Key.NodeID + ", " + c.Key.ServiceName);
            }

            TimeSpec w1_time = null;
            double w1_value;
            var w1_res = wire_subscription.TryGetInValue(out w1_value);

            if (w1_res)
            {
                Console.WriteLine("Got broadcastwire value: " + w1_value + " " + w1_time?.seconds);
            }

            Console.WriteLine("Waiting for services...");

            Console.ReadLine();

            RobotRaconteurNode.s.Shutdown();

            return;
        }

        if (command == "subscriberurltest")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            if (args.Length < 2)
            {
                Console.WriteLine("Usage for subscriberurltest:  RobotRaconteurTest subscriberurltest url");
                return;
            }

            var url = args[1];

            LocalTransport t2 = new LocalTransport();
            t2.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t2);

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            HardwareTransport t3 = new HardwareTransport();
            RobotRaconteurNode.s.RegisterTransport(t3);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            var subscription = RobotRaconteurNode.s.SubscribeService(url);

            subscription.ClientConnected += delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
            {
                Console.WriteLine("Client connected: " + d.NodeID.ToString() + ", " + d.ServiceName);
                testroot e1 = (testroot)e;
                Console.WriteLine("d1 = " + e1.d1);
            };

            subscription.ClientDisconnected += delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
            {
                Console.WriteLine("Client disconnected: " + d.NodeID.ToString() + ", " + d.ServiceName);
            };

            subscription.ClientConnectFailed +=
                delegate(ServiceSubscription c, ServiceSubscriptionClientID d, string[] url2, Exception err)
            {
                Console.WriteLine("Client connect failed: " + d.NodeID.ToString() + " url: " + String.Join(",", url2) +
                                  err.ToString());
            };

            subscription.AsyncGetDefaultClient(1000).ContinueWith(delegate(Task<object> res) {
                if (res.IsFaulted)
                {
                    Console.WriteLine("AsyncGetDefaultClient failed");
                }
                else if (res.Result == null)
                {
                    Console.WriteLine("AsyncGetDefaultClient returned null");
                }
                else
                {
                    Console.WriteLine($"AsyncGetDefaultClient successful: {res.Result}");
                }
            });
            var client2 = subscription.GetDefaultClientWait(6000);
            object client3;
            var try_res = subscription.TryGetDefaultClientWait(out client3, 6000);
            Console.WriteLine($"try_res = {try_res}");

            var connected_clients = subscription.GetConnectedClients();

            foreach (var c in connected_clients)
            {
                Console.WriteLine("Client: " + c.Key.NodeID + ", " + c.Key.ServiceName);
            }

            try
            {
                Console.WriteLine(((testroot)subscription.GetDefaultClient()).d1);
            }
            catch (Exception)
            {
                Console.WriteLine("Client not connected");
            }

            object client1;
            subscription.TryGetDefaultClient(out client1);

            Console.WriteLine("Waiting for services...");

            Console.ReadLine();

            RobotRaconteurNode.s.Shutdown();

            return;
        }

        if (command == "subscriberfiltertest")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            if (args.Length < 2)
            {
                throw new Exception(
                    "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest servicetype");
            }

            var servicetype = args[1];

            var f = new ServiceSubscriptionFilter();

            if (args.Length >= 3)
            {
                var subcommand = args[2];

                if (subcommand == "nodeid")
                {
                    if (args.Length < 4)
                    {
                        throw new Exception(
                            "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest nodeid <nodeid>");
                    }

                    var n = new ServiceSubscriptionFilterNode();
                    n.NodeID = new NodeID(args[3]);
                    f.Nodes = new ServiceSubscriptionFilterNode[] { n };
                }

                else if (subcommand == "nodename")
                {
                    if (args.Length < 4)
                    {
                        throw new Exception(
                            "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest nodename <nodename>");
                    }

                    var n = new ServiceSubscriptionFilterNode();
                    n.NodeName = args[3];
                    f.Nodes = new ServiceSubscriptionFilterNode[] { n };
                }
                else if (subcommand == "nodeidscheme")
                {
                    if (args.Length < 5)
                    {
                        throw new Exception(
                            "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest nodeidscheme <nodeid> <schemes>");
                    }

                    var n = new ServiceSubscriptionFilterNode();
                    n.NodeID = new NodeID(args[3]);
                    f.Nodes = new ServiceSubscriptionFilterNode[] { n };
                    f.TransportSchemes = args[4].Split(new char[] { ',' });
                }
                else if (subcommand == "nodeidauth")
                {
                    if (args.Length < 6)
                    {
                        throw new Exception(
                            "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest nodeidauth <nodeid> <username> <password>");
                    }

                    var n = new ServiceSubscriptionFilterNode();
                    n.NodeID = new NodeID(args[3]);
                    n.Username = args[4];
                    n.Credentials = new Dictionary<string, object>() { { "password", args[5] } };
                    f.Nodes = new ServiceSubscriptionFilterNode[] { n };
                }
                else if (subcommand == "servicename")
                {
                    if (args.Length < 4)
                    {
                        throw new Exception(
                            "Usage for subscriberfiltertest:  RobotRaconteurTest subscriberfiltertest servicename <servicename>");
                    }

                    var n = new ServiceSubscriptionFilterNode();
                    f.ServiceNames = new string[] { args[3] };
                }
                else if (subcommand == "predicate")
                {
                    f.Predicate = delegate(ServiceInfo2 info)
                    {
                        Console.WriteLine("Predicate: " + info.NodeName);
                        return info.NodeName == "testprog";
                    };
                }
                else
                {
                    throw new Exception("Unknown subscriberfiltertest command");
                }

                LocalTransport t2 = new LocalTransport();
                t2.EnableNodeDiscoveryListening();
                RobotRaconteurNode.s.RegisterTransport(t2);

                TcpTransport t = new TcpTransport();
                t.EnableNodeDiscoveryListening();
                RobotRaconteurNode.s.RegisterTransport(t);

                HardwareTransport t3 = new HardwareTransport();
                RobotRaconteurNode.s.RegisterTransport(t3);

                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
                RobotRaconteurNode.s.RegisterServiceType(
                    new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

                var subscription = RobotRaconteurNode.s.SubscribeServiceByType(new string[] { servicetype }, f);

                subscription.ClientConnected += delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
                {
                    Console.WriteLine("Client connected: " + d.NodeID.ToString() + ", " + d.ServiceName);
                    testroot e1 = (testroot)e;
                    Console.WriteLine("d1 = " + e1.d1);
                };

                subscription.ClientDisconnected +=
                    delegate(ServiceSubscription c, ServiceSubscriptionClientID d, object e)
                {
                    Console.WriteLine("Client disconnected: " + d.NodeID.ToString() + ", " + d.ServiceName);
                };

                Console.ReadLine();

                RobotRaconteurNode.s.Shutdown();

                return;
            }

            return;
        }

        if (command == "serviceinfo2subscribertest")
        {
            RobotRaconteurNode.s.SetLogLevelFromEnvVariable();

            if (args.Length < 2)
            {
                Console.WriteLine("Usage for subscribertest:  RobotRaconteurTest subscribertest servicetype");
                return;
            }

            var servicetype = args[1];

            LocalTransport t2 = new LocalTransport();
            t2.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t2);

            TcpTransport t = new TcpTransport();
            t.EnableNodeDiscoveryListening();
            RobotRaconteurNode.s.RegisterTransport(t);

            HardwareTransport t3 = new HardwareTransport();
            RobotRaconteurNode.s.RegisterTransport(t3);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            var subscription = RobotRaconteurNode.s.SubscribeServiceInfo2(new string[] { servicetype });
            subscription.ServiceDetected +=
                delegate(ServiceInfo2Subscription sub, ServiceSubscriptionClientID id, ServiceInfo2 info)
            {
                Console.WriteLine("Service detected: " + info.NodeID.ToString() + ", " + info.Name);
            };

            subscription.ServiceLost +=
                delegate(ServiceInfo2Subscription sub, ServiceSubscriptionClientID id, ServiceInfo2 info)
            {
                Console.WriteLine("Service lost: " + info.NodeID.ToString() + ", " + info.Name);
            };

            System.Threading.Thread.Sleep(6000);

            var connected_clients = subscription.GetDetectedServiceInfo2();

            foreach (var c in connected_clients)
            {
                Console.WriteLine("Client: " + c.Key.NodeID + ", " + c.Key.ServiceName);
            }

            Console.WriteLine("Waiting for services...");

            Console.ReadLine();

            RobotRaconteurNode.s.Shutdown();

            return;
        }

        if (command == "nowutc")
        {
            Console.WriteLine(RobotRaconteurNode.s.NowUTC);

            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "testlogging")
        {
            var r = new RRLogRecord();
            var node = RobotRaconteurNode.s;
            var nodeid = node.NodeID;
            r.Node = node;
            r.Time = DateTime.UtcNow;
            r.Level = LogLevel.LogLevel_Warning;
            r.Message = "This is a test warning";
            RobotRaconteurNode.s.LogRecord(r);

            RobotRaconteurNode.s.Shutdown();
            return;
        }

        if (command == "testloghandler")
        {
            var user_log_handler = new UserLogRecordHandler(x => Console.WriteLine("csharp handler: " + x.ToString()));
            RobotRaconteurNode.s.SetLogRecordHandler(user_log_handler);
            RobotRaconteurNode.s.SetLogLevel(LogLevel.LogLevel_Debug);

            TcpTransport t = new TcpTransport();
            t.StartServer(2323);

            RobotRaconteurNode.s.RegisterTransport(t);

            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService1.com__robotraconteur__testing__TestService1Factory());
            RobotRaconteurNode.s.RegisterServiceType(
                new com.robotraconteur.testing.TestService2.com__robotraconteur__testing__TestService2Factory());

            RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
            sup.RegisterServices(t);
            ServiceTestClient c = new ServiceTestClient();
            c.RunFullTest("tcp://localhost:2323/{0}/RobotRaconteurTestService",
                          "tcp://localhost:2323/{0}/RobotRaconteurTestService_auth");

            RobotRaconteurNode.s.Shutdown();
            Console.WriteLine("Test completed");

            return;
        }

        if (command == "server2")
        {

            ServerNodeSetup node_setup = new ServerNodeSetup("testprog", 22222, args);
            using (node_setup)
            {
                var t = node_setup.TcpTransport;

                RobotRaconteurTestServiceSupport sup = new RobotRaconteurTestServiceSupport();
                sup.RegisterServices(t);

                RobotRaconteurTestServiceSupport2 sup2 = new RobotRaconteurTestServiceSupport2();
                sup2.RegisterServices(t);

                RobotRaconteurTestServiceSupport3 sup3 = new RobotRaconteurTestServiceSupport3();
                sup3.RegisterServices();

                Console.WriteLine("Server started, press enter to quit");
                Console.ReadLine();
                RobotRaconteurNode.s.Shutdown();
                Console.WriteLine("Test complete, no error detected");
                return;
            }
        }

        if (command == "lfsrprint")
        {
            LFSRSeqGen_Print.PrintLFSR();
            RobotRaconteurNode.s.Shutdown();
            return;
        }

        throw new Exception("Unknown command");
    }

    static void print_ServiceInfo2(ServiceInfo2 s)
    {
        Console.WriteLine("Name: " + s.Name);
        Console.WriteLine("RootObjectType: " + s.RootObjectType);
        Console.WriteLine("RootObjectImplements: " + String.Join(", ", s.RootObjectImplements));
        Console.WriteLine("ConnectionURL: " + String.Join(", ", s.ConnectionURL));
        Console.WriteLine("Attributes: " + s.Attributes);
        Console.WriteLine("NodeID: " + s.NodeID.ToString());
        Console.WriteLine("NodeName: " + s.NodeName);
        Console.WriteLine("");
    }

    static void print_NodeInfo2(NodeInfo2 n)
    {
        Console.WriteLine("NodeID: " + n.NodeID.ToString());
        Console.WriteLine("NodeName: " + n.NodeName);
        Console.WriteLine("ConnectionURL: " + String.Join(", ", n.ConnectionURL));
        Console.WriteLine("");
    }

    static bool servicetest_keepgoing = false;
    static ulong servicetest_count = 0;

    static object servicetest_lock = new object();

    static void servicetest7(Pipe<double>.PipeEndpoint p)
    {
        lock (servicetest_lock)
        {
            while (p.Available > 0)
            {

                p.ReceivePacket();
            }
        }
    }

    static void servicetest6(uint pnum, Exception e)
    {}

    static async void servicetest5(Pipe<double>.PipeEndpoint p, Wire<double>.WireConnection w, TimerEvent ev)
    {
        if (ev.stopped)
            return;

        await p.AsyncSendPacket((double)servicetest_count);
        for (double i = 0; i < 100; i++)
        {
            double d = ((double)servicetest_count) * 100 + i;
            w.OutValue = d;
        }
        servicetest_count++;
    }

    /*static void servicetest4(string url1)
    {

        RobotRaconteurNode.s.AsyncConnectService(url1, null, null, null, null, delegate(object o, Exception exp1) {
    servicetest3(url1, o, exp1); });
    }

    static void servicetest3(string url1, object obj, Exception exp)
    {
        if (exp != null)
        {
            Console.WriteLine("Got exception");
            if (servicetest_keepgoing) Environment.Exit(1);
        }

        RobotRaconteurNode.s.AsyncDisconnectService(obj, delegate() { servicetest4(url1); });

    }*/

    static async Task servicetest2(async_testroot o, Task<double> t1)
    {
        /*if (t1 != null)
        {
            Console.WriteLine("Got exception");

        }*/

        while (true)
        {
            await o.async_func3(1, 2);
            if (servicetest_keepgoing)
            {
                Environment.Exit(1);
                return;
            }
        }
    }

    /*static void servicetest1(object obj, Exception exp)
    {
        if (exp != null)
        {
            Console.WriteLine("Got exception");
            if (servicetest_keepgoing) Environment.Exit(1);
        }

        async_testroot o = (async_testroot)obj;
        o.async_func3(1, 2, delegate(double d, Exception exp1) { servicetest2(o, d, exp1); });


    }*/
}
}
