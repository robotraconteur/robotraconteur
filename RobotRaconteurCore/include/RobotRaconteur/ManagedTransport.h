/**
 * @file ManagedTransport.h
 *
 * @author John Wason, PhD
 *
 * @copyright Copyright 2011-2026 Wason Technology, LLC
 *
 * @par License
 * Software License Agreement (Apache License)
 * @par
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * @par
 * http://www.apache.org/licenses/LICENSE-2.0
 * @par
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include "RobotRaconteur/RobotRaconteurNode.h"

namespace RobotRaconteur
{

namespace detail
{
class ManagedTransportImpl;
} // namespace detail

/**
 * @brief Transport that attaches the node to a broker as a private member
 *
 * The ManagedTransport connects to a broker over an AF_UNIX socket (or an inherited socket file
 * descriptor) and lets the broker arrange Robot Raconteur connections to and from the node.
 * Nodes attached to a broker are private to it: the ManagedTransport writes no LocalTransport
 * info files, opens no listening socket except one-shot ticket-gated listeners in a broker-private
 * directory, and is not visible to other discovery mechanisms. Peers reach the node only through
 * the broker, using the URL schemes the instance was constructed with (for example "rr+workers").
 *
 * Several instances may be registered with the same node, each attached to a different broker with
 * a disjoint set of schemes. Constructing an instance whose schemes overlap the schemes of another
 * live instance on the same node throws InvalidArgumentException.
 *
 * The wire protocol is specified in managed_transport.md of the Robot Raconteur standards.
 *
 * Options (all optional, string values):
 *
 * - `token`: authentication token sent to the broker
 * - `role`: `client`, `server`, or `client,server` (default)
 * - `nodename`: NodeName to request if the node does not already have one
 * - `nodeid`: NodeID to request if the node does not already have one
 * - `can_listen`: `true` (default) or `false`. When false, the broker must use relay mode
 * - `reconnect_period`: milliseconds between broker reconnect attempts (default 5000, 0 disables)
 * - `start_timeout`: milliseconds Start() waits for the broker handshake (default 10000)
 * - `connect_in_background`: `true` or `false` (default). When true, Start() does not wait for the
 *   broker: it returns at once and the transport keeps trying to connect every
 *   `reconnect_period` until a broker answers, for a broker that is started later. Use
 *   IsBrokerConnected() to see if it is connected. Start() applies `nodename` and `nodeid` to
 *   the node itself if it has none yet, and an identity the broker assigns is applied only if the
 *   node still has none when the broker answers. Requires a nonzero `reconnect_period` and a
 *   broker socket path (not an inherited socket)
 *
 * Typical use:
 *
 *     auto t = boost::make_shared<ManagedTransport>(node, "/run/user/1000/broker.sock",
 *                                                   std::vector<std::string>{"rr+workers"});
 *     node->RegisterTransport(t);
 *     t->Start();
 *
 * Broker-launched processes should use CreateFromEnvironment().
 *
 * ManagedTransport is not available on Emscripten.
 */
