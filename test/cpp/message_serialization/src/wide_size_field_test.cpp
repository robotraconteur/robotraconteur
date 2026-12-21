#include <RobotRaconteur.h>
#include <RobotRaconteur/IOUtils.h>
#include <RobotRaconteur/AsyncMessageIO.h>
#include <gtest/gtest.h>
#include <string>
#include <vector>

using namespace RobotRaconteur;

// Message 4 size fields (HeaderSize, EntrySize, ElementSize) are uint_x values that count their own bytes. Writers
// may encode them wider than the minimum, for example to reserve space for the size and fill it in after the
// contents are written. Readers must use the number of bytes actually read, not the minimum width of the value.

// Append a uint_x of value v using exactly width bytes (1, 3 or 5)
static void AppendUintX(std::vector<uint8_t>& buf, uint32_t v, size_t width)
{
    switch (width)
    {
    case 1:
        buf.push_back(static_cast<uint8_t>(v));
        break;
    case 3:
        buf.push_back(253);
        buf.push_back(static_cast<uint8_t>(v));
        buf.push_back(static_cast<uint8_t>(v >> 8));
        break;
    case 5:
        buf.push_back(254);
        for (int i = 0; i < 4; i++)
        {
            buf.push_back(static_cast<uint8_t>(v >> (8 * i)));
        }
        break;
    default:
        ADD_FAILURE() << "Invalid uint_x width " << width;
    }
}

static void AppendUint16(std::vector<uint8_t>& buf, uint16_t v)
{
    buf.push_back(static_cast<uint8_t>(v));
    buf.push_back(static_cast<uint8_t>(v >> 8));
}

static void AppendUint32(std::vector<uint8_t>& buf, uint32_t v)
{
    for (int i = 0; i < 4; i++)
    {
        buf.push_back(static_cast<uint8_t>(v >> (8 * i)));
    }
}

static void AppendString(std::vector<uint8_t>& buf, const std::string& s)
{
    AppendUintX(buf, static_cast<uint32_t>(s.size()), 1);
    buf.insert(buf.end(), s.begin(), s.end());
}

struct SizeWidths
{
    size_t header;
    size_t entry;
    size_t element;
};

// Size field values to write; 0 means the correct size for the content
struct SizeOverrides
{
    uint32_t header;
    uint32_t entry;
    uint32_t element;
    SizeOverrides() : header(0), entry(0), element(0) {}
};

// FunctionCallReq "f" with one int32 element "a" = 42, with each size field written at the given width
static std::vector<uint8_t> BuildMessage(const SizeWidths& widths, const SizeOverrides& overrides = SizeOverrides())
{
    std::vector<uint8_t> element_body;
    element_body.push_back(MessageElementFlags_ELEMENT_NAME_STR);
    AppendString(element_body, "a");
    AppendUint16(element_body, DataTypes_int32_t);
    AppendUintX(element_body, 1, 1);
    AppendUint32(element_body, 42);

    std::vector<uint8_t> element;
    uint32_t element_size = static_cast<uint32_t>(widths.element + element_body.size());
    AppendUintX(element, overrides.element ? overrides.element : element_size, widths.element);
    element.insert(element.end(), element_body.begin(), element_body.end());

    std::vector<uint8_t> entry_body;
    entry_body.push_back(MessageEntryFlags_MEMBER_NAME_STR);
    AppendUint16(entry_body, MessageEntryType_FunctionCallReq);
    AppendString(entry_body, "f");
    AppendUintX(entry_body, 1, 1);
    entry_body.insert(entry_body.end(), element.begin(), element.end());

    std::vector<uint8_t> entry;
    uint32_t entry_size = static_cast<uint32_t>(widths.entry + entry_body.size());
    AppendUintX(entry, overrides.entry ? overrides.entry : entry_size, widths.entry);
    entry.insert(entry.end(), entry_body.begin(), entry_body.end());

    // Magic, MessageSize, MessageVersion, HeaderSize, MessageFlags (no optional header fields, one entry)
    uint32_t header_size = static_cast<uint32_t>(4 + 4 + 2 + widths.header + 1);
    uint32_t message_size = static_cast<uint32_t>(header_size + entry.size());

    std::vector<uint8_t> buf;
    buf.push_back('R');
    buf.push_back('R');
    buf.push_back('A');
    buf.push_back('C');
    AppendUint32(buf, message_size);
    AppendUint16(buf, 4);
    AppendUintX(buf, overrides.header ? overrides.header : header_size, widths.header);
    buf.push_back(0);
    buf.insert(buf.end(), entry.begin(), entry.end());
    return buf;
}

