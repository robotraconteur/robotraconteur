package com.robotraconteur;

import java.util.List;

/**
 * Generator type for use with generator functions, with return.
 *
 * <p>Generators are used with generator functions to implement simple coroutines. They are returned
 * by function members with a parameter and/or return marked with the generator container type. Robot
 * Raconteur generators are modeled on Python generators, and are intended to be used in two
 * scenarios:</p>
 * <ol>
 * <li>Transferring large parameter values or return values that would be over the message transfer
 * limit (typically around 10 MB).</li>
 * <li>Long running operations that return updates or require periodic input. Generators are used to
 * implement functionality similar to "actions" in ROS.</li>
 * </ol>
 *
 * <p>Generators are a generalization of iterators, where a value is returned every time the
 * iterator is advanced until there are no more values. Python and Robot Raconteur iterators add the
 * option of passing a parameter every advance, allowing for simple coroutines. The generator is
 * advanced by calling {@code next()} or {@code asyncNext()}. These functions will either return a
 * value or throw {@code StopIterationException} if there are no more values. {@code next()} and
 * {@code asyncNext()} may also throw any valid Robot Raconteur exception.</p>
 *
 * <p>Generators can be terminated with either {@code close()} or {@code abort()}. {@code close()}
 * should be used to cleanly close the generator, and is not considered an error condition.
 * {@code next()}, if called after close, should throw {@code StopIterationException}.
 * {@code abort()} is considered an error condition, and will cause any action associated with the
 * generator to be aborted as quickly as possible (ie faulting a robot). If {@code next()} is called
 * after {@code abort()}, {@code OperationAbortedException} should be thrown.</p>
 *
 * <p>Robot Raconteur clients will return a populated stub generator that calls the service.
 * Services are expected to return an implementation of this interface. The service will call
 * {@code asyncNext()}, {@code asyncAbort()} and {@code asyncClose()}. Extend {@link SyncGenerator2}
 * to implement only the synchronous {@code next()}, {@code abort()} and {@code close()}.</p>
 *
 * @param <ReturnType> the type of value returned by {@code next()} and {@code asyncNext()}
 */
public interface Generator2<ReturnType>
{
    /**
     * Advance the generator.
     *
     * <p>Advances the generator to retrieve the next value. This version of the generator does not
     * include passing a parameter to the generator. Throws {@code StopIterationException} if there
     * are no more values.</p>
     *
     * @return return value from the generator
     */
    public ReturnType next();
    /**
     * Asynchronously advance the generator.
     *
     * <p>Same as {@code next()}, but async. The handler receives the return value and {@code null},
     * or {@code null} and the exception on failure. {@code StopIterationException} is passed to the
     * handler if there are no more values.</p>
     *
     * @param handler a handler function receiving the return value, or an exception if the operation
     *        failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public void asyncNext(Action2<ReturnType, RuntimeException> handler, int timeout);
    /**
     * Abort the generator.
     *
     * <p>Aborts and destroys the generator. This is assumed to be an error condition.
     * {@code next()} should throw {@code OperationAbortedException} if called after abort. Any
     * ongoing operations should be terminated with an error condition, for example a moving robot
     * should be immediately halted.</p>
     */
    public void abort();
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
    public void asyncAbort(Action1<RuntimeException> handler, int timeout);
    /**
     * Close the generator.
     *
     * <p>Closes the generator. Closing the generator terminates iteration and destroys the
     * generator. This operation cleanly closes the generator, and is not considered to be an error
     * condition. {@code next()} should throw {@code StopIterationException} if called after
     * close.</p>
     */
    public void close();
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
    public void asyncClose(Action1<RuntimeException> handler, int timeout);
    /**
     * Retrieve all remaining values from the generator.
     *
     * <p>Calls {@code next()} repeatedly until {@code StopIterationException} is thrown, and
     * returns the values in a list. Use only with generators that return a finite number of
     * values.</p>
     *
     * @return list of all remaining values
     */
    public List<ReturnType> nextAll();
}
