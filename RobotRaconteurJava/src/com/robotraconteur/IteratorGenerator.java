package com.robotraconteur;

import java.util.Iterator;

/**
 * Generator that returns the values of a {@link java.util.Iterator}.
 *
 * <p>Wraps a Java iterator in a {@link Generator2}, so that a service can return a sequence of
 * values from a function member returning a generator. {@link #next()} returns the next element of
 * the iterator, and throws {@code StopIterationException} once the iterator is exhausted or the
 * generator has been closed.</p>
 *
 * @param <T> the type of value returned by the generator
 */
public class IteratorGenerator<T> extends SyncGenerator2<T>
{
    boolean aborted = false;
    boolean closed = false;
    Iterator<T> enumerator;

    /**
     * Construct an IteratorGenerator.
     *
     * @param enumerator the iterator providing the values to return
     */
    public IteratorGenerator(Iterator<T> enumerator)
    {
        this.enumerator = enumerator;
    }

    /**
     * Abort the generator.
     *
     * <p>Subsequent calls to {@link #next()} throw {@code OperationAbortedException}.</p>
     */
    public synchronized void abort()
    {
        aborted = true;
    }

    /**
     * Close the generator.
     *
     * <p>Subsequent calls to {@link #next()} throw {@code StopIterationException}.</p>
     */
    public synchronized void close()
    {
        closed = true;
    }

    /**
     * Return the next value from the iterator.
     *
     * <p>Throws {@code OperationAbortedException} if the generator has been aborted, and
     * {@code StopIterationException} if the generator has been closed or the iterator has no more
     * elements.</p>
     *
     * @return the next value
     */
    public synchronized T next()
    {
        if (aborted)
            throw new OperationAbortedException("Generator aborted");
        if (closed)
            throw new StopIterationException("");
        if (!enumerator.hasNext())
            throw new StopIterationException("");
        return enumerator.next();
    }
}
