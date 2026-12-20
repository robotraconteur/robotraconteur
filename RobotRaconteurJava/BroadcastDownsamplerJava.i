%typemap("javacode") RobotRaconteur::BroadcastDownsampler
%{
    /**
     * Adds a pipe broadcaster to the downsampler.
     *
     * <p>It is recommended that this method be called from
     * {@code IRRServiceObject.rRInitServiceObject()}, which the node calls when a service object is
     * initialized.</p>
     *
     * @param <T> the packet type of the pipe
     * @param broadcaster the pipe broadcaster to add
     */
    public <T> void addPipeBroadcaster(PipeBroadcaster<T> broadcaster)
    {
        _AddPipeBroadcaster(broadcaster.innerpipe);
    }

    /**
     * Adds a wire broadcaster to the downsampler.
     *
     * <p>It is recommended that this method be called from
     * {@code IRRServiceObject.rRInitServiceObject()}, which the node calls when a service object is
     * initialized.</p>
     *
     * @param <T> the value type of the wire
     * @param broadcaster the wire broadcaster to add
     */
    public <T> void addWireBroadcaster(WireBroadcaster<T> broadcaster)
    {
        _AddWireBroadcaster(broadcaster.innerwire);
    }

    /**
     * Constructs a new downsampler with a default downsample of 0.
     *
     * @param context the service context
     */
    public BroadcastDownsampler(ServerContext context)
    {
        this();
        _Init(context);
    }

    /**
     * Constructs a new downsampler.
     *
     * @param context the service context
     * @param default_downsample the default downsample. Usually set to 0.
     */
    public BroadcastDownsampler(ServerContext context, int default_downsample)
    {
        this();
        _Init(context,default_downsample);
    }

%}

%javamethodmodifiers RobotRaconteur::BroadcastDownsampler::BroadcastDownsampler "private"

%rename(_Init) RobotRaconteur::BroadcastDownsampler::Init;

%include "BroadcastDownsampler.i"
