# pyright: reportIncompleteStub=false
# Type stubs for the SWIG generated RobotRaconteurPython module. Covers the documented API; the remaining SWIG
# classes and functions are internal and are typed as Any by the module __getattr__ at the end of this file.

import asyncio as _asyncio
import datetime as _datetime
import typing as _t

import numpy as _np
import numpy.typing as _npt
import typing_extensions as _te

from .RobotRaconteurPythonUtil import (
    NodeInfo2,
    PipeBroadcaster,
    ServiceInfo2,
    ServiceInfo2Subscription,
    ServiceSubscription,
    ServiceSubscriptionFilter,
    WireBroadcaster,
)

_ErrorHandler = _t.Callable[[_t.Optional[Exception]], None]


class _SwigNonDynamicMeta(type): ...


# Time


class TimeSpec(metaclass=_SwigNonDynamicMeta):
    seconds: int
    nanoseconds: int
    @_t.overload
    def __init__(self) -> None: ...
    @_t.overload
    def __init__(self, seconds: int, nanoseconds: int) -> None: ...
    def cleanup_nanosecs(self) -> None: ...
    def __eq__(self, other: object) -> bool: ...
    def __ne__(self, other: object) -> bool: ...
    def __lt__(self, other: TimeSpec) -> bool: ...
    def __le__(self, other: TimeSpec) -> bool: ...
    def __gt__(self, other: TimeSpec) -> bool: ...
    def __ge__(self, other: TimeSpec) -> bool: ...
    def __add__(self, other: TimeSpec) -> TimeSpec: ...
    def __sub__(self, other: TimeSpec) -> TimeSpec: ...


class Timer(metaclass=_SwigNonDynamicMeta):
    def Start(self) -> None: ...
    def Stop(self) -> None: ...
    def TryStop(self) -> None: ...
    def GetPeriod(self) -> float: ...
    def SetPeriod(self, period: float) -> None: ...
    def IsRunning(self) -> bool: ...


class TimerEvent:
    @property
    def stopped(self) -> bool: ...
    @property
    def last_expected(self) -> _datetime.datetime: ...
    @property
    def last_real(self) -> _datetime.datetime: ...
    @property
    def current_expected(self) -> _datetime.datetime: ...
    @property
    def current_real(self) -> _datetime.datetime: ...


class Rate(metaclass=_SwigNonDynamicMeta):
    def Sleep(self) -> None: ...


class AutoResetEvent(metaclass=_SwigNonDynamicMeta):
    def __init__(self) -> None: ...
    def Set(self) -> None: ...
    def Reset(self) -> None: ...
    def WaitOne(self, timeout: float = -1) -> bool: ...


# Node identity


class NodeID(metaclass=_SwigNonDynamicMeta):
    @_t.overload
    def __init__(self) -> None: ...
    @_t.overload
    def __init__(self, id: str | NodeID | _npt.NDArray[_np.uint8]) -> None: ...
    def ToString(self, format: str = "B") -> str: ...
    @staticmethod
    def NewUniqueID() -> NodeID: ...
    def IsAnyNode(self) -> bool: ...
    @staticmethod
    def GetAny() -> NodeID: ...
    def ToByteArray(self) -> bytearray: ...
    @staticmethod
    def FromByteArray(bytes: bytes | bytearray) -> NodeID: ...
    def __eq__(self, other: object) -> bool: ...
    def __ne__(self, other: object) -> bool: ...
    def __lt__(self, other: NodeID) -> bool: ...


# Service definitions. The definition entry and member classes are not typed (Any)


class ServiceDefinition(metaclass=_SwigNonDynamicMeta):
    Name: str
    NamedArrays: _t.Any
    Pods: _t.Any
    Structures: _t.Any
    Objects: _t.Any
    Options: _t.Any
    Imports: _t.Any
    Exceptions: _t.Any
    Using: _t.Any
    Constants: _t.Any
    Enums: _t.Any
    StdVer: _t.Any
    ParseInfo: _t.Any
    DocString: str
    def __init__(self) -> None: ...
    def ToString(self) -> str: ...
    def FromString(self, s: str, parse_info: _t.Any = None) -> None: ...
    def Reset(self) -> None: ...


# JSON


class WrappedJsonDecodedDocument(metaclass=_SwigNonDynamicMeta):
    value: _t.Any
    type: str


class WrappedJsonCodec(metaclass=_SwigNonDynamicMeta):
    @_t.overload
    def __init__(self) -> None: ...
    @_t.overload
    def __init__(self, node: RobotRaconteurNode) -> None: ...
    def AddServiceDefinition(self, def_: ServiceDefinition, /) -> None: ...
    def AddServiceDefinitions(self, defs: _t.Any, /) -> None: ...
    def SetUseBase64(self, use_base64: bool, /) -> None: ...
    def GetUseBase64(self) -> bool: ...
    def SetBase64ArrayLengthThreshold(self, threshold: int, /) -> None: ...
    def GetBase64ArrayLengthThreshold(self) -> int: ...
    def SetIndent(self, indent: int, /) -> None: ...
    def GetIndent(self) -> int: ...
    def SetEmbedServiceDefinitions(self, embed: bool, /) -> None: ...
    def GetEmbedServiceDefinitions(self) -> bool: ...
    def SetUseEmbeddedServiceDefinitions(self, use: bool, /) -> None: ...
    def GetUseEmbeddedServiceDefinitions(self) -> bool: ...
    def EncodeDocument(self, el: _t.Any, type: str, /) -> str: ...
    def EncodeValue(self, el: _t.Any, type: str, /) -> str: ...
    def DecodeDocument(self, json: str, element_name: str = "value", /) -> WrappedJsonDecodedDocument: ...
    def DecodeValue(self, json: str, type: str, element_name: str = "value", /) -> _t.Any: ...
    def EncodeMessage(self, m: _t.Any, /) -> str: ...
    def EncodeMessageEntry(self, m: _t.Any, /) -> str: ...
    def EncodeMessageElement(self, m: _t.Any, /) -> str: ...
    def DecodeMessage(self, json: str, /) -> _t.Any: ...
    def DecodeMessageEntry(self, json: str, /) -> _t.Any: ...
    def DecodeMessageElement(self, json: str, /) -> _t.Any: ...