static RR_INTRUSIVE_PTR<Message> SyncRead(std::vector<uint8_t>& buf)
{
    ArrayBinaryReader r(&buf[0], 0, buf.size());
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->Read4(r);
    EXPECT_EQ(r.Position(), buf.size());
    return m;
}

static RR_INTRUSIVE_PTR<Message> AsyncRead(std::vector<uint8_t>& buf)
{
    RR_SHARED_PTR<AsyncMessageReader> r = AsyncMessageReader::CreateInstance();
    r->Reset();
    const_buffers b;
    b.push_back(boost::asio::buffer(&buf[0], buf.size()));
    mutable_buffers continue_bufs;
    size_t used = 0;
    r->Read4(b, used, 0, continue_bufs);
    EXPECT_EQ(used, buf.size());
    if (!r->MessageReady())
    {
        ADD_FAILURE() << "Async reader did not finish the message";
        return RR_INTRUSIVE_PTR<Message>();
    }
    return r->GetNextMessage();
}

static void CheckMessage(const RR_INTRUSIVE_PTR<Message>& m, const std::vector<uint8_t>& buf)
{
    ASSERT_TRUE(m);
    ASSERT_TRUE(m->header);
    EXPECT_EQ(m->header->MessageSize, buf.size());
    ASSERT_EQ(m->entries.size(), 1u);
    RR_INTRUSIVE_PTR<MessageEntry> e = m->entries.at(0);
    EXPECT_EQ(e->EntryType, MessageEntryType_FunctionCallReq);
    EXPECT_EQ(e->MemberName.str(), "f");
    ASSERT_EQ(e->elements.size(), 1u);
    RR_INTRUSIVE_PTR<MessageElement> el = e->elements.at(0);
    EXPECT_EQ(el->ElementName.str(), "a");
    EXPECT_EQ(el->ElementType, DataTypes_int32_t);
    EXPECT_EQ(RRArrayToScalar(el->CastData<RRArray<int32_t> >()), 42);
}

static const size_t kWidths[] = {1, 3, 5};

TEST(MessageWideSizeField, SyncRead4)
{
    for (size_t h = 0; h < 3; h++)
        for (size_t en = 0; en < 3; en++)
            for (size_t el = 0; el < 3; el++)
            {
                SizeWidths w = {kWidths[h], kWidths[en], kWidths[el]};
                SCOPED_TRACE(testing::Message()
                             << "header " << w.header << " entry " << w.entry << " element " << w.element);
                std::vector<uint8_t> buf = BuildMessage(w);
                RR_INTRUSIVE_PTR<Message> m;
                ASSERT_NO_THROW(m = SyncRead(buf));
                CheckMessage(m, buf);
            }
}

TEST(MessageWideSizeField, AsyncRead4)
{
    for (size_t h = 0; h < 3; h++)
        for (size_t en = 0; en < 3; en++)
            for (size_t el = 0; el < 3; el++)
            {
                SizeWidths w = {kWidths[h], kWidths[en], kWidths[el]};
                SCOPED_TRACE(testing::Message()
                             << "header " << w.header << " entry " << w.entry << " element " << w.element);
                std::vector<uint8_t> buf = BuildMessage(w);
                RR_INTRUSIVE_PTR<Message> m;
                ASSERT_NO_THROW(m = AsyncRead(buf));
                CheckMessage(m, buf);
            }
}

// A size smaller than the bytes already read for it must be rejected, not wrap around
TEST(MessageWideSizeField, SizeSmallerThanOwnField)
{
    SizeWidths w = {5, 5, 5};

    SizeOverrides header;
    header.header = 12;
    std::vector<uint8_t> h = BuildMessage(w, header);
    EXPECT_ANY_THROW(SyncRead(h));
    EXPECT_ANY_THROW(AsyncRead(h));

    SizeOverrides entry;
    entry.entry = 3;
    std::vector<uint8_t> en = BuildMessage(w, entry);
    EXPECT_ANY_THROW(SyncRead(en));
    EXPECT_ANY_THROW(AsyncRead(en));

    SizeOverrides element;
    element.element = 3;
    std::vector<uint8_t> el = BuildMessage(w, element);
    EXPECT_ANY_THROW(SyncRead(el));
    EXPECT_ANY_THROW(AsyncRead(el));
}
