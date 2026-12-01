package com.robotraconteur;

/**
 * Abstract base class for synchronous generators.
 *
 * <p>Services return generators from function members that use the generator container type. Extend
 * this class to implement {@link Generator3}, providing only the synchronous {@code next()},
 * {@code abort()} and {@code close()} methods. The asynchronous methods are implemented by calling
 * the synchronous methods and invoking the handler immediately. See {@link Generator3} for more
 * information on generators.</p>
 *
 * @param <ParamType> the type of the parameter passed to {@code next()} and {@code asyncNext()}
 */
public abstract class SyncGenerator3<ParamType> implements Generator3<ParamType>
{
    /**
     * Abort the generator.
     *
     * <p>Aborts and destroys the generator. This is assumed to be an error condition.
     * {@code next()} should throw {@code OperationAbortedException} if called after abort. Any
     * ongoing operations should be terminated with an error condition, for example a moving robot
     * should be immediately halted.</p>
     */
    public abstract void abort();
    /**
     * Advance the generator.
     *
     * <p>Advances the generator, passing a parameter to the generator. This version of the
     * generator does not return a value. Throws {@code StopIterationException} if the generator
     * does not accept any more values.</p>
     *
     * @param param parameter to pass to the generator
     */
    public abstract void next(ParamType param);

    /**
     * Asynchronously abort the generator.
     *
     * <p>Same as {@code abort()}, but async. This implementation calls {@code abort()} and invokes
     * the handler before returning; the timeout is ignored.</p>
     *
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncAbort(Action1<RuntimeException> handler, int timeout)
    {
        try
        {
            abort();
            handler.action(null);
        }
        catch (RuntimeException e)
        {
            handler.action(e);
            return;
        }
        return;
    }

    /**
     * Asynchronously close the generator.
     *
     * <p>Same as {@code close()}, but async. This implementation calls {@code close()} and invokes
     * the handler before returning; the timeout is ignored.</p>
     *
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncClose(Action1<RuntimeException> handler, int timeout)
    {
        try
        {
            close();
            handler.action(null);
        }
        catch (RuntimeException e)
        {
            handler.action(e);
            return;
        }
        return;
    }

    /**
     * Asynchronously advance the generator.
     *
     * <p>Same as {@code next(param)}, but async. This implementation calls {@code next(param)} and
     * invokes the handler before returning; the timeout is ignored. The handler receives
     * {@code null} on success, or the exception on failure.</p>
     *
     * @param param parameter to pass to the generator
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncNext(ParamType param, Action1<RuntimeException> handler, int timeout)
    {
        try
        {
            next(param);
            handler.action(null);
        }
        catch (RuntimeException e)
        {
            handler.action(e);
            return;
        }
        return;
    }
}