# Transports


class Transport(metaclass=_SwigNonDynamicMeta):
    def GetUrlSchemeString(self) -> str: ...
    def GetServerListenUrls(self) -> list[str]: ...
    @staticmethod
    def GetCurrentTransportConnectionURL() -> str: ...


class TcpTransport(Transport):
    def __init__(self, node: RobotRaconteurNode | None = ...) -> None: ...
    def GetListenPort(self) -> int: ...
    def StartServer(self, porte: int, localhost_only: bool = False) -> None: ...
    def Close(self) -> None: ...
    def EnableNodeDiscoveryListening(self, flags: int = ...) -> None: ...
    def DisableNodeDiscoveryListening(self) -> None: ...
    def EnableNodeAnnounce(self, flags: int = ...) -> None: ...
    def DisableNodeAnnounce(self) -> None: ...
    def LoadTlsNodeCertificate(self) -> None: ...
    def StartServerUsingPortSharer(self) -> None: ...
    def GetWebSocketAllowedOrigins(self) -> list[str]: ...
    def AddWebSocketAllowedOrigin(self, origin: str) -> None: ...
    def RemoveWebSocketAllowedOrigin(self, origin: str) -> None: ...
    @staticmethod
    def GetLocalAdapterIPAddresses() -> list[str]: ...
    DefaultReceiveTimeout: float
    DefaultConnectTimeout: float
    DefaultHeartbeatPeriod: float
    MaxMessageSize: int
    MaxConnectionCount: int
    RequireTls: bool
    @property
    def IsTlsNodeCertificateLoaded(self) -> bool: ...
    AcceptWebSockets: bool
    DisableMessage4: bool
    DisableStringTable: bool
    DisableAsyncMessageIO: bool
    NodeAnnouncePeriod: float
    def IsTransportConnectionSecure(self, obj: _t.Any) -> bool: ...
    def IsSecurePeerIdentityVerified(self, obj: _t.Any) -> bool: ...
    def GetSecurePeerIdentity(self, obj: _t.Any) -> str: ...


class LocalTransport(Transport):
    def __init__(self, node: RobotRaconteurNode | None = ...) -> None: ...
    @staticmethod
    def IsLocalTransportSupported() -> bool: ...
    def StartClientAsNodeName(self, name: str) -> None: ...
    def StartServerAsNodeName(self, name: str, public_: bool = False) -> None: ...
    def StartServerAsNodeID(self, nodeid: NodeID, public_: bool = False) -> None: ...
    def Close(self) -> None: ...
    def EnableNodeDiscoveryListening(self) -> None: ...
    def DisableNodeDiscoveryListening(self) -> None: ...
    MaxMessageSize: int
    DisableMessage4: bool
    DisableStringTable: bool
    DisableAsyncMessageIO: bool


class IntraTransport(Transport):
    def __init__(self, node: RobotRaconteurNode | None = ...) -> None: ...
    def Close(self) -> None: ...
    def StartClient(self) -> None: ...
    def StartServer(self) -> None: ...


class HardwareTransport(Transport):
    def __init__(self, node: RobotRaconteurNode | None = ...) -> None: ...
    def Close(self) -> None: ...
    MaxMessageSize: int
    DisableMessage4: bool
    DisableStringTable: bool
    DisableAsyncMessageIO: bool


# Security


class AuthenticatedUser(metaclass=_SwigNonDynamicMeta):
    def __init__(self, username: str, privileges: list[str], properties: list[str],
                 context: ServerContext) -> None: ...
    @property
    def Username(self) -> str: ...
    @property
    def Privileges(self) -> list[str]: ...
    @property
    def Properties(self) -> list[str]: ...
    @property
    def LoginTime(self) -> _datetime.datetime: ...
    @property
    def LastAccessTime(self) -> _datetime.datetime: ...


class NativeUserAuthenticator(metaclass=_SwigNonDynamicMeta):
    def AuthenticateUser(self, username: str, credentials: dict[str, _t.Any],
                         context: ServerContext) -> AuthenticatedUser: ...


class PasswordFileUserAuthenticator(NativeUserAuthenticator):
    def __init__(self, data: str, require_verified_client: bool = False) -> None: ...


class ServiceSecurityPolicy(metaclass=_SwigNonDynamicMeta):
    def __init__(self, Authenticator: _t.Any, Policies: dict[str, str]) -> None: ...


# Services


