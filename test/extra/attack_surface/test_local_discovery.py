import os
import subprocess
import sys
import tempfile
import textwrap

# LocalTransport node discovery reads the "by-nodeid" and "by-nodename" info files of other processes. It must skip
# entries that are not regular files, malformed, inconsistent with their file name, or left by a dead process, and
# still find the live node. Runs in a subprocess with the run directories pointed at a temporary directory, so the
# result does not depend on the user (root uses the system run directory, other users the user run directory).

_script = textwrap.dedent("""
    import RobotRaconteur as RR
    import os
    import sys
    import uuid

    robdef = "service experimental.surface_local\\n\\nobject obj\\n    property int32 p\\nend\\n"

    class O(object):
        def __init__(self):
            self.p = 7

    base = sys.argv[1]
    server = RR.RobotRaconteurNode()
    server.Init()
    client = RR.RobotRaconteurNode()
    client.Init()
    try:
        st = RR.LocalTransport(server)
        st.StartServerAsNodeName("surface_local_srv")
        server.RegisterTransport(st)
        server.RegisterServiceType(robdef)
        server.RegisterService("local", "experimental.surface_local.obj", O())
        server_id = str(server.NodeID).strip("{}")

        by_id = by_name = None
        for root, dirs, files in os.walk(base):
            if root.endswith("by-nodeid") and server_id + ".info" in files:
                by_id = root
                by_name = os.path.join(os.path.dirname(root), "by-nodename")
        assert by_id is not None, "server info file not found"

        def read_shared(path):
            # The node keeps its info file open; on Windows it must be opened with FILE_SHARE_DELETE as well, as
            # LocalTransport's own reader does, or the open fails with a sharing violation
            if os.name != "nt":
                with open(path) as f:
                    return f.read()
            import ctypes
            from ctypes import wintypes
            k32 = ctypes.WinDLL("kernel32", use_last_error=True)
            k32.CreateFileW.restype = wintypes.HANDLE
            k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.LPVOID,
                                        wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
            k32.ReadFile.argtypes = [wintypes.HANDLE, wintypes.LPVOID, wintypes.DWORD,
                                     ctypes.POINTER(wintypes.DWORD), wintypes.LPVOID]
            k32.CloseHandle.argtypes = [wintypes.HANDLE]
            h = k32.CreateFileW(path, 0x80000000, 0x7, None, 3, 0x80, None)  # GENERIC_READ, share all, OPEN_EXISTING
            if h == wintypes.HANDLE(-1).value:
                raise ctypes.WinError(ctypes.get_last_error())
            try:
                data = b""
                buf = ctypes.create_string_buffer(65536)
                n = wintypes.DWORD(0)
                while k32.ReadFile(h, buf, len(buf), ctypes.byref(n), None) and n.value > 0:
                    data += buf.raw[:n.value]
            finally:
                k32.CloseHandle(h)
            return data.decode("utf-8").replace("\\r\\n", "\\n")

        live = read_shared(os.path.join(by_id, server_id + ".info"))

        def write(d, name, text, pid=None):
            with open(os.path.join(d, name + ".info"), "w") as f:
                f.write(text)
            if pid is not None:
                with open(os.path.join(d, name + ".pid"), "w") as f:
                    f.write(str(pid))

        dead_pid = 2 ** 22 + 12345
        ids = [str(uuid.uuid4()) for _ in range(5)]
        # Not a regular file
        os.mkdir(os.path.join(by_id, ids[0] + ".info"))
        os.mkdir(os.path.join(by_name, "dirnode.info"))
        # Malformed contents
        write(by_id, ids[1], "garbage without separators\\n\\x00\\xff", pid=os.getpid())
        write(by_name, "malformed", ":\\n::\\nnodeid\\n", pid=os.getpid())
        # Contents for another NodeID or node name than the file name
        write(by_id, ids[2], live, pid=os.getpid())
        write(by_name, "othername", live, pid=os.getpid())
        # A node whose process is gone
        stale = live.replace(server_id, ids[3]).replace("surface_local_srv", "stale_node")
        stale = "\\n".join("pid: %d" % dead_pid if l.startswith("pid:") else l for l in stale.split("\\n"))
        write(by_id, ids[3], stale, pid=dead_pid)
        write(by_name, "stale_node", stale, pid=dead_pid)
        # Info file without a pid file
        write(by_id, ids[4], live.replace(server_id, ids[4]).replace("surface_local_srv", "missing_pid_node"))
        # Unrelated files
        write(by_id, "not-a-uuid", live, pid=os.getpid())
        with open(os.path.join(by_id, "README"), "w") as f:
            f.write("x")

        ct = RR.LocalTransport(client)
        client.RegisterTransport(ct)

        found = client.FindNodeByName("surface_local_srv", ["rr+local"])
        assert len(found) == 1, found
        assert str(found[0].NodeID).strip("{}") == server_id
        found = client.FindNodeByID(RR.NodeID(server_id), ["rr+local"])
        assert len(found) == 1, found

        def ids_of(r):
            return [str(x.NodeID).strip("{}") for x in r]

        # Entries that are not regular files or cannot be parsed are skipped
        assert ids_of(client.FindNodeByName("dirnode", ["rr+local"])) == []
        assert ids_of(client.FindNodeByName("malformed", ["rr+local"])) == []
        assert ids_of(client.FindNodeByID(RR.NodeID(ids[0]), ["rr+local"])) == []
        assert ids_of(client.FindNodeByID(RR.NodeID(ids[1]), ["rr+local"])) == []
        # An entry whose contents describe another node never yields a NodeID other than the one it contains
        assert set(ids_of(client.FindNodeByName("othername", ["rr+local"]))) <= set([server_id])
        assert ids_of(client.FindNodeByID(RR.NodeID(ids[2]), ["rr+local"])) == []

        # Discovery does not check that the process is alive, so stale entries may be listed; connecting to them
        # must fail cleanly
        for name in ("stale_node", "missing_pid_node"):
            try:
                client.ConnectService("rr+local:///?nodename=%s&service=local" % name)
            except RR.RobotRaconteurException:
                pass
            else:
                raise AssertionError("connected to " + name)

        client.UpdateDetectedNodes(["rr+local"])
        detected = [str(n).strip("{}") for n in client.GetDetectedNodes()]
        assert server_id in detected, detected
        for i in ids[0:3]:
            assert i not in detected, (i, detected)

        # The live node is still reachable by name and by NodeID
        c = client.ConnectService("rr+local:///?nodename=surface_local_srv&service=local")
        assert c.p == 7
        c2 = client.ConnectService("rr+local:///?nodeid=%s&service=local" % server_id)
        assert c2.p == 7
        print("RESULT ok")
    finally:
        client.Shutdown()
        server.Shutdown()
""")


def test_local_discovery_skips_bad_entries():
    # Keep the path short: the socket path must fit in sun_path (104 bytes on macOS, where the default temporary
    # directory is long)
    base = "/tmp" if os.name != "nt" and os.path.isdir("/tmp") else None
    d = tempfile.mkdtemp(prefix="rr_local_", dir=base)
    env = dict(os.environ)
    env["ROBOTRACONTEUR_USER_RUN_DIR"] = os.path.join(d, "user")
    env["ROBOTRACONTEUR_SYSTEM_RUN_DIR"] = os.path.join(d, "sys")
    p = subprocess.run([sys.executable, "-c", _script, d], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       timeout=120)
    out = p.stdout.decode("utf-8", errors="replace")
    assert p.returncode == 0 and "RESULT ok" in out, out