class ROBOTRACONTEUR_CORE_API ManagedTransport : public Transport, public RR_ENABLE_SHARED_FROM_THIS<ManagedTransport>
{
  public:
    /**
     * @brief Construct a ManagedTransport that connects to a broker AF_UNIX socket path
     *
     * @param node The node to use
     * @param broker_address Path of the broker AF_UNIX socket
     * @param schemes URL schemes routed to this broker, for example "rr+workers"
     * @param options Transport options, see class documentation
     */
    ManagedTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& broker_address,
                     const std::vector<std::string>& schemes,
                     const std::map<std::string, std::string>& options = std::map<std::string, std::string>());

    /**
     * @brief Construct a ManagedTransport that uses an inherited, already connected socket
     *
     * The transport takes ownership of the socket. A transport created from a socket cannot
     * reconnect after the broker link is lost. Not supported on Windows.
     *
     * @param node The node to use
     * @param fd The connected AF_UNIX stream socket file descriptor
     * @param schemes URL schemes routed to this broker
     * @param options Transport options, see class documentation
     */
    ManagedTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node, int64_t fd,
                     const std::vector<std::string>& schemes,
                     const std::map<std::string, std::string>& options = std::map<std::string, std::string>());

    RR_OVIRTUAL ~ManagedTransport() RR_OVERRIDE;

    /**
     * @brief Connect to the broker and wait for the handshake to complete
     *
     * Throws if the broker cannot be reached or rejects the member. The transport must be
     * registered with the node before Start() is called.
     *
     * With the `connect_in_background` option, returns at once without waiting for the broker, and the
     * transport connects in the background when the broker is available.
     */
    void Start();

    /**
     * @brief Connect to the broker asynchronously
     *
     * @param handler Called when the handshake completes or fails
     */
    void AsyncStart(const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

    /** @brief Returns true if the control link to the broker is established */
    bool IsBrokerConnected();

    /** @brief Returns true if the broker requested that the node not expose any other transport */
    bool IsExclusiveRequested();

    /** @brief The schemes accepted by the broker, or the requested schemes before the handshake */
    std::vector<std::string> GetSchemes();

    /** @brief The NodeID of the broker, or the "any" NodeID if not connected */
    NodeID GetBrokerNodeID();

    /**
     * @brief URL of a service on the broker's own node
     *
     * Returns `<scheme>:///?nodeid=<broker NodeID>&service=<service>` using the first accepted
     * scheme of this instance, so the connection is routed to this broker. The broker serves
     * the URL through its designated broker identity member; no other member may register the
     * broker's NodeID. To confirm the connection reached the broker, check that
     * GetSecurePeerIdentity() of the connection equals GetBrokerNodeID().
     *
     * The broker's NodeID may change after a control link reconnect, so call this again
     * rather than storing the URL.
     *
     * Throws InvalidOperationException if the control link is not connected.
     *
     * @param service The service name
     * @return std::string The connection URL
     */
    std::string GetBrokerServiceURL(const std::string& service);

    /**
     * @brief Get the attributes the broker attested for a connection
     *
     * Contains at least `mode`, `scheme`, `verified`, and when supplied by the broker
     * `peer_nodeid`, `peer_nodename`, `peer_username`, plus any broker attributes
     * prefixed with `attr.`
     */
    std::map<std::string, std::string> GetConnectionAttributes(uint32_t endpoint);
    /** @copydoc GetConnectionAttributes(uint32_t) */
    std::map<std::string, std::string> GetConnectionAttributes(const RR_SHARED_PTR<Endpoint>& endpoint);
    /** @copydoc GetConnectionAttributes(uint32_t) */
    std::map<std::string, std::string> GetConnectionAttributes(const RR_SHARED_PTR<RRObject>& obj);
    /** @copydoc GetConnectionAttributes(uint32_t) */
    std::map<std::string, std::string> GetConnectionAttributes(
        const RR_SHARED_PTR<ITransportConnection>& transport);

    /**
     * @brief Check if the broker attested the peer identity of a connection
     *
     * Returns true only if the broker attested the peer as verified and the peer NodeID
     * received in the connection handshake matches the attested NodeID.
     */
    bool IsSecurePeerIdentityVerified(uint32_t endpoint);
    /** @copydoc IsSecurePeerIdentityVerified(uint32_t) */
    bool IsSecurePeerIdentityVerified(const RR_SHARED_PTR<Endpoint>& endpoint);
    /** @copydoc IsSecurePeerIdentityVerified(uint32_t) */
    bool IsSecurePeerIdentityVerified(const RR_SHARED_PTR<RRObject>& obj);
    /** @copydoc IsSecurePeerIdentityVerified(uint32_t) */
    bool IsSecurePeerIdentityVerified(const RR_SHARED_PTR<ITransportConnection>& transport);

    /**
     * @brief Get the attested peer NodeID of a connection
     *
     * Throws AuthenticationException if the peer identity is not verified.
     */
    std::string GetSecurePeerIdentity(uint32_t endpoint);
    /** @copydoc GetSecurePeerIdentity(uint32_t) */
    std::string GetSecurePeerIdentity(const RR_SHARED_PTR<Endpoint>& endpoint);
    /** @copydoc GetSecurePeerIdentity(uint32_t) */
    std::string GetSecurePeerIdentity(const RR_SHARED_PTR<RRObject>& obj);
    /** @copydoc GetSecurePeerIdentity(uint32_t) */
    std::string GetSecurePeerIdentity(const RR_SHARED_PTR<ITransportConnection>& transport);

    /**
     * @brief Create, register, and start ManagedTransport instances from the environment
     *
     * Parses `ROBOTRACONTEUR_MANAGED_BROKERS`. Entries are separated by `;` and have the form
     * `<scheme>[,<scheme>...]@<af_unix path | fd:N>[#token]`. Returns an empty vector if the
     * variable is not set.
     *
     * @param node The node to use
     * @return The started transports
     */
    static std::vector<RR_SHARED_PTR<ManagedTransport> > CreateFromEnvironment(
        const RR_SHARED_PTR<RobotRaconteurNode>& node);

    /**
     * @brief Parse a `ROBOTRACONTEUR_MANAGED_BROKERS` value without creating transports
     *
     * Each returned map has keys `schemes` (comma separated), `address` or `fd`, and
     * optionally `token`.
     */
    static std::vector<std::map<std::string, std::string> > ParseBrokersEnvironment(const std::string& value);

    // Transport interface

    RR_OVIRTUAL bool IsServer() const RR_OVERRIDE;
    RR_OVIRTUAL bool IsClient() const RR_OVERRIDE;
    RR_OVIRTUAL std::string GetUrlSchemeString() const RR_OVERRIDE;
    RR_OVIRTUAL std::vector<std::string> GetServerListenUrls() RR_OVERRIDE;
    RR_OVIRTUAL bool CanConnectService(boost::string_ref url) RR_OVERRIDE;
    RR_OVIRTUAL RR_SHARED_PTR<ITransportConnection> CreateTransportConnection(
        boost::string_ref url, const RR_SHARED_PTR<Endpoint>& e) RR_OVERRIDE;
    RR_OVIRTUAL void AsyncCreateTransportConnection(
        boost::string_ref url, const RR_SHARED_PTR<Endpoint>& e,
        boost::function<void(const RR_SHARED_PTR<ITransportConnection>&,
                             const RR_SHARED_PTR<RobotRaconteurException>&)>& handler) RR_OVERRIDE;
    RR_OVIRTUAL void CloseTransportConnection(const RR_SHARED_PTR<Endpoint>& e) RR_OVERRIDE;
    RR_OVIRTUAL void SendMessage(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE;
    RR_OVIRTUAL void AsyncSendMessage(
        const RR_INTRUSIVE_PTR<Message>& m,
        const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler) RR_OVERRIDE;
    RR_OVIRTUAL void MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE;
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE;
    RR_OVIRTUAL void Close() RR_OVERRIDE;
    RR_OVIRTUAL void PeriodicCleanupTask() RR_OVERRIDE;
    RR_OVIRTUAL uint32_t TransportCapability(boost::string_ref name) RR_OVERRIDE;
    RR_OVIRTUAL void AsyncGetDetectedNodes(
        const std::vector<std::string>& schemes,
        const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler,
        int32_t timeout = RR_TIMEOUT_INFINITE) RR_OVERRIDE;

  protected:
    RR_OVIRTUAL void LocalNodeServicesChanged() RR_OVERRIDE;

  private:
    friend class detail::ManagedTransportImpl;
    RR_SHARED_PTR<detail::ManagedTransportImpl> impl;
};

#ifndef ROBOTRACONTEUR_NO_CXX11_TEMPLATE_ALIASES
/** @brief Convenience alias for ManagedTransport shared_ptr */
using ManagedTransportPtr = RR_SHARED_PTR<ManagedTransport>;
#endif

} // namespace RobotRaconteur
