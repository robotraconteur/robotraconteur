"""Minimal Robot Raconteur Message Format Version 2 encoder and decoder for scripted test peers.

Layout follows Message.cpp (MessageHeader/MessageEntry/MessageElement Write and Read). Integers are little-endian,
NodeIDs are the 16 UUID bytes in big-endian (RFC 4122) order.
"""

import struct
import uuid

# RobotRaconteurConstants.h
DataTypes_void_t = 0
DataTypes_int32_t = 7
DataTypes_string_t = 11

MessageEntryType_StreamOp = 1
MessageEntryType_StreamOpRet = 2
MessageEntryType_ObjectTypeName = 103
MessageEntryType_ObjectTypeNameRet = 104

MessageErrorType_None = 0
MessageErrorType_NodeNotFound = 7

ANY_NODE = "00000000-0000-0000-0000-000000000000"


def _s16(s):
    b = s.encode("utf-8")
    return struct.pack("<H", len(b)) + b


def element(name, value, type_name=""):
    """A MessageElement holding a string, a list of int32, or None (void)."""
    if value is None:
        etype, count, data = DataTypes_void_t, 0, b""
    elif isinstance(value, str):
        data = value.encode("utf-8")
        etype, count = DataTypes_string_t, len(data)
    else:
        etype, count = DataTypes_int32_t, len(value)
        data = struct.pack("<%di" % count, *value)
    body = _s16(name) + struct.pack("<H", etype) + _s16(type_name) + _s16("") + struct.pack("<I", count) + data
    return struct.pack("<I", 4 + len(body)) + body


def entry(entry_type, member_name, service_path="", request_id=0, error=0, elements=()):
    els = b"".join(elements)
    body = struct.pack("<HH", entry_type, 0) + _s16(service_path) + _s16(member_name) + \
        struct.pack("<IH", request_id, error) + _s16("") + struct.pack("<H", len(elements)) + els
    return struct.pack("<I", 4 + len(body)) + body


def message(entries, sender=ANY_NODE, receiver=ANY_NODE, sender_ep=0, receiver_ep=0, sender_name="",
            receiver_name="", message_id=0, message_res_id=0):
    rest = uuid.UUID(sender).bytes + uuid.UUID(receiver).bytes + struct.pack("<II", sender_ep, receiver_ep) + \
        _s16(sender_name) + _s16(receiver_name) + _s16("") + \
        struct.pack("<HHH", len(entries), message_id, message_res_id)
    header_size = 4 + 4 + 2 + 2 + len(rest)
    body = b"".join(entries)
    size = header_size + len(body)
    return b"RRAC" + struct.pack("<IHH", size, 2, header_size) + rest + body


def _recv_exact(sock, n):
    b = b""
    while len(b) < n:
        d = sock.recv(n - len(b))
        if not d:
            raise EOFError("connection closed")
        b += d
    return b


class Reader(object):
    def __init__(self, b):
        self.b = b
        self.p = 0

    def take(self, n):
        v = self.b[self.p:self.p + n]
        if len(v) != n:
            raise ValueError("truncated")
        self.p += n
        return v

    def num(self, fmt):
        return struct.unpack("<" + fmt, self.take(struct.calcsize("<" + fmt)))[0]

    def s16(self):
        return self.take(self.num("H")).decode("utf-8", errors="replace")


def recv_message(sock):
    """Read one Message2 from a socket; returns a dict with the header fields and a list of entries."""
    head = _recv_exact(sock, 8)
    if head[:4] != b"RRAC":
        raise ValueError("bad magic %r" % head[:4])
    size = struct.unpack("<I", head[4:8])[0]
    r = Reader(head + _recv_exact(sock, size - 8))
    r.take(8)
    version = r.num("H")
    if version != 2:
        raise ValueError("unexpected message version %d" % version)
    r.num("H")
    m = {"sender": str(uuid.UUID(bytes=r.take(16))), "receiver": str(uuid.UUID(bytes=r.take(16))),
         "sender_ep": r.num("I"), "receiver_ep": r.num("I"), "sender_name": r.s16(), "receiver_name": r.s16(),
         "metadata": r.s16()}
    count = r.num("H")
    r.num("H")
    r.num("H")
    m["entries"] = []
    for _ in range(count):
        start = r.p
        entry_size = r.num("I")
        e = {"type": r.num("H")}
        r.num("H")
        e["service_path"] = r.s16()
        e["member_name"] = r.s16()
        e["request_id"] = r.num("I")
        e["error"] = r.num("H")
        r.s16()
        element_count = r.num("H")
        e["elements"] = {}
        for _ in range(element_count):
            el_start = r.p
            el_size = r.num("I")
            name = r.s16()
            etype = r.num("H")
            r.s16()
            r.s16()
            data_count = r.num("I")
            data = r.take(el_start + el_size - r.p)
            if etype == DataTypes_string_t:
                e["elements"][name] = data[:data_count].decode("utf-8", errors="replace")
            else:
                e["elements"][name] = data
        r.p = start + entry_size
        m["entries"].append(e)
    return m
