// Regression test: when the service released an object while one of its async member handlers was
// pending, completing the handler sent no reply, so the client waited for its request timeout (or forever).

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
typedef boost::function<void(int32_t, const RR_SHARED_PTR<RobotRaconteurException>&)> f1_handler_t;
typedef boost::function<void(double, const RR_SHARED_PTR<RobotRaconteurException>&)> get_handler_t;
typedef boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> set_handler_t;

// obj5 whose f1 is asynchronous and keeps its handler until the test completes it
class released_skel_obj5 : public obj5_impl, public virtual async_obj5
{
  public:
    boost::mutex m;
    boost::condition_variable c;
    f1_handler_t pending;

    RR_OVIRTUAL void async_f1(f1_handler_t rr_handler, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(rr_timeout);
        boost::mutex::scoped_lock lock(m);
        pending = rr_handler;
        c.notify_all();
    }

    bool wait_pending()
    {
        boost::mutex::scoped_lock lock(m);
        boost::posix_time::ptime deadline =
            boost::posix_time::microsec_clock::universal_time() + boost::posix_time::seconds(10);
        while (!pending)
        {
            if (!c.timed_wait(lock, deadline))
                return static_cast<bool>(pending);
        }
        return true;
    }

    // Not used by the test
    RR_OVIRTUAL void async_f2(f1_handler_t rr_handler, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(rr_timeout);
        rr_handler(0, RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_get_p1(get_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(rr_timeout);
        h(0.0, RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_set_p1(double value, set_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(value);
        RR_UNUSED(rr_timeout);
        h(RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_get_p2(get_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(rr_timeout);
        h(0.0, RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_set_p2(double value, set_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(value);
        RR_UNUSED(rr_timeout);
        h(RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_get_p3(get_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(rr_timeout);
        h(0.0, RR_SHARED_PTR<RobotRaconteurException>());
    }
    RR_OVIRTUAL void async_set_p3(double value, set_handler_t h, int32_t rr_timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE
    {
        RR_UNUSED(value);
        RR_UNUSED(rr_timeout);
        h(RR_SHARED_PTR<RobotRaconteurException>());
    }
};

class released_skel_root : public testroot3_impl
{
  public:
    RR_SHARED_PTR<released_skel_obj5> o5;
    released_skel_root() : o5(RR_MAKE_SHARED<released_skel_obj5>()) {}
    RR_OVIRTUAL RR_SHARED_PTR<obj5> get_nolock_test() RR_OVERRIDE { return o5; }
};

struct call_result
{
    boost::mutex m;
    boost::condition_variable c;
    bool done;
    RR_SHARED_PTR<RobotRaconteurException> err;
    call_result() : done(false) {}
    void handler(int32_t ret, const RR_SHARED_PTR<RobotRaconteurException>& e)
    {
        RR_UNUSED(ret);
        boost::mutex::scoped_lock lock(m);
        err = e;
        done = true;
        c.notify_all();
    }
    bool wait(int ms)
    {
        boost::mutex::scoped_lock lock(m);
        boost::posix_time::ptime deadline =
            boost::posix_time::microsec_clock::universal_time() + boost::posix_time::milliseconds(ms);
        while (!done)
        {
            if (!c.timed_wait(lock, deadline))
                return done;
        }
        return true;
    }
};

RR_SHARED_PTR<RobotRaconteurNode> released_skel_make_node(const std::string& name)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    if (!name.empty())
        node->SetNodeName(name);
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, types)
    {
        node->RegisterServiceType(f);
    }
    RR_SHARED_PTR<IntraTransport> t = RR_MAKE_SHARED<IntraTransport>(node);
    node->RegisterTransport(t);
    t->StartServer();
    return node;
}
} // namespace

TEST(RobotRaconteurService, ReleasedSkelAsyncCallReply)
{
    const std::string server_nodename = "released_skel_async_reply_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = released_skel_make_node(server_nodename);
    RR_SHARED_PTR<released_skel_root> root = RR_MAKE_SHARED<released_skel_root>();
    RR_SHARED_PTR<ServerContext> ctx =
        server_node->RegisterService("released_skel", "com.robotraconteur.testing.TestService3", root);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = released_skel_make_node("");
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(
        client_node->ConnectService("rr+intra:///?nodename=" + server_nodename + "&service=released_skel"));
    RR_SHARED_PTR<async_obj5> o5 = rr_cast<async_obj5>(c->get_nolock_test());

    call_result r;
    o5->async_f1(boost::bind(&call_result::handler, &r, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)), 10000);
    ASSERT_TRUE(root->o5->wait_pending());

    // Release the object, then complete the pending call
    ctx->ReleaseServicePath("released_skel.nolock_test");
    f1_handler_t h;
    {
        boost::mutex::scoped_lock lock(root->o5->m);
        h.swap(root->o5->pending);
    }
    h(5, RR_SHARED_PTR<RobotRaconteurException>());

    // The reply must arrive well before the 10 s request timeout. It is normally an ObjectNotFound error; if another
    // thread still held the skel when the handler completed, the normal reply is sent instead
    ASSERT_TRUE(r.wait(5000)) << "no reply for a call completed after its object was released";
    if (r.err)
    {
        EXPECT_NE(r.err->ErrorCode, MessageErrorType_RequestTimeout) << r.err->what();
    }

    client_node->Shutdown();
    server_node->Shutdown();
}
