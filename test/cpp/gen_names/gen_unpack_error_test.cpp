// A reply that the asynchronous stub cannot unpack must complete the handler once, with the error. The generated
// rrend_ functions reported the unpack error and then also called the handler with a default value.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "experimental__gen_test_cpp_unpack_error.h"
#include "experimental__gen_test_cpp_unpack_error_stubskel.h"

using namespace RobotRaconteur;
using namespace experimental::gen_test_cpp_unpack_error;

namespace
{
class testobj_impl : public testobj_default_impl
{
};

// Replies to every property get and function call with a string where the client expects a number
class bad_reply_testobj_skel : public testobj_skel
{
  public:
    RR_OVIRTUAL RR_INTRUSIVE_PTR<MessageEntry> CallGetProperty(const RR_INTRUSIVE_PTR<MessageEntry>& m) RR_OVERRIDE
    {
        RR_INTRUSIVE_PTR<MessageEntry> mr = CreateMessageEntry(MessageEntryType_PropertyGetRes, m->MemberName);
        mr->AddElement("value", stringToRRArray("not a number"));
        return mr;
    }

    RR_OVIRTUAL RR_INTRUSIVE_PTR<MessageEntry> CallFunction(const RR_INTRUSIVE_PTR<MessageEntry>& m) RR_OVERRIDE
    {
        RR_INTRUSIVE_PTR<MessageEntry> mr = CreateMessageEntry(MessageEntryType_FunctionCallRes, m->MemberName);
        mr->AddElement(std::string(m->MemberName == "g" ? "index" : "return"), stringToRRArray("not a number"));
        return mr;
    }
};

class bad_reply_factory : public experimental__gen_test_cpp_unpack_errorFactory
{
  public:
    RR_OVIRTUAL RR_SHARED_PTR<ServiceSkel> CreateSkel(boost::string_ref objecttype, boost::string_ref path,
                                                      const RR_SHARED_PTR<RRObject>& obj,
                                                      const RR_SHARED_PTR<ServerContext>& context) RR_OVERRIDE
    {
        if (objecttype == "experimental.gen_test_cpp_unpack_error.testobj")
        {
            RR_SHARED_PTR<bad_reply_testobj_skel> o = RR_MAKE_SHARED<bad_reply_testobj_skel>();
            o->Init(path, obj, context);
            return o;
        }
        return experimental__gen_test_cpp_unpack_errorFactory::CreateSkel(objecttype, path, obj, context);
    }
};

struct handler_count
{
    boost::mutex lock;
    boost::condition_variable cv;
    int count;
    int error_count;

    handler_count() : count(0), error_count(0) {}

    void add(const RR_SHARED_PTR<RobotRaconteurException>& e)
    {
        boost::mutex::scoped_lock l(lock);
        count++;
        if (e)
            error_count++;
        cv.notify_all();
    }

    void value_handler(double v, const RR_SHARED_PTR<RobotRaconteurException>& e)
    {
        RR_UNUSED(v);
        add(e);
    }

    void generator_handler(const RR_SHARED_PTR<Generator<double, void> >& g,
                           const RR_SHARED_PTR<RobotRaconteurException>& e)
    {
        RR_UNUSED(g);
        add(e);
    }

    // Wait for the first call, then give a second call time to arrive
    void wait()
    {
        boost::mutex::scoped_lock l(lock);
        boost::posix_time::ptime end =
            boost::posix_time::microsec_clock::universal_time() + boost::posix_time::seconds(10);
        while (count == 0)
        {
            if (!cv.timed_wait(l, end))
                return;
        }
        l.unlock();
        boost::this_thread::sleep(boost::posix_time::milliseconds(500));
    }
};
} // namespace

TEST(RobotRaconteurGen, CppAsyncUnpackErrorCompletesOnce)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    node->SetNodeName("gen_test_cpp_unpack_error");
    RR_SHARED_PTR<IntraTransport> t = RR_MAKE_SHARED<IntraTransport>(node);
    t->StartServer();
    node->RegisterTransport(t);
    node->RegisterServiceType(RR_MAKE_SHARED<bad_reply_factory>());

    RR_SHARED_PTR<testobj_impl> obj = RR_MAKE_SHARED<testobj_impl>();
    node->RegisterService("test_service", "experimental.gen_test_cpp_unpack_error", obj);

    RR_SHARED_PTR<async_testobj> c = rr_cast<async_testobj>(
        node->ConnectService("rr+intra:///?nodename=gen_test_cpp_unpack_error&service=test_service"));

    handler_count r1;
    c->async_get_p(
        boost::bind(&handler_count::value_handler, &r1, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
    r1.wait();
    EXPECT_EQ(r1.count, 1);
    EXPECT_EQ(r1.error_count, 1);

    handler_count r2;
    c->async_f(boost::bind(&handler_count::value_handler, &r2, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
    r2.wait();
    EXPECT_EQ(r2.count, 1);
    EXPECT_EQ(r2.error_count, 1);

    handler_count r3;
    c->async_g(
        boost::bind(&handler_count::generator_handler, &r3, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
    r3.wait();
    EXPECT_EQ(r3.count, 1);
    EXPECT_EQ(r3.error_count, 1);

    node->DisconnectService(rr_cast<RRObject>(c));
    node->Shutdown();
}