class ServerContext(metaclass=_SwigNonDynamicMeta):
    @staticmethod
    def GetCurrentServicePath() -> str: ...
    @staticmethod
    def GetCurrentServerContext() -> ServerContext: ...
    def KickUser(self, username: str) -> None: ...
    def RequestObjectLock(self, servicepath: str, username: str) -> None: ...
    def RequestClientObjectLock(self, servicepath: str, username: str, endpoint: int) -> None: ...
    def ReleaseObjectLock(self, servicepath: str, username: str, override_: bool) -> None: ...
    def GetObjectLockUsername(self, servicepath: str) -> str: ...
    def GetNode(self) -> RobotRaconteurNode: ...
    def GetExtraImports(self) -> list[str]: ...
    def AddExtraImport(self, import_: str) -> None: ...
    def RemoveExtraImport(self, import_: str) -> bool: ...
    def GetCandidateConnectionURLs(self) -> list[str]: ...
    def PrintCandidateConnectionURLs(self) -> None: ...
    def LogCandidateConnectionURLs(self, level: int = ...) -> None: ...
    def AddServerServiceListener(self, listener: _t.Callable[[ServerContext, int, _t.Any], None]) -> None: ...
    def SetServiceAttributes(self, attributes: dict[str, _t.Any]) -> None: ...
    def ReleaseServicePath(self, path: str, endpoints: list[int] | None = None) -> None: ...


class ServerEndpoint(metaclass=_SwigNonDynamicMeta):
    @staticmethod
    def GetCurrentEndpoint() -> int: ...
    @staticmethod
    def GetCurrentRemoteNodeID() -> NodeID: ...
    @staticmethod
    def GetCurrentRemoteNodeName() -> str: ...
    @staticmethod
    def GetCurrentAuthenticatedUser() -> AuthenticatedUser: ...


class BroadcastDownsampler(metaclass=_SwigNonDynamicMeta):
    def __init__(self, context: ServerContext, default_downsample: int = 0) -> None: ...
    def GetClientDownsample(self, ep: int) -> int: ...
    def SetClientDownsample(self, ep: int, downsample: int) -> None: ...
    def BeginStep(self) -> None: ...
    def EndStep(self) -> None: ...
    def AddPipeBroadcaster(self, broadcaster: PipeBroadcaster[_t.Any]) -> None: ...
    def AddWireBroadcaster(self, broadcaster: WireBroadcaster[_t.Any]) -> None: ...


# Subscription filter attributes


class ServiceSubscriptionFilterAttribute:
    Name: str
    Value: str
    UseRegex: bool
    @_t.overload
    def __init__(self) -> None: ...
    @_t.overload
    def __init__(self, value: str) -> None: ...
    @_t.overload
    def __init__(self, name: str, value: str) -> None: ...
    def IsMatch(self, *args: _t.Any) -> bool: ...


class ServiceSubscriptionFilterAttributeGroup:
    Attributes: _t.Any
    Groups: _t.Any
    Operation: int
    SplitStringAttribute: bool
    SplitStringDelimiter: str
    @_t.overload
    def __init__(self) -> None: ...
    @_t.overload
    def __init__(self, operation: int) -> None: ...
    @_t.overload
    def __init__(self, operation: int,
                 attributes: _t.Sequence[ServiceSubscriptionFilterAttribute]
                 | _t.Sequence[ServiceSubscriptionFilterAttributeGroup]) -> None: ...
    def IsMatch(self, *args: _t.Any) -> bool: ...



@_t.overload
def CreateServiceSubscriptionFilterAttributeRegex(regex_value: str, /) -> ServiceSubscriptionFilterAttribute: ...
@_t.overload
def CreateServiceSubscriptionFilterAttributeRegex(name: str, regex_value: str,
                                                  /) -> ServiceSubscriptionFilterAttribute: ...
@_t.overload
def CreateServiceSubscriptionFilterAttributeIdentifier(identifier_name: str, uuid_string: str,
                                                       /) -> ServiceSubscriptionFilterAttribute: ...
@_t.overload
def CreateServiceSubscriptionFilterAttributeIdentifier(name: str, identifier_name: str, uuid_string: str,
                                                       /) -> ServiceSubscriptionFilterAttribute: ...
def CreateServiceSubscriptionFilterAttributeCombinedIdentifier(
        combined_identifier: str) -> ServiceSubscriptionFilterAttribute: ...


# Logging


class RRLogRecord(metaclass=_SwigNonDynamicMeta):
    Level: int
    Component: int
    ComponentName: str
    ComponentObjectID: str
    Endpoint: int
    ServicePath: str
    Member: str
    Message: str
    Time: _datetime.datetime
    SourceFile: str
    SourceLine: int
    ThreadID: str
    FiberID: str
    Node: RobotRaconteurNode
    def __init__(self) -> None: ...


class LogRecordHandler(metaclass=_SwigNonDynamicMeta): ...


class FileLogRecordHandler(LogRecordHandler):
    def __init__(self) -> None: ...
    def OpenFile(self, filename: str, append: bool = True) -> None: ...


class UserLogRecordHandlerBase(LogRecordHandler):
    def __init__(self) -> None: ...


# Node setup


class CommandLineConfigParser(metaclass=_SwigNonDynamicMeta):
    def __init__(self, allowed_overrides: int, prefix: str = "robotraconteur-") -> None: ...
    def SetDefaults(self, node_name: str, tcp_port: int, default_flags: int) -> None: ...
    def AddStringOption(self, name: str, descr: str) -> None: ...
    def AddBoolOption(self, name: str, descr: str) -> None: ...
    def AddIntOption(self, name: str, descr: str) -> None: ...
    def ParseCommandLine(self, args: list[str]) -> None: ...
    def GetOptionOrDefaultAsString(self, option: str, default_value: str = ...) -> str: ...
    def GetOptionOrDefaultAsBool(self, option: str, default_value: bool = ...) -> bool: ...
    def GetOptionOrDefaultAsInt(self, option: str, default_value: int = ...) -> int: ...


# Node


_NodeID: _te.TypeAlias = NodeID


