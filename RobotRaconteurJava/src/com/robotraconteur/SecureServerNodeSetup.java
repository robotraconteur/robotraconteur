package com.robotraconteur;

/**
 * Initializes the {@link RobotRaconteurNode} singleton to the default configuration for a
 * secure server and client node.
 *
 * <p>{@code SecureServerNodeSetup} is a subclass of {@link RobotRaconteurNodeSetup} providing the default
 * configuration for a secure node that is used as a server to accept incoming client connections and to initiate
 * client connections. {@code SecureServerNodeSetup} is identical to {@link ServerNodeSetup}, except that it requires
 * TLS for all network communication. Call {@link #finalize()} to shut down the node when it is no longer needed.</p>
 *
 * <p>{@code SecureServerNodeSetup} requires a NodeName, and a TCP port if {@link LocalTransport} and
 * {@link TcpTransport} are enabled (default behavior).</p>
 *
 * <p>String table and {@link HardwareTransport} are disabled by default. They can be enabled using command line
 * options.</p>
 *
 * <p>By default, the configuration will do the following:</p>
 * <ol>
 * <li>Configure the logging level from the environmental variable or command line options. Defaults to
 * {@code INFO} if not specified.</li>
 * <li>Configure the tap if specified in command line options.</li>
 * <li>Start {@link LocalTransport} (default enabled). Configure the node to use the specified NodeName, and load the
 * NodeID from the filesystem based on the NodeName. The NodeID will be automatically generated if not previously
 * used. If the "public" option is set, the transport will listen for all local users (default disabled). Start the
 * LocalTransport server to listen for incoming connections with the specified NodeName and NodeID. Start
 * LocalTransport discovery announce and listening (default enabled). Disable Message Format Version 4 (default
 * enabled) and/or String Table (default disabled) if specified on the command line.</li>
 * <li>Start {@link TcpTransport} (default enabled). Start the TcpTransport server to listen for incoming connections
 * on the specified port or using the port sharer (default enabled using specified port). Disable Message Format
 * Version 4 (default enabled) and/or String Table (default disabled) if specified in flags or command line. Start
 * TcpTransport discovery announce and listening (default enabled). Load the TLS certificate and set it if TLS is
 * specified on the command line (default enabled, required). Process WebSocket origin command line options.</li>
 * <li>Start {@link HardwareTransport} (default disabled).</li>
 * <li>Start {@link IntraTransport} (default enabled). Enable the IntraTransport server to listen for incoming
 * clients (default enabled).</li>
 * <li>Disable timeouts if specified in flags or command line (default timeouts normal).</li>
 * </ol>
 *
 * <p>Most users will not need to be concerned with these details, and can simply use the default
 * configuration.</p>
 */
public class SecureServerNodeSetup extends RobotRaconteurNodeSetup
{
    /**
     * Construct a new {@code SecureServerNodeSetup} with the specified flags, without command line options.
     *
     * @param node_name The node name for LocalTransport and RobotRaconteurNode
     * @param tcp_port The port to listen on for TcpTransport
     * @param flags The node configuration flags. Use the {@code swigValue()} of {@link RobotRaconteurNodeSetupFlags}
     *     values, combined using bitwise or.
     */
    public SecureServerNodeSetup(String node_name, int tcp_port, int flags)
    {
        super(node_name, tcp_port, flags);
    }

    /**
     * Construct a new {@code SecureServerNodeSetup} with default flags, without command line options.
     *
     * <p>Uses the {@code RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT} flags.</p>
     *
     * @param node_name The node name for LocalTransport and RobotRaconteurNode
     * @param tcp_port The port to listen on for TcpTransport
     */
    public SecureServerNodeSetup(String node_name, int tcp_port)
    {
        super(node_name, tcp_port,
              RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT.swigValue());
    }

    /**
     * Construct a new {@code SecureServerNodeSetup} with default flags and TCP port 0, without command line options.
     *
     * <p>Same as {@link #SecureServerNodeSetup(String, int)} with {@code tcp_port} set to 0.</p>
     *
     * @param node_name The node name for LocalTransport and RobotRaconteurNode
     */
    public SecureServerNodeSetup(String node_name)
    {
        super(node_name, 0,
              RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT.swigValue());
    }

    /**
     * Construct a new {@code SecureServerNodeSetup} with command line options.
     *
     * <p>Uses the {@code RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT} flags, and allows the options in
     * {@code RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT_ALLOWED_OVERRIDE} to be overridden by
     * the command line.</p>
     *
     * @param node_name The node name for LocalTransport and RobotRaconteurNode
     * @param tcp_port The port to listen on for TcpTransport
     * @param args The command line arguments
     */
    public SecureServerNodeSetup(String node_name, int tcp_port, String[] args)
    {
        super(node_name, tcp_port,
              RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT.swigValue(),
              RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SECURE_SERVER_DEFAULT_ALLOWED_OVERRIDE
                  .swigValue(),
              args);
    }
}
