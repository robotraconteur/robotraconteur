package com.robotraconteur;

import java.util.ArrayList;

/**
 * Setup a node using specified options and manage the node lifecycle.
 *
 * <p>{@code RobotRaconteurNodeSetup} and its subclasses {@link ClientNodeSetup}, {@link ServerNodeSetup}, and
 * {@link SecureServerNodeSetup} are designed to help configure nodes and manage node lifecycles. The node setup
 * classes configure the singleton {@link RobotRaconteurNode} ({@code RobotRaconteurNode.s()}) on construction, and
 * shut down the node when {@link #finalize()} is called. Call {@link #finalize()} explicitly before the program exits,
 * typically in a {@code finally} block.</p>
 *
 * <p>The node setup classes execute the following operations to configure the node:</p>
 * <ol>
 * <li>Set log level and tap options from flags, command line options, or environmental variables</li>
 * <li>Initialize transports using the specified flags or command line options</li>
 * <li>Configure timeouts</li>
 * </ol>
 *
 * <p>See the Robot Raconteur documentation for more information on the available command line options.</p>
 *
 * <p>The logging level is configured using the environmental variable {@code ROBOTRACONTEUR_LOG_LEVEL} or the
 * command line option {@code --robotraconteur-log-level}.</p>
 *
 * <p>The node setup classes optionally initialize {@link LocalTransport}, {@link TcpTransport},
 * {@link HardwareTransport}, and/or {@link IntraTransport}, depending on the flags in
 * {@link RobotRaconteurNodeSetupFlags}.</p>
 *
 * <p>{@code LocalTransport.startServerAsNodeName()} or {@code LocalTransport.startClientAsNodeName()} are used to
 * load the NodeID. See {@link LocalTransport} for more information on this procedure.</p>
 */
public class RobotRaconteurNodeSetup
{

    WrappedRobotRaconteurNodeSetup setup;
    TcpTransport tcp_transport;
    LocalTransport local_transport;
    HardwareTransport hardware_transport;
    IntraTransport intra_transport;
    CommandLineConfigParser config;

    /**
     * Construct a new {@code RobotRaconteurNodeSetup} with the specified NodeName, TCP port, and flags.
     *
     * <p>Construct the node setup and configure the singleton node. Use this overload if no command line options are
     * provided.</p>
     *
     * @param node_name The NodeName
     * @param tcp_port The port to listen for incoming TCP clients
     * @param flags The configuration flags. Use the {@code swigValue()} of {@link RobotRaconteurNodeSetupFlags}
     *     values, combined using bitwise or.
     */
    public RobotRaconteurNodeSetup(String node_name, int tcp_port, int flags)
    {
        setup = new WrappedRobotRaconteurNodeSetup(RobotRaconteurNode.s(), node_name, tcp_port, flags);
        tcp_transport = setup.getTcpTransport();
        local_transport = setup.getLocalTransport();
        hardware_transport = setup.getHardwareTransport();
        intra_transport = setup.getIntraTransport();
        config = setup.getCommandLineConfig();
    }

    /**
     * Construct a new {@code RobotRaconteurNodeSetup} with the specified NodeName, TCP port, flags, and command line
     * options.
     *
     * <p>Construct the node setup and configure the singleton node. Use this overload if command line options are
     * provided.</p>
     *
     * @param node_name The NodeName
     * @param tcp_port The port to listen for incoming TCP clients
     * @param flags The configuration flags. Use the {@code swigValue()} of {@link RobotRaconteurNodeSetupFlags}
     *     values, combined using bitwise or.
     * @param allowed_overrides The flags that are allowed to be overridden by command line options
     * @param args The command line arguments
     */
    public RobotRaconteurNodeSetup(String node_name, int tcp_port, int flags, int allowed_overrides, String[] args)
    {
        setup = new WrappedRobotRaconteurNodeSetup(RobotRaconteurNode.s(), node_name, tcp_port, flags,
                                                   allowed_overrides, new vectorstring(args));
        tcp_transport = setup.getTcpTransport();
        local_transport = setup.getLocalTransport();
        hardware_transport = setup.getHardwareTransport();
        intra_transport = setup.getIntraTransport();
        config = setup.getCommandLineConfig();
    }

    /**
     * Construct a new {@code RobotRaconteurNodeSetup} using a command line parser object.
     *
     * @param config The command line config parser object
     */
    public RobotRaconteurNodeSetup(CommandLineConfigParser config)
    {
        setup = new WrappedRobotRaconteurNodeSetup(RobotRaconteurNode.s(), config);
        tcp_transport = setup.getTcpTransport();
        local_transport = setup.getLocalTransport();
        hardware_transport = setup.getHardwareTransport();
        intra_transport = setup.getIntraTransport();
        config = setup.getCommandLineConfig();
    }

    /**
     * Get the {@link TcpTransport}.
     *
     * <p>Will be {@code null} if TcpTransport is not specified in the flags.</p>
     *
     * @return The TCP transport, or {@code null}
     */
    public TcpTransport getTcpTransport()
    {
        return tcp_transport;
    }

    /**
     * Get the {@link LocalTransport}.
     *
     * <p>Will be {@code null} if LocalTransport is not specified in the flags.</p>
     *
     * @return The local transport, or {@code null}
     */
    public LocalTransport getLocalTransport()
    {
        return local_transport;
    }

    /**
     * Get the {@link HardwareTransport}.
     *
     * <p>Will be {@code null} if HardwareTransport is not specified in the flags. The hardware transport is not
     * enabled by default.</p>
     *
     * @return The hardware transport, or {@code null}
     */
    public HardwareTransport getHardwareTransport()
    {
        return hardware_transport;
    }

    /**
     * Get the command line config parser object used to configure the node.
     *
     * @return The command line config parser
     */
    public CommandLineConfigParser getCommandLineConfig()
    {
        return config;
    }

    /**
     * Release the node from lifecycle management.
     *
     * <p>If called, the node will not be shut down when {@link #finalize()} is called.</p>
     */
    public void releaseNode()
    {
        if (setup == null)
            return;
        setup.releaseNode();
    }

    /**
     * Shut down the node and release the node setup.
     *
     * <p>Shuts down the node unless {@link #releaseNode()} has been called. Call this explicitly when the node is
     * no longer needed, typically in a {@code finally} block. Calling it more than once has no further effect.</p>
     */
    @Override public void finalize()
    {
        WrappedRobotRaconteurNodeSetup s = null;

        synchronized (this)
        {
            if (setup == null)
            {
                return;
            }
            s = setup;
            setup = null;
        }

        if (s != null)
        {
            s.finalize();
        }
    }
}
