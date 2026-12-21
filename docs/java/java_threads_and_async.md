# Java Multithreading and Asynchronous Operations

## Threading

The Robot Raconteur library is multithreaded. The native Core library runs a thread pool that handles network
events, timers, and incoming requests. Calls into Java, such as service member calls, event listeners, callback
functions, wire and pipe listeners, and asynchronous handlers, are made from threads in this pool. The thread pool
size can be read and changed with `RobotRaconteurNode.s().getThreadPoolCount()` and
`RobotRaconteurNode.s().setThreadPoolCount()`.

Because of this, members and handlers may be called at the same time from different threads. Shared data must be
protected, for example with `synchronized` methods or blocks, or with the classes in `java.util.concurrent`. In
general, assume that every member of a service object can be called concurrently. The examples use `synchronized`
methods for this purpose.

Handlers should return quickly. A handler that blocks for a long time holds a thread of the pool, and if all threads
are blocked the node cannot process messages. Long-running work should be moved to a separate thread, or queued
with `RobotRaconteurNode.s().postToThreadPool(Action)`.

## Asynchronous Operations

Robot Raconteur operations can be synchronous or asynchronous. A synchronous operation blocks the calling thread
until the result is ready or an error occurs. For a networking library much of that time is spent waiting for the
network or for the remote node, so each operation in progress holds a thread. An asynchronous operation starts the
operation, returns immediately, and calls a handler when the operation is complete. The calling thread can continue
with other work.

Robot Raconteur provides synchronous and asynchronous versions of most operations. Asynchronous methods start with
`async` for library methods, for example `RobotRaconteurNode.asyncConnectService()`, and with `async_` for the
members of generated object interfaces, for example `async_get_my_property()`.

In Java, handlers are objects implementing the [Action](../Action.html), [Action1](../Action1.html),
[Action2](../Action2.html), ... interfaces, and the last parameter is usually a timeout in milliseconds.
`RobotRaconteurNode.RR_TIMEOUT_INFINITE` (`-1`) means no timeout. The common handler forms are:

| Handler type | Used for |
| ---          | ---      |
| `Action2<T, RuntimeException>` | An operation that returns a value of type `T`, or an exception |
| `Action1<RuntimeException>` | An operation that returns no value, or an exception |
| `Action1<T>` | An operation that returns a value and cannot fail, for example `asyncFindServiceByType()` |
| `Action` | An operation with no return value and no exception, for example `asyncDisconnectService()` |

If the operation succeeds, the exception parameter is `null`. If it fails, the exception is not `null` (usually a
subclass of [RobotRaconteurException](../RobotRaconteurException.html)), and the return value should not be used.
Primitive return types are boxed, so a `double` result is passed as `Double`.

Each of these interfaces has a single method (`action()`), so a Java 8 lambda expression can be used as the
handler. An anonymous or named class implementing the interface works too, and is used by the examples in the
repository.

The following example calls an asynchronous function that returns a `String`:

```java
public class MyClass
{
    final Object this_lock = new Object();
    String last_result;

    public void call_some_function(async_MyObject c)
    {
        c.async_some_function(10, 20, (ret, err) -> {
            if (err != null)
            {
                // Handle the exception here
                System.out.println("An exception occurred: " + err.getMessage());
                return;
            }

            // Do some work with the result
            synchronized (this_lock)
            {
                last_result = ret;
            }
        }, 5000);
    }
}
```

Since the handler runs later on a pool thread, the method that started the operation has already returned and
released any locks it held, so the handler can take the same lock without deadlocking.

A sequence of asynchronous operations is written by starting the next operation in the handler of the previous one.
See the `TestAsync` classes in `test/java/test/com/robotraconteur/javatest/ServiceTestClient.java` in the repository
for a long chain of asynchronous calls covering connection, properties, functions, objrefs, pipes, wires, locks, and
disconnection.

To wait for an asynchronous result in a thread that is not a pool thread, use the standard Java tools, for example
`java.util.concurrent.CompletableFuture`:

```java
CompletableFuture<Object> f = new CompletableFuture<Object>();
RobotRaconteurNode.s().asyncConnectService(url, null, null, null, null, (obj, err) -> {
    if (err != null)
    {
        f.completeExceptionally(err);
    }
    else
    {
        f.complete(obj);
    }
}, 5000);

MyObject c = (MyObject)f.get(); // throws ExecutionException if the connection failed
```

## Unhandled Exceptions

Exceptions thrown by handlers and listeners that are called from the thread pool cannot be passed back to the code
that started the operation. A handler for these exceptions can be set with
`RobotRaconteurNode.s().setExceptionHandler(Action1<RuntimeException>)`. Pass `null` to remove the handler.

## Timers and Rates

`RobotRaconteurNode.s().createTimer(int period, Action1<TimerEvent> handler)` creates a [Timer](../Timer.html) that
calls the handler from the thread pool every `period` milliseconds. Pass `true` as a third parameter for a one-shot
timer. The timer must be started with `start()`, and can be stopped with `stop()` or `tryStop()`. The handler
receives a [TimerEvent](../TimerEvent.html).

```java
Timer timer = RobotRaconteurNode.s().createTimer(250, (ev) -> {
    // Called every 250 ms
});
timer.start();
```

`RobotRaconteurNode.s().createRate(double frequency)` returns a [Rate](../Rate.html), which is used to run a loop at a
fixed frequency by calling `sleep()` once per iteration. `RobotRaconteurNode.s().sleep(int milliseconds)` sleeps the
current thread.

## Single Thread Operation

The C++ library can run the node in a single thread using a user-supplied `boost::asio::io_context`. This is
**not available in Java**. The Java library always uses the native thread pool.
