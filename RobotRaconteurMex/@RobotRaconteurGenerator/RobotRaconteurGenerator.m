function c=RobotRaconteurGenerator(objecttype,stubid)
% RobotRaconteurGenerator Generator returned from Robot Raconteur generator functions
%    Generators are used with generator functions to implement simple coroutines. They are
%    returned by function members with a parameter and/or return marked with the
%    generator container type. Robot Raconteur generators are modeled on Python generators,
%    and are intended to be used in two scenarios:
%    1. Transferring large parameter values or return values that would be over the message
%    transfer limit (typically around 10 MB, unless jumbo messages are enabled).
%    2. Long running operations that return updates or require periodic input. Generators
%    are used to implement functionality similar to "actions" in ROS.
%
%    Generators are a generalization of iterators, where a value is returned every time
%    the iterator is advanced until there are no more values. Python and Robot Raconteur iterators
%    add the option of passing a parameter every advance, allowing for simple coroutines. The
%    generator is advanced by calling the Next() or async_Next() functions. These functions
%    will either return a value or throw StopIterationException if there are no more values. Next()
%    and async_Next() may also throw any valid Robot Raconteur exception.
%
%    Generators can be terminated with either the Close() or Abort() functions. Close() should be
%    used to cleanly close the generator, and is not considered an error condition. Next(), if called
%    after close, should throw StopIterationException. Abort() is considered an error condition, and
%    will cause any action associated with the generator to be aborted as quickly as possible (i.e. faulting
%    a robot). If Next() is called after Abort(), OperationAbortedException should be thrown. async_Close()
%    and async_Abort() are also available for asynchronous operation.
%
%    The generator uses "dot" notations for its members. The following synchronous functions are available:
%
%    ret = generator.Next(param) - Advance the generator. Optional param and/or ret values.
%    res_ret = generator.TryNext(param) - Advance the generator. Optional param and/or ret values. Returns a two element cell array with success and return value.
%    generator.Close()           - Close the generator
%    generator.Abort()           - Abort the generator
%
%    The generator also provides asynchronous versions of the above functions. The function RobotRaconteur.ProcessRequests()
%    must be called to run the handlers when the operations complete.
%
%    generator.async_Next(handler, handler_param, timeout)        - Asynchronous version of Next without parameter
%    generator.async_Next(param, handler, handler_param, timeout) - Asynchronous version of Next with parameter
%    generator.async_Close(handler, handler_param, timeout)       - Asynchronous version of Close
%    generator.async_Abort(handler, handler_param, timeout)       - Asynchronous version of Abort
%
%    handler is a function handle. handler_param is any value, and is passed to the handler. timeout is
%    optional, in seconds. If timeout is omitted, the operation does not time out. The handler has the form:
%
%        function myhandler(handler_param, ret, error) % async_Next when the generator returns a value
%        function myhandler(handler_param, error)      % async_Next with no return value, async_Close, async_Abort
%
%    error is empty if the operation succeeded, otherwise it is a string containing the error message.
%
%    See also RobotRaconteurObject, RobotRaconteurAsyncOps

c=struct;
c.rrobjecttype=objecttype;
c.rrstubid=stubid;

c=class(c,'RobotRaconteurGenerator');
