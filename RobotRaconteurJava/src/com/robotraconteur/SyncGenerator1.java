package com.robotraconteur;

/**
 * Abstract base class for synchronous generators.
 *
 * <p>Services return generators from function members that use the generator container type. Extend
 * this class to implement {@link Generator1}, providing only the synchronous {@code next()},
 * {@code abort()} and {@code close()} methods. The asynchronous methods are implemented by calling
 * the synchronous methods and invoking the handler immediately. See {@link Generator1} for more
 * information on generators.</p>
 *
 * @param <ReturnType> the type of value returned by {@code next()} and {@code asyncNext()}
 * @param <ParamType> the type of the parameter passed to {@code next()} and {@code asyncNext()}
 */
public abstract class SyncGenerator1<ReturnType, ParamType> implements Generator1<ReturnType, ParamType>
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
     * <p>Advances the generator to retrieve the next value. This version of the generator includes
     * passing a parameter to the generator. Throws {@code StopIterationException} if there are no
     * more values.</p>
     *
     * @param param parameter to pass to the generator
     * @return return value from the generator
     */
    public abstract ReturnType next(ParamType param);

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
     * invokes the handler before returning; the timeout is ignored. The handler receives the return
     * value and {@code null}, or {@code null} and the exception on failure.
     * {@code StopIterationException} is passed to the handler if there are no more values.</p>
     *
     * @param param parameter to pass to the generator
     * @param handler a handler function receiving the return value, or an exception if the operation
     *        failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncNext(ParamType param, Action2<ReturnType, RuntimeException> handler, int timeout)
    {
        try
        {
            ReturnType r = next(param);
            handler.action(r, null);
        }
        catch (RuntimeException e)
        {
            handler.action(null, e);
            return;
        }
        return;
    }
}
