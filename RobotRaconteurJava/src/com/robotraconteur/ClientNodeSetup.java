package com.robotraconteur;

/**
 * Initializes the {@link RobotRaconteurNode} singleton to the default configuration for a client only node.
 *
 * <p>{@code ClientNodeSetup} is a subclass of {@link RobotRaconteurNodeSetup} providing the default configuration
 * for a node that is used only to create outgoing client connections. Call {@link #finalize()} to shut down the node
 * when it is no longer needed.</p>
 *
 * <p>String table and {@link HardwareTransport} are disabled by default. They can be enabled using command line
 * options.</p>
 *
 * <p>By default, the configuration will do the following:</p>
 * <ol>
 * <li>Configure the logging level from the environmental variable or command line options. Defaults to
 * {@code INFO} if not specified.</li>
 * <li>Configure the tap if specified in command line options.</li>
 * <li>Start {@link LocalTransport} (default enabled). If the
 * {@code RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_START_CLIENT} flag is specified, call
 * {@code LocalTransport.startClientAsNodeName()} with the specified node name. Start LocalTransport discovery
 * listening if specified in flags or on the command line (default enabled). Disable Message Format Version 4 (default
 * enabled) and/or String Table (default disabled) if specified on the command line.</li>
 * <li>Start {@link TcpTransport} (default enabled). Disable Message Format Version 4 (default enabled) and/or String
 * Table (default disabled) if specified in flags or command line. Start TcpTransport discovery listening (default
 * enabled). Load the TLS certificate and set it if TLS is specified on the command line (default disabled). Process
 * WebSocket origin command line options.</li>
 * <li>Start {@link HardwareTransport} (default disabled).</li>
 * <li>Start {@link IntraTransport} (default enabled).</li>
 * <li>Disable timeouts if specified in flags or command line (default timeouts normal).</li>
 * </ol>
 *
 * <p>Most users will not need to be concerned with these details, and can simply use the default
 * configuration.</p>
 */
public class ClientNodeSetup extends RobotRaconteurNodeSetup
{
    /**
     * Construct a new {@code ClientNodeSetup} with the specified node name and flags, without command line options.
     *
     * @param node_name The node name to use if the {@code RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_START_CLIENT}
     *     flag is set
     * @param flags The node configuration flags. Use the {@code swigValue()} of {@link RobotRaconteurNodeSetupFlags}
     *     values, combined using bitwise or.
     */
    public ClientNodeSetup(String node_name, int flags)
    {
        super(node_name, 0, flags);
    }

    /**
     * Construct a new {@code ClientNodeSetup} with the specified node name and default flags, without command line
     * options.
     *
     * <p>Uses the {@code RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT} flags.</p>
     *
     * @param node_name The node name to use if the {@code RobotRaconteurNodeSetupFlags_LOCAL_TRANSPORT_START_CLIENT}
     *     flag is set
     */
    public ClientNodeSetup(String node_name)
    {
        super(node_name, 0, RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT.swigValue());
    }

    /**
     * Construct a new {@code ClientNodeSetup} with default options.
     *
     * <p>Uses an empty node name and the {@code RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT} flags.</p>
     */
    public ClientNodeSetup()
    {
        super("", 0, RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT.swigValue());
    }

    /**
     * Construct a new {@code ClientNodeSetup} with command line options.
     *
     * <p>Uses the {@code RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT} flags, and allows the options in
     * {@code RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT_ALLOWED_OVERRIDE} to be overridden by the command line.</p>
     *
     * @param args The command line arguments
     */
    public ClientNodeSetup(String[] args)
    {
        super("", 0, RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT.swigValue(),
              RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT_ALLOWED_OVERRIDE.swigValue(),
              args);
    }
}
