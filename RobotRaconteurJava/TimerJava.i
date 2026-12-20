// cSpell: ignore sphandler

%typemap(javaclassmodifiers) WallTimer_initstruct "class";

%inline {
struct WallTimer_initstruct
{
	RobotRaconteur::AsyncTimerEventReturnDirector* handler;
	int32_t id;
};

}

%typemap("javacode") RobotRaconteur::WallTimer
%{
	/**
	 * Constructs a timer that uses the singleton node.
	 *
	 * <p>{@link RobotRaconteurNode#createTimer(int, Action1, boolean)} is normally used to create
	 * timers instead of this constructor. {@code start()} must be called after the timer is
	 * created.</p>
	 *
	 * @param period the period of the timer in milliseconds
	 * @param handler the handler to call when the timer expires
	 * @param oneshot {@code true} for a one-shot timer, {@code false} for a repeating timer
	 */
	public WallTimer(int period, Action1<TimerEvent> handler, boolean oneshot)
	{
             this(period,oneshot,null,attachHandler(handler));




        }

	/**
	 * Constructs a timer that uses the specified node.
	 *
	 * <p>{@link RobotRaconteurNode#createTimer(int, Action1, boolean)} is normally used to create
	 * timers instead of this constructor. {@code start()} must be called after the timer is
	 * created.</p>
	 *
	 * @param period the period of the timer in milliseconds
	 * @param handler the handler to call when the timer expires
	 * @param oneshot {@code true} for a one-shot timer, {@code false} for a repeating timer
	 * @param node the node to use for the timer, or {@code null} for the singleton node
	 */
	public WallTimer(int period, Action1<TimerEvent> handler, boolean oneshot, RobotRaconteurNode node)
	{
            this(period,oneshot,node,attachHandler(handler));




        }

        private static WallTimer_initstruct attachHandler(Action1<TimerEvent> handler)
        {
            WallTimer_initstruct s = new WallTimer_initstruct();
            AsyncTimerEventReturnDirectorImpl h=new AsyncTimerEventReturnDirectorImpl(handler);
            s.setHandler(h);
            s.setId(RRObjectHeap.addObject(h));
            return s;
        }
%}

%include "Timer.i"



%extend RobotRaconteur::WallTimer
{

%javamethodmodifiers WallTimer "";

WallTimer(const boost::posix_time::time_duration& period, bool oneshot, const boost::shared_ptr<RobotRaconteur::RobotRaconteurNode>& node, WallTimer_initstruct init )
{
	boost::shared_ptr<AsyncTimerEventReturnDirector> sphandler(init.handler,boost::bind(&ReleaseDirector<AsyncTimerEventReturnDirector>,RR_BOOST_PLACEHOLDERS(_1),init.id));
	return new WallTimer(period,boost::bind(&TimerHandlerFunc,RR_BOOST_PLACEHOLDERS(_1),sphandler),oneshot,node);
}
}