class RobotRaconteurNode(metaclass=_SwigNonDynamicMeta):
    """
    The Robot Raconteur node. ``RobotRaconteurNode.s`` is the singleton, available as ``RRN`` from
    ``RobotRaconteur.Client``

    Client object references (proxies) are created at runtime from service definitions, so the functions that
    return them return Any. Annotate the result with a type generated by robotraconteur-typegen
    """
    s: _t.ClassVar[RobotRaconteurNode]

    class ScopedMonitorLock:
        obj: _t.Any
        timeout: float
        locked: bool
        def __init__(self, obj: _t.Any, timeout: float = -1) -> None: ...
        def __enter__(self) -> _te.Self: ...
        def __exit__(self, type: _t.Any, value: _t.Any, traceback: _t.Any) -> None: ...
        def lock(self, timeout: float) -> None: ...
        def unlock(self) -> None: ...
        def release(self) -> None: ...

    def __init__(self) -> None: ...
    def Init(self, thread_count: int = 20) -> None: ...
    def Shutdown(self) -> None: ...

    # Identity and configuration
    @property
    def NodeID(self) -> _NodeID: ...
    def SetNodeID(self, nodeid: _NodeID) -> None: ...
    @property
    def NodeName(self) -> str: ...
    def SetNodeName(self, nodename: str) -> None: ...
    ThreadPoolCount: int
    RequestTimeout: float
    TransportInactivityTimeout: float
    EndpointInactivityTimeout: float
    MemoryMaxTransferSize: int
    NodeDiscoveryMaxCacheCount: int
    @property
    def RobotRaconteurVersion(self) -> str: ...
    def RegisterTransport(self, transport: Transport) -> int: ...
    def GetNodeDirectories(self) -> _t.Any: ...
    def SetNodeDirectories(self, dir: _t.Any) -> None: ...

    # Service types
    def RegisterServiceType(self, d: ServiceDefinition | str) -> None: ...
    def RegisterServiceTypes(self, d: _t.Sequence[ServiceDefinition] | _t.Sequence[str]) -> None: ...
    def RegisterServiceTypeFromFile(self, file_name: str) -> None: ...
    def RegisterServiceTypesFromFiles(self, file_names: _t.Sequence[str], auto_import: bool = False) -> None: ...
    def UnregisterServiceType(self, type: str) -> None: ...
    def IsServiceTypeRegistered(self, servicename: str) -> bool: ...
    def GetServiceType(self, name: str) -> ServiceDefinition: ...
    def GetRegisteredServiceTypes(self) -> list[str]: ...
    def GetPulledServiceTypes(self, obj: _t.Any) -> list[str]: ...
    def GetPulledServiceType(self, obj: _t.Any, servicetype: str) -> ServiceDefinition: ...
    def NewStructure(self, structtype: str, obj: _t.Any = None) -> _t.Any: ...
    def GetStructureType(self, structtype: str, obj: _t.Any = None) -> _t.Callable[[], _t.Any]: ...
    def GetPodDType(self, podtype: str, obj: _t.Any = None) -> _np.dtype[_t.Any]: ...
    def GetNamedArrayDType(self, namedarraytype: str, obj: _t.Any = None) -> _np.dtype[_t.Any]: ...
    def NamedArrayToArray(self, named_array: _npt.NDArray[_t.Any]) -> _npt.NDArray[_t.Any]: ...
    def ArrayToNamedArray(self, a: _npt.ArrayLike, named_array_dt: _np.dtype[_t.Any]) -> _npt.NDArray[_t.Any]: ...
    def GetConstants(self, servicetype: str, obj: _t.Any = None) -> dict[str, _t.Any]: ...
    def GetExceptionType(self, exceptionname: str, obj: _t.Any = None) -> type[Exception]: ...

    # Client connections. Positional only: ConnectService and SubscribeService take *args
    def ConnectService(self, url: str | _t.Sequence[str], username: str | None = None,
                       credentials: dict[str, _t.Any] | None = None,
                       listener: _t.Callable[[_t.Any, int, _t.Any], None] | None = None, /) -> _t.Any: ...
    @_t.overload
    def AsyncConnectService(self, url: str | _t.Sequence[str], username: str | None,
                            credentials: dict[str, _t.Any] | None,
                            listener: _t.Callable[[_t.Any, int, _t.Any], None] | None, handler: None,
                            timeout: float = ...) -> _asyncio.Future[_t.Any]: ...
    @_t.overload
    def AsyncConnectService(self, url: str | _t.Sequence[str], username: str | None,
                            credentials: dict[str, _t.Any] | None,
                            listener: _t.Callable[[_t.Any, int, _t.Any], None] | None,
                            handler: _t.Callable[[_t.Any, _t.Optional[Exception]], None],
                            timeout: float = ...) -> None: ...
    def DisconnectService(self, stub: _t.Any) -> None: ...
    @_t.overload
    def AsyncDisconnectService(self, stub: _t.Any, handler: None) -> _asyncio.Future[None]: ...
    @_t.overload
    def AsyncDisconnectService(self, stub: _t.Any, handler: _t.Callable[[], None]) -> None: ...
    @staticmethod
    def SelectRemoteNodeURL(urls: _t.Sequence[str]) -> str: ...
    def CheckConnection(self, client: int) -> None: ...
    def GetServiceAttributes(self, obj: _t.Any) -> dict[str, _t.Any]: ...
    def GetServiceNodeID(self, obj: _t.Any) -> _NodeID: ...
    def GetServiceNodeName(self, obj: _t.Any) -> str: ...
    def GetServiceName(self, obj: _t.Any) -> str: ...
    def GetObjectServicePath(self, obj: _t.Any) -> str: ...
    def GetObjectType(self, obj: _t.Any) -> str: ...
    def FindObjectType(self, obj: _t.Any, member: str, ind: int | str | None = None) -> str: ...
    @_t.overload
    def AsyncFindObjectType(self, obj: _t.Any, member: str, handler: None,
                            timeout: float = ...) -> _asyncio.Future[str]: ...
    @_t.overload
    def AsyncFindObjectType(self, obj: _t.Any, member: str,
                            handler: _t.Callable[[_t.Optional[str], _t.Optional[Exception]], None],
                            timeout: float = ...) -> None: ...
    @_t.overload
    def AsyncFindObjectTypeInd(self, obj: _t.Any, member: str, ind: int | str, handler: None,
                               timeout: float = ...) -> _asyncio.Future[str]: ...
    @_t.overload
    def AsyncFindObjectTypeInd(self, obj: _t.Any, member: str, ind: int | str,
                               handler: _t.Callable[[_t.Optional[str], _t.Optional[Exception]], None],
                               timeout: float = ...) -> None: ...

    # Locks
    def RequestObjectLock(self, obj: _t.Any, flags: int) -> str: ...
    def ReleaseObjectLock(self, obj: _t.Any) -> str: ...
    @_t.overload
    def AsyncRequestObjectLock(self, obj: _t.Any, flags: int, handler: None,
                               timeout: float = ...) -> _asyncio.Future[str]: ...
    @_t.overload
    def AsyncRequestObjectLock(self, obj: _t.Any, flags: int,
                               handler: _t.Callable[[_t.Optional[str], _t.Optional[Exception]], None],
                               timeout: float = ...) -> None: ...
    @_t.overload
    def AsyncReleaseObjectLock(self, obj: _t.Any, handler: None, timeout: float = ...) -> _asyncio.Future[str]: ...
    @_t.overload
    def AsyncReleaseObjectLock(self, obj: _t.Any,
                               handler: _t.Callable[[_t.Optional[str], _t.Optional[Exception]], None],
                               timeout: float = ...) -> None: ...
    def MonitorEnter(self, obj: _t.Any, timeout: float = -1) -> None: ...
    def MonitorExit(self, obj: _t.Any) -> None: ...

    # Services
    def RegisterService(self, name: str, objecttype: str, obj: _t.Any,
                        securitypolicy: ServiceSecurityPolicy | None = None) -> ServerContext: ...
    def CloseService(self, sname: str) -> None: ...

    # Discovery
    def FindServiceByType(self, servicetype: str, transportschemes: _t.Sequence[str]) -> list[ServiceInfo2]: ...
    @_t.overload
    def AsyncFindServiceByType(self, servicetype: str, transportschemes: _t.Sequence[str], handler: None,
                               timeout: float = 5) -> _asyncio.Future[list[ServiceInfo2]]: ...
    @_t.overload
    def AsyncFindServiceByType(self, servicetype: str, transportschemes: _t.Sequence[str],
                               handler: _t.Callable[[list[ServiceInfo2]], None], timeout: float = 5) -> None: ...
    def FindNodeByID(self, id: _NodeID, transportschemes: _t.Sequence[str]) -> list[NodeInfo2]: ...
    def FindNodeByName(self, name: str, transportschemes: _t.Sequence[str]) -> list[NodeInfo2]: ...
    @_t.overload
    def AsyncFindNodeByID(self, id: _NodeID, transportschemes: _t.Sequence[str], handler: None,
                          timeout: float = 5) -> _asyncio.Future[list[NodeInfo2]]: ...
    @_t.overload
    def AsyncFindNodeByID(self, id: _NodeID, transportschemes: _t.Sequence[str],
                          handler: _t.Callable[[list[NodeInfo2]], None], timeout: float = 5) -> None: ...
    @_t.overload
    def AsyncFindNodeByName(self, name: str, transportschemes: _t.Sequence[str], handler: None,
                            timeout: float = 5) -> _asyncio.Future[list[NodeInfo2]]: ...
    @_t.overload
    def AsyncFindNodeByName(self, name: str, transportschemes: _t.Sequence[str],
                            handler: _t.Callable[[list[NodeInfo2]], None], timeout: float = 5) -> None: ...
    def UpdateDetectedNodes(self, schemes: _t.Sequence[str]) -> None: ...
    @_t.overload
    def AsyncUpdateDetectedNodes(self, schemes: _t.Sequence[str], handler: None,
                                 timeout: float = 5) -> _asyncio.Future[None]: ...
    @_t.overload
    def AsyncUpdateDetectedNodes(self, schemes: _t.Sequence[str], handler: _t.Callable[[], None],
                                 timeout: float = 5) -> None: ...
    def GetDetectedNodes(self) -> list[_NodeID]: ...
    def GetDetectedNodeCacheInfo(self, nodeid: _NodeID) -> NodeInfo2: ...
    def TryGetDetectedNodeCacheInfo(self, nodeid: _NodeID) -> tuple[bool, NodeInfo2 | None]: ...

    # Subscriptions
    def SubscribeServiceByType(self, service_types: str | _t.Sequence[str],
                               filter_: ServiceSubscriptionFilter | None = None) -> ServiceSubscription[_t.Any]: ...
    def SubscribeServiceInfo2(self, service_types: str | _t.Sequence[str],
                              filter_: ServiceSubscriptionFilter | None = None) -> ServiceInfo2Subscription: ...
    def SubscribeService(self, url: str | _t.Sequence[str], username: str | None = None,
                         credentials: dict[str, _t.Any] | None = None, /) -> ServiceSubscription[_t.Any]: ...

    # Logging
    def CompareLogLevel(self, log_level: int) -> bool: ...
    def LogMessage(self, level: int, message: str) -> None: ...
    def LogRecord(self, record: RRLogRecord) -> None: ...
    def GetLogLevel(self) -> int: ...
    def SetLogLevel(self, level: int) -> None: ...
    def SetLogLevelFromString(self, level: str) -> int: ...
    def SetLogLevelFromEnvVariable(self, env_variable_name: str = ...) -> int: ...
    def GetLogRecordHandler(self) -> LogRecordHandler: ...
    def SetLogRecordHandler(self, handler: LogRecordHandler | None) -> None: ...

    # Threads and time
    def SetExceptionHandler(self, handler: _t.Callable[[Exception], None] | None) -> None: ...
    def CreateTimer(self, period: float, handler: _t.Callable[[TimerEvent], None], oneshot: bool = False) -> Timer: ...
    def CreateRate(self, frequency: float) -> Rate: ...
    def CreateAutoResetEvent(self) -> AutoResetEvent: ...
    def PostToThreadPool(self, handler: _t.Callable[[], None]) -> None: ...
    def Sleep(self, duration: float) -> None: ...
    def NowUTC(self) -> _datetime.datetime: ...
    def NowTimeSpec(self) -> TimeSpec: ...
    def NowNodeTime(self) -> _datetime.datetime: ...
    def NodeSyncTimeUTC(self) -> _datetime.datetime: ...
    def NodeSyncTimeSpec(self) -> TimeSpec: ...


