import socket
import struct
import uuid

import rr_wire as w
from surface_util import start_tcp_server

# ASIOStreamBaseTransport::ProcessStreamOpRequest applied the capabilities of a CreateConnection request before the
# node check, so a request rejected with NodeNotFound still switched the connection to message version 4, and it
# processed CreateConnection again on an established connection. Capabilities must only take effect for an accepted
# request, and a second CreateConnection must be refused.

_robdef = """
service experimental.surface_create_connection_state

object obj
    property int32 x
end
"""

_peer = str(uuid.uuid4())

DataTypes_uint32_t = 8
MessageErrorType_ProtocolError = 2
_CAP_MESSAGE2 = 0x02000000 | 0x1
_CAP_MESSAGE4 = 0x04000000 | 0x1


class _obj_impl(object):
    def __init__(self):
        self.x = 1


def _caps_element(caps):
    body = w._s16("capabilities") + struct.pack("<H", DataTypes_uint32_t) + w._s16("") + w._s16("") + \
        struct.pack("<I", len(caps)) + struct.pack("<%dI" % len(caps), *caps)
    return struct.pack("<I", 4 + len(body)) + body


def _create_connection(s, receiver_name="", caps=None):
    elements = () if caps is None else (_caps_element(caps),)
    s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection", elements=elements)], sender=_peer,
                        receiver_name=receiver_name))
    ret = w.recv_message(s)
    e = ret["entries"][0]
    assert e["type"] == w.MessageEntryType_StreamOpRet
    return e


def _object_type_name(s):
    s.sendall(w.message([w.entry(w.MessageEntryType_ObjectTypeName, "", service_path="svc", request_id=1)],
                        sender=_peer))
    # recv_message only decodes message version 2
    ret = w.recv_message(s)
    e = ret["entries"][0]
    assert e["type"] == w.MessageEntryType_ObjectTypeNameRet
    return e


def test_rejected_create_connection_does_not_apply_capabilities():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_create_connection_state.obj",
                                          node_name="create_connection_state")
    try:
        s = socket.create_connection(("127.0.0.1", port), timeout=10)
        try:
            e = _create_connection(s, receiver_name="not_this_node", caps=[_CAP_MESSAGE2, _CAP_MESSAGE4])
            assert e["error"] == w.MessageErrorType_NodeNotFound, e
            e = _create_connection(s)
            assert e["error"] == 0, e
            e = _object_type_name(s)
            assert e["error"] == 0, e
        finally:
            s.close()
    finally:
        server.Shutdown()


def test_second_create_connection_is_refused():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(),
                                          "experimental.surface_create_connection_state.obj")
    try:
        s = socket.create_connection(("127.0.0.1", port), timeout=10)
        try:
            e = _create_connection(s)
            assert e["error"] == 0, e
            e = _create_connection(s, caps=[_CAP_MESSAGE2, _CAP_MESSAGE4])
            assert e["error"] == MessageErrorType_ProtocolError, e
            # The connection keeps working with what was negotiated first (message version 2)
            e = _object_type_name(s)
            assert e["error"] == 0, e
        finally:
            s.close()
    finally:
        server.Shutdown()
