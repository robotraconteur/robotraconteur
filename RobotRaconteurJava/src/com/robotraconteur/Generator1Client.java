package com.robotraconteur;

import com.robotraconteur.ServiceStub.AsyncRequestDirectorImpl;

/**
 * Client side implementation of a Robot Raconteur generator.
 *
 * <p>This is the client-side implementation returned by the generated stub when calling a function
 * member that returns a generator. Calls are forwarded to the service. See {@link Generator1} for
 * more information on generators.</p>
 *
 * @param <ReturnType> the type of value returned by {@code next()} and {@code asyncNext()}
 * @param <ParamType> the type of the parameter passed to {@code next()} and {@code asyncNext()}
 */
public class Generator1Client<ReturnType, ParamType> implements Generator1<ReturnType, ParamType>
{
    /**
     * Internal use only. The wrapped native generator client.
     */
    protected WrappedGeneratorClient inner_gen;

    /**
     * Internal use only; called by generated code.
     *
     * @param inner_gen the wrapped generator client
     */
    public Generator1Client(WrappedGeneratorClient inner_gen)
    {
        this.inner_gen = inner_gen;
    }

    /**
     * Advance the generator.
     *
     * <p>Advances the generator to retrieve the next value. This version of the generator includes
     * passing a parameter to the generator. Throws {@code StopIterationException} if there are no
     * more values.</p>
     *
     * @param param parameter to pass to the generator
     * @return return value from the generator
     */
    public ReturnType next(ParamType param)
    {
        Object param1 = RobotRaconteurNode.s().packVarType(param);
        try
        {

            MessageElement m = new MessageElement("parameter", param1);
            MessageElement m2 = null;
            try
            {
                m2 = inner_gen.next(m);
                return (ReturnType)RobotRaconteurNode.s().unpackVarType(m2);
            }
            finally
            {
                m.finalize();
                if (m2 != null)
                    m2.finalize();
            }
        }
        finally
        {
            if (param1 instanceof MessageElementData)
            {
                ((MessageElementData)param1).finalize();
            }
        }
    }
    /**
     * Asynchronously advance the generator.
     *
     * <p>Same as {@code next(param)}, but async. The handler receives the return value and
     * {@code null}, or {@code null} and the exception on failure. {@code StopIterationException} is
     * passed to the handler if there are no more values.</p>
     *
     * @param param parameter to pass to the generator
     * @param handler a handler function receiving the return value, or an exception if the operation
     *        failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncNext(ParamType param, Action2<ReturnType, RuntimeException> handler, int timeout)
    {
        Object param1 = RobotRaconteurNode.s().packVarType(param);
        try
        {
            MessageElement m = new MessageElement("parameter", param1);
            try
            {
                AsyncRequestDirectorImpl d = new AsyncRequestDirectorImpl(new endAsyncNext(), handler);
                int id = RRObjectHeap.addObject(d);
                inner_gen.asyncNext(m, timeout, d, id);
            }
            finally
            {
                m.finalize();
            }
        }
        finally
        {
            if (param1 instanceof MessageElementData)
            {
                ((MessageElementData)param1).finalize();
            }
        }
    }

    /**
     * Internal use only. Completion handler for asynchronous next operations.
     */
    protected class endAsyncNext implements Action3<MessageElement, RuntimeException, Object>
    {
        /**
         * Internal use only.
         *
         * @param m the returned message element
         * @param err the error, or {@code null}
         * @param p the user handler
         */
        public void action(MessageElement m, RuntimeException err, Object p)
        {
            Action2<ReturnType, RuntimeException> h = (Action2<ReturnType, RuntimeException>)p;
            if (err != null)
            {
                h.action(null, err);
                return;
            }

            ReturnType r;
            try
            {
                r = (ReturnType)RobotRaconteurNode.s().unpackVarType(m);
            }
            catch (RuntimeException e)
            {
                // An unpack error must complete the call, not escape the director
                h.action(null, e);
                return;
            }
            h.action(r, null);
        }
    }

    /**
     * Abort the generator.
     *
     * <p>Aborts and destroys the generator. This is assumed to be an error condition.
     * {@code next()} should throw {@code OperationAbortedException} if called after abort. Any
     * ongoing operations should be terminated with an error condition, for example a moving robot
     * should be immediately halted.</p>
     */
    public void abort()
    {
        inner_gen.abort();
    }
    /**
     * Asynchronously abort the generator.
     *
     * <p>Same as {@code abort()}, but async.</p>
     *
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncAbort(Action1<RuntimeException> handler, int timeout)
    {
        AsyncVoidReturnDirectorImpl h = new AsyncVoidReturnDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
        inner_gen.asyncAbort(timeout, h, id);
    }

    /**
     * Close the generator.
     *
     * <p>Closes the generator. Closing the generator terminates iteration and destroys the
     * generator. This operation cleanly closes the generator, and is not considered to be an error
     * condition. {@code next()} should throw {@code StopIterationException} if called after
     * close.</p>
     */
    public void close()
    {
        inner_gen.close();
    }
    /**
     * Asynchronously close the generator.
     *
     * <p>Same as {@code close()}, but async.</p>
     *
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncClose(Action1<RuntimeException> handler, int timeout)
    {
        AsyncVoidReturnDirectorImpl h = new AsyncVoidReturnDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
        inner_gen.asyncClose(timeout, h, id);
    }
}