# Constants

ClientServiceListenerEventType_ClientClosed: int
ClientServiceListenerEventType_ClientConnectionTimeout: int
ClientServiceListenerEventType_ServicePathReleased: int
ClientServiceListenerEventType_TransportConnectionClosed: int
ClientServiceListenerEventType_TransportConnectionConnected: int
DataTypes_ArrayTypes_array: int
DataTypes_ArrayTypes_multidimarray: int
DataTypes_ArrayTypes_none: int
DataTypes_ContainerTypes_generator: int
DataTypes_ContainerTypes_list: int
DataTypes_ContainerTypes_map_int32: int
DataTypes_ContainerTypes_map_string: int
DataTypes_ContainerTypes_none: int
DataTypes_bool_t: int
DataTypes_cdouble_t: int
DataTypes_csingle_t: int
DataTypes_dictionary_t: int
DataTypes_double_t: int
DataTypes_enum_t: int
DataTypes_int16_t: int
DataTypes_int32_t: int
DataTypes_int64_t: int
DataTypes_int8_t: int
DataTypes_list_t: int
DataTypes_multidimarray_t: int
DataTypes_namedarray_array_t: int
DataTypes_namedarray_multidimarray_t: int
DataTypes_namedarray_t: int
DataTypes_namedtype_t: int
DataTypes_object_t: int
DataTypes_pod_array_t: int
DataTypes_pod_multidimarray_t: int
DataTypes_pod_t: int
DataTypes_single_t: int
DataTypes_string_t: int
DataTypes_structure_t: int
DataTypes_uint16_t: int
DataTypes_uint32_t: int
DataTypes_uint64_t: int
DataTypes_uint8_t: int
DataTypes_varobject_t: int
DataTypes_varvalue_t: int
DataTypes_vector_t: int
DataTypes_void_t: int
IPNodeDiscoveryFlags_IPV4_BROADCAST: int
IPNodeDiscoveryFlags_LINK_LOCAL: int
IPNodeDiscoveryFlags_NODE_LOCAL: int
IPNodeDiscoveryFlags_SITE_LOCAL: int
LogComponent_Client: int
LogComponent_Default: int
LogComponent_Discovery: int
LogComponent_Member: int
LogComponent_Message: int
LogComponent_Node: int
LogComponent_NodeSetup: int
LogComponent_Pack: int
LogComponent_RobDefLib: int
LogComponent_Service: int
LogComponent_ServiceDefinition: int
LogComponent_Subscription: int
LogComponent_ThirdParty: int
LogComponent_Transport: int
LogComponent_Unpack: int
LogComponent_User: int
LogComponent_UserClient: int
LogComponent_UserService: int
LogComponent_Utility: int
LogLevel_Debug: int
LogLevel_Disable: int
LogLevel_Error: int
LogLevel_Fatal: int
LogLevel_Info: int
LogLevel_Trace: int
LogLevel_Warning: int
MemberDefinition_Direction_both: int
MemberDefinition_Direction_readonly: int
MemberDefinition_Direction_writeonly: int
MemberDefinition_NoLock_all: int
MemberDefinition_NoLock_none: int
MemberDefinition_NoLock_read: int
MessageElementFlags_ELEMENT_NAME_CODE: int
MessageElementFlags_ELEMENT_NAME_STR: int
MessageElementFlags_ELEMENT_NUMBER: int
MessageElementFlags_ELEMENT_TYPE_NAME_CODE: int
MessageElementFlags_ELEMENT_TYPE_NAME_STR: int
MessageElementFlags_EXTENDED: int
MessageElementFlags_META_INFO: int
MessageElementFlags_Version2Compat: int
MessageEntryFlags_ERROR: int
MessageEntryFlags_EXTENDED: int
MessageEntryFlags_MEMBER_NAME_CODE: int
MessageEntryFlags_MEMBER_NAME_STR: int
MessageEntryFlags_META_INFO: int
MessageEntryFlags_REQUEST_ID: int
MessageEntryFlags_SERVICE_PATH_CODE: int
MessageEntryFlags_SERVICE_PATH_STR: int
MessageEntryFlags_Version2Compat: int
MessageEntryType_CallbackCallReq: int
MessageEntryType_CallbackCallRet: int
MessageEntryType_ClientKeepAliveReq: int
MessageEntryType_ClientKeepAliveRet: int
MessageEntryType_ClientSessionOpReq: int
MessageEntryType_ClientSessionOpRet: int
MessageEntryType_ConnectClient: int
MessageEntryType_ConnectClientCombined: int
MessageEntryType_ConnectClientCombinedRet: int
MessageEntryType_ConnectClientRet: int
MessageEntryType_ConnectionTest: int
MessageEntryType_ConnectionTestRet: int
MessageEntryType_DisconnectClient: int
MessageEntryType_DisconnectClientRet: int
MessageEntryType_EndpointCheckCapability: int
MessageEntryType_EndpointCheckCapabilityRet: int
MessageEntryType_EventReq: int
MessageEntryType_EventRes: int
MessageEntryType_FunctionCallReq: int
MessageEntryType_FunctionCallRes: int
MessageEntryType_GeneratorNextReq: int
MessageEntryType_GeneratorNextRes: int
MessageEntryType_GetNodeInfo: int
MessageEntryType_GetNodeInfoRet: int
MessageEntryType_GetServiceAttributes: int
MessageEntryType_GetServiceAttributesRet: int
MessageEntryType_GetServiceDesc: int
MessageEntryType_GetServiceDescRet: int
MessageEntryType_MemoryGetParam: int
MessageEntryType_MemoryGetParamRet: int
MessageEntryType_MemoryRead: int
MessageEntryType_MemoryReadRet: int
MessageEntryType_MemoryWrite: int
MessageEntryType_MemoryWriteRet: int
MessageEntryType_NodeCheckCapability: int
MessageEntryType_NodeCheckCapabilityRet: int
MessageEntryType_Null: int
MessageEntryType_ObjectTypeName: int
MessageEntryType_ObjectTypeNameRet: int
MessageEntryType_PipeClosed: int
MessageEntryType_PipeClosedRet: int
MessageEntryType_PipeConnectReq: int
MessageEntryType_PipeConnectRet: int
MessageEntryType_PipeDisconnectReq: int
MessageEntryType_PipeDisconnectRet: int
MessageEntryType_PipePacket: int
MessageEntryType_PipePacketRet: int
MessageEntryType_PropertyGetReq: int
MessageEntryType_PropertyGetRes: int
MessageEntryType_PropertySetReq: int
MessageEntryType_PropertySetRes: int
MessageEntryType_ReconnectClient: int
MessageEntryType_ReconnectClientRet: int
MessageEntryType_ServiceCheckCapabilityReq: int
MessageEntryType_ServiceCheckCapabilityRet: int
MessageEntryType_ServiceClosed: int
MessageEntryType_ServiceClosedRet: int
MessageEntryType_ServicePathReleasedReq: int
MessageEntryType_ServicePathReleasedRet: int
MessageEntryType_StreamCheckCapability: int
MessageEntryType_StreamCheckCapabilityRet: int
MessageEntryType_StreamOp: int
MessageEntryType_StreamOpRet: int
MessageEntryType_WireClosed: int
MessageEntryType_WireClosedRet: int
MessageEntryType_WireConnectReq: int
MessageEntryType_WireConnectRet: int
MessageEntryType_WireDisconnectReq: int
MessageEntryType_WireDisconnectRet: int
MessageEntryType_WirePacket: int
MessageEntryType_WirePacketRet: int
MessageEntryType_WirePeekInValueReq: int
MessageEntryType_WirePeekInValueRet: int
MessageEntryType_WirePeekOutValueReq: int
MessageEntryType_WirePeekOutValueRet: int
MessageEntryType_WirePokeOutValueReq: int
MessageEntryType_WirePokeOutValueRet: int
MessageEntryType_WireTransportEvent: int
MessageEntryType_WireTransportEventRet: int
MessageEntryType_WireTransportOpReq: int
MessageEntryType_WireTransportOpRet: int
MessageErrorType_AbortOperation: int
MessageErrorType_AuthenticationError: int
MessageErrorType_BufferLimitViolation: int
MessageErrorType_ConnectionError: int
MessageErrorType_DataSerializationError: int
MessageErrorType_DataTypeError: int
MessageErrorType_DataTypeMismatch: int
MessageErrorType_EndpointCommunicationFatalError: int
MessageErrorType_IOError: int
MessageErrorType_InternalError: int
MessageErrorType_InvalidArgument: int
MessageErrorType_InvalidConfiguration: int
MessageErrorType_InvalidEndpoint: int
MessageErrorType_InvalidOperation: int
MessageErrorType_InvalidState: int
MessageErrorType_KeyNotFound: int
MessageErrorType_MemberBusy: int
MessageErrorType_MemberFormatMismatch: int
MessageErrorType_MemberNotFound: int
MessageErrorType_MessageElementNotFound: int
MessageErrorType_MessageEntryNotFound: int
MessageErrorType_NodeNotFound: int
MessageErrorType_None: int
MessageErrorType_NotImplementedError: int
MessageErrorType_NullValue: int
MessageErrorType_ObjectLockedError: int
MessageErrorType_ObjectNotFound: int
MessageErrorType_OperationAborted: int
MessageErrorType_OperationCancelled: int
MessageErrorType_OperationFailed: int
MessageErrorType_OperationTimeout: int
MessageErrorType_OutOfRange: int
MessageErrorType_OutOfSystemResource: int
MessageErrorType_PermissionDenied: int
MessageErrorType_ProtocolError: int
MessageErrorType_ReadOnlyMember: int
MessageErrorType_RemoteError: int
MessageErrorType_RequestTimeout: int
MessageErrorType_ResourceNotFound: int
MessageErrorType_ServiceDefinitionError: int
MessageErrorType_ServiceError: int
MessageErrorType_ServiceNotFound: int
MessageErrorType_StopIteration: int
MessageErrorType_SystemResourceError: int
MessageErrorType_SystemResourcePermissionDenied: int
MessageErrorType_UnknownError: int
MessageErrorType_ValueNotSet: int
MessageErrorType_WriteOnlyMember: int
MessageFlags_ENDPOINT_INFO: int
MessageFlags_EXTENDED: int
MessageFlags_META_INFO: int
MessageFlags_MULTIPLE_ENTRIES: int
MessageFlags_PRIORITY: int
MessageFlags_ROUTING_INFO: int
MessageFlags_STRING_TABLE: int
MessageFlags_UNRELIABLE: int
MessageFlags_Version2Compat: int
RR_TIMEOUT_INFINITE: int
RR_VALUE_LIFESPAN_INFINITE: int
RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT: int
RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT_ALLOWED_OVERRIDE: int
RobotRaconteurNodeSetupFlags_DISABLE_MESSAGE4: int
RobotRaconteurNodeSetupFlags_DISABLE_STRINGTABLE: int
RobotRaconteurNodeSetupFlags_DISABLE_TIMEOUTS: int
RobotRaconteurNodeSetupFlags_ENABLE_ALL_TRANSPORTS: int
RobotRaconteurNodeSetupFlags_ENABLE_HARDWARE_TRANSPORT: int
RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT: int
RobotRaconteurNodeSetupFlags_ENABLE_LOCAL_TRANSPORT: int
RobotRaconteurNodeSetupFlags_ENABLE_NODE_ANNOUNCE: int
RobotRaconteurNodeSetupFlags_ENABLE_NODE_DISCOVERY_LISTENING: int
RobotRaconteurNodeSetupFlags_ENABLE_TCP_TRANSPORT: int
RobotRaconteurNodeSetupFlags_INTRA_TRANSPORT_START_SERVER: int
RobotRaconteurNodeSetupFlags_JUMBO_MESSAGE: int
RobotRaconteurNodeSetupFlags_LOAD_TLS_CERT: int
RobotRaconteurNodeSetupFlags_LOCAL_TAP_ENABLE: int
RobotRaconteurNodeSetupFlags_LOCAL_TAP_NAME: int
RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_SERVER_PUBLIC: int
RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_START_CLIENT: int
RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_START_SERVER: int
RobotRaconteurNodeSetupFlags_NODEID_OVERRIDE: int
RobotRaconteurNodeSetupFlags_NODENAME_OVERRIDE: int
RobotRaconteurNodeSetupFlags_NONE: int
RobotRaconteurNodeSetupFlags_REQUIRE_TLS: int
RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT: int
RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT_ALLOWED_OVERRIDE: int
RobotRaconteurNodeSetupFlags_SERVER_DEFAULT: int
RobotRaconteurNodeSetupFlags_SERVER_DEFAULT_ALLOWED_OVERRIDE: int
RobotRaconteurNodeSetupFlags_TCP_PORT_OVERRIDE: int
RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_IPV4_DISCOVERY: int
RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_IPV6_DISCOVERY: int
RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_LISTEN_LOCALHOST: int
RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_START_SERVER: int
RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_START_SERVER_PORT_SHARER: int
RobotRaconteurNodeSetupFlags_TCP_WEBSOCKET_ORIGIN_OVERRIDE: int
RobotRaconteurObjectLockFlags_CLIENT_LOCK: int
RobotRaconteurObjectLockFlags_USER_LOCK: int
SHARED_PTR_DISOWN: int
ServerServiceListenerEventType_ClientConnected: int
ServerServiceListenerEventType_ClientDisconnected: int
ServerServiceListenerEventType_ServiceClosed: int
ServiceSubscriptionFilterAttributeGroupOperation_AND: int
ServiceSubscriptionFilterAttributeGroupOperation_NAND: int
ServiceSubscriptionFilterAttributeGroupOperation_NOR: int
ServiceSubscriptionFilterAttributeGroupOperation_OR: int
ServiceSubscriptionManager_CONNECTION_METHOD_DEFAULT: int
ServiceSubscriptionManager_CONNECTION_METHOD_TYPE: int
ServiceSubscriptionManager_CONNECTION_METHOD_URL: int
TranspartCapabilityCode_PAGE_MASK: int
TransportCapabilityCode_MESSAGE2_BASIC_CONNECTCOMBINED: int
TransportCapabilityCode_MESSAGE2_BASIC_ENABLE: int
TransportCapabilityCode_MESSAGE2_BASIC_PAGE: int
TransportCapabilityCode_MESSAGE4_BASIC_CONNECTCOMBINED: int
TransportCapabilityCode_MESSAGE4_BASIC_ENABLE: int
TransportCapabilityCode_MESSAGE4_BASIC_PAGE: int
TransportCapabilityCode_MESSAGE4_STRINGTABLE_ENABLE: int
TransportCapabilityCode_MESSAGE4_STRINGTABLE_MESSAGE_LOCAL: int
TransportCapabilityCode_MESSAGE4_STRINGTABLE_PAGE: int
TransportCapabilityCode_MESSAGE4_STRINGTABLE_STANDARD_TABLE: int
TransportCapabilityCode_PAGE_MASK: int


# Internal SWIG classes and functions, not typed
def __getattr__(name: str) -> _t.Any: ...
