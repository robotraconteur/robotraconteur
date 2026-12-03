package com.robotraconteur;

import java.util.ArrayList;
import java.util.List;

/**
 * Abstract base class for synchronous generators.
 *
 * <p>Services return generators from function members that use the generator container type. Extend
 * this class to implement {@link Generator2}, providing only the synchronous {@code next()},
 * {@code abort()} and {@code close()} methods. The asynchronous methods are implemented by calling
 * the synchronous methods and invoking the handler immediately. See {@link Generator2} for more
 * information on generators.</p>
 *
 * @param <ReturnType> the type of value returned by {@code next()} and {@code asyncNext()}
 */
public abstract class SyncGenerator2<ReturnType> implements Generator2<ReturnType>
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
     * <p>Advances the generator to retrieve the next value. This version of the generator does not
     * include passing a parameter to the generator. Throws {@code StopIterationException} if there
     * are no more values.</p>
     *
     * @return return value from the generator
     */
    public abstract ReturnType next();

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
     * <p>Same as {@code next()}, but async. This implementation calls {@code next()} and invokes
     * the handler before returning; the timeout is ignored. The handler receives the return value
     * and {@code null}, or {@code null} and the exception on failure.
     * {@code StopIterationException} is passed to the handler if there are no more values.</p>
     *
     * @param handler a handler function receiving the return value, or an exception if the operation
     *        failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncNext(Action2<ReturnType, RuntimeException> handler, int timeout)
    {
        try
        {
            ReturnType r = next();
            handler.action(r, null);
        }
        catch (RuntimeException e)
        {
            handler.action(null, e);
            return;
        }
        return;
    }

    /**
     * Retrieve all remaining values from the generator.
     *
     * <p>Calls {@code next()} repeatedly until {@code StopIterationException} is thrown, and
     * returns the values in a list. Use only with generators that return a finite number of
     * values.</p>
     *
     * @return list of all remaining values
     */
    public List<ReturnType> nextAll()
    {
        ArrayList<ReturnType> o = new ArrayList<ReturnType>();
        try
        {
            while (true)
            {
                o.add(next());
            }
        }
        catch (StopIterationException e)
        {}
        return o;
    }
}
