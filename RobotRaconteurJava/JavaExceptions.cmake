include(${CMAKE_SOURCE_DIR}/SWIG/RobotRaconteurSWIGErrorGen.cmake)

rr_swig_parse_errors(RR_ERRORS)

set(RR_JAVA_ERR_OVERRIDE
    "MessageErrorType_NullValue,NullPointerException;MessageErrorType_InvalidOperation,IllegalStateException;MessageErrorType_InvalidArgument,IllegalArgumentException"
)

# Javadoc class descriptions for the generated exception classes, keyed by exception type. The value is inserted
# into the class Javadoc through the @RR_ERROR_DOC@ placeholder in RR_JAVA_ERR_DECL_M and RR_JAVA_ERR_DECL_M2.
# Continuation lines must start with "     * ". Do not use backslashes, double quotes, semicolons, square brackets,
# dollar-brace sequences or at signs in these values.
set(RR_JAVA_ERR_DOC_ConnectionException
    "Exception thrown when connection to remote node fails.
     *
     * <p>This exception is thrown if a connection cannot be created, the connection fails, or the connection has
     * been closed.</p>")
set(RR_JAVA_ERR_DOC_ProtocolException
    "Exception thrown when a protocol failure occurs on a transport connection.")
set(RR_JAVA_ERR_DOC_ServiceNotFoundException "Exception thrown when a service cannot be found on a remote node.")
set(RR_JAVA_ERR_DOC_ObjectNotFoundException
    "Exception thrown when a service object cannot be found.
     *
     * <p>This error is thrown when a specified service path does not have an associated object. The object may have
     * been released by the service, or the service path is invalid.</p>")
set(RR_JAVA_ERR_DOC_InvalidEndpointException
    "Exception thrown when an attempt is made to send a message to an invalid endpoint.
     *
     * <p>Transports between two nodes terminate with a pair of endpoints, one in each node. If the client, service,
     * service endpoint, or transport is destroyed, the endpoint will be deleted. This exception is thrown if the
     * target endpoint is no longer available.</p>")
set(RR_JAVA_ERR_DOC_EndpointCommunicationFatalException
    "Exception thrown when an attempt to send a message to an endpoint fails.
     *
     * <p>Transports between two nodes terminate with a pair of endpoints, one in each node. Messages are sent
     * between endpoint pairs. If for some reason the endpoint cannot send (or receive) the message, this exception
     * is thrown.</p>")
set(RR_JAVA_ERR_DOC_NodeNotFoundException
    "Exception thrown if the specified node cannot be found.
     *
     * <p>When connecting to a service or sending a message, the NodeID and/or NodeName are specified. If the
     * specified node cannot be found, this exception is thrown.</p>")
set(RR_JAVA_ERR_DOC_ServiceException
    "Exception thrown when an exception occurs during an operation on a service.
     *
     * <p>ServiceException is a catch-all error for exceptions on services. See the message for an explanation of
     * the error that occurred.</p>")
set(RR_JAVA_ERR_DOC_MemberNotFoundException
    "Exception thrown when the specified object member is not found.
     *
     * <p>Service objects have members that are declared in a service definition. If an attempt is made to call a
     * member that does not exist, this exception is thrown.</p>")
set(RR_JAVA_ERR_DOC_MemberFormatMismatchException
    "Exception thrown when a request to a member has an invalid MessageEntryType or the wrong message elements.")
set(RR_JAVA_ERR_DOC_DataTypeMismatchException
    "Exception thrown when incorrect data is received by a member.
     *
     * <p>Make sure the provided data matches the expected data types.</p>")
set(RR_JAVA_ERR_DOC_DataTypeException
    "Exception thrown when unexpected or incompatible data is provided.
     *
     * <p>DataTypeException is sometimes thrown when there is a type mismatch instead of
     * DataTypeMismatchException. Make sure the provided data matches the expected data types.</p>")
set(RR_JAVA_ERR_DOC_DataSerializationException
    "Exception thrown when data cannot be serialized.
     *
     * <p>This exception is thrown when the provided data cannot be serialized. This typically occurs inside a
     * transport. Check that the provided data matches the types supported by Robot Raconteur.</p>")
set(RR_JAVA_ERR_DOC_MessageEntryNotFoundException "Exception thrown when an expected MessageEntry is not found.")
set(RR_JAVA_ERR_DOC_MessageElementNotFoundException
    "Exception thrown when an expected MessageElement is not found.
     *
     * <p>This exception is thrown when an expected field or parameter is not found.</p>")
set(RR_JAVA_ERR_DOC_UnknownException
    "Exception representing an unknown exception type.
     *
     * <p>This exception is used to transmit exceptions that do not have a MessageErrorType code. Check the error
     * field for the name of the exception.</p>")
set(RR_JAVA_ERR_DOC_OperationFailedException "Exception thrown when an operation fails.")
set(RR_JAVA_ERR_DOC_InternalErrorException "Exception thrown when an internal error has occurred.")
set(RR_JAVA_ERR_DOC_SystemResourcePermissionDeniedException
    "Exception thrown when permission to a system resource is denied.")
set(RR_JAVA_ERR_DOC_OutOfSystemResourceException "Exception thrown when a system resource has been exhausted.")
set(RR_JAVA_ERR_DOC_SystemResourceException "Exception thrown when a system resource error occurs.")
set(RR_JAVA_ERR_DOC_ResourceNotFoundException "Exception thrown when a system resource is not found.")
set(RR_JAVA_ERR_DOC_IOException "Exception thrown when an input/output error occurs.")
set(RR_JAVA_ERR_DOC_BufferLimitViolationException
    "Exception thrown when a transport buffer limit is violated.
     *
     * <p>This exception typically occurs if there is a bug in serialization/deserialization, or the data stream has
     * been corrupted.</p>")
set(RR_JAVA_ERR_DOC_ServiceDefinitionException
    "Exception thrown when a service definition cannot be parsed or fails verification.")
set(RR_JAVA_ERR_DOC_OutOfRangeException
    "Exception thrown when an attempt to access an array or container index is out of range.")
set(RR_JAVA_ERR_DOC_KeyNotFoundException "Exception thrown when a key is not found in a map.")
set(RR_JAVA_ERR_DOC_InvalidConfigurationException
    "Exception thrown when an invalid configuration is specified or encountered.")
set(RR_JAVA_ERR_DOC_InvalidStateException "Exception thrown when an invalid state is specified or encountered.")
set(RR_JAVA_ERR_DOC_RobotRaconteurRemoteException
    "Exception thrown when an error occurs on a remote member request.
     *
     * <p>User defined exceptions declared in service definitions extend RobotRaconteurRemoteException. The error
     * name should be the fully qualified type of the exception.</p>")
set(RR_JAVA_ERR_DOC_RequestTimeoutException
    "Exception thrown when a request times out.
     *
     * <p>See RobotRaconteurNode.setRequestTimeout(), or the timeout passed to an asynchronous request.</p>")
set(RR_JAVA_ERR_DOC_ReadOnlyMemberException "Exception thrown when an attempt is made to write or set a read only member.")
set(RR_JAVA_ERR_DOC_WriteOnlyMemberException
    "Exception thrown when an attempt is made to read or get a write only member.")
set(RR_JAVA_ERR_DOC_NotImplementedException "Exception thrown if a member is not implemented.")
set(RR_JAVA_ERR_DOC_MemberBusyException "Exception thrown if a member is busy. Retry later.")
set(RR_JAVA_ERR_DOC_ValueNotSetException
    "Exception thrown if a value has not been set.
     *
     * <p>This exception is most often thrown when getting the InValue or OutValue of a wire if the value has not been
     * received or set.</p>")
set(RR_JAVA_ERR_DOC_AuthenticationException
    "Exception thrown when authentication is required or an attempt to authenticate fails.")
set(RR_JAVA_ERR_DOC_ObjectLockedException
    "Exception thrown when attempting to access a locked service object.
     *
     * <p>Service objects can be locked using RobotRaconteurNode.requestObjectLock(). This exception is thrown if an
     * attempt is made to access a service object that is locked by another user or session.</p>")
set(RR_JAVA_ERR_DOC_PermissionDeniedException "Exception thrown when permission is denied to a service member.")
set(RR_JAVA_ERR_DOC_AbortOperationException
    "Exception passed to generators to trigger an abort.
     *
     * <p>This is typically not thrown or received by the user.</p>")
set(RR_JAVA_ERR_DOC_OperationAbortedException
    "Exception thrown when an operation is aborted.
     *
     * <p>This is thrown by generator functions when abort() is called. Generators are destroyed after throwing
     * OperationAbortedException during next(). This error is passed to generators to trigger an abort.</p>")
set(RR_JAVA_ERR_DOC_StopIterationException
    "Exception thrown when a generator has finished sending results.
     *
     * <p>StopIterationException is not an error condition. It signals that a generator is finished sending results.
     * This error is passed to generators to trigger a close.</p>")
set(RR_JAVA_ERR_DOC_OperationTimeoutException
    "Exception thrown when an operation does not complete in the expected time.")
set(RR_JAVA_ERR_DOC_OperationCancelledException
    "Exception thrown when an operation is cancelled before it is started.")

set(RR_JAVA_ERR_DECL_M
    "
    /**
     * @RR_ERROR_DOC@
     *
     * <p>Robot Raconteur error code {@code MessageErrorType.@RR_ERROR_CODE@}, error name
     * {@code @RR_ERROR_TYPE_STR@}.</p>
     */
    public class @RR_ERROR_TYPE@ extends RobotRaconteurException
    {
        /**
         * Construct a new @RR_ERROR_TYPE@.
         *
         * @param message A message to pass to the user
         */
        public @RR_ERROR_TYPE@(String message)
		{
            super(MessageErrorType.@RR_ERROR_CODE@,@RR_ERROR_TYPE_STR@,message);
        }

        /**
         * Construct a new @RR_ERROR_TYPE@ with a sub name and parameter.
         *
         * @param message A message to pass to the user
         * @param subname An optional sub name to further categorize the exception, or null
         * @param param_ An optional exception parameter, or null. Must be a type that can be serialized by Robot
         *     Raconteur.
         */
        public @RR_ERROR_TYPE@(String message,String subname, Object param_)
		{
            super(MessageErrorType.@RR_ERROR_CODE@,@RR_ERROR_TYPE_STR@,message,subname,param_);
        }

    }")

set(RR_JAVA_ERR_DECL_M2
    "
    /**
     * @RR_ERROR_DOC@
     *
     * <p>Robot Raconteur error code {@code MessageErrorType.@RR_ERROR_CODE@}. The error name is specified when the
     * exception is constructed.</p>
     */
    public class @RR_ERROR_TYPE@ extends RobotRaconteurException
    {
        /**
         * Construct a new @RR_ERROR_TYPE@.
         *
         * @param error The error type name, typically the fully qualified type of the exception
         * @param message A message to pass to the user
         */
        public @RR_ERROR_TYPE@(String error, String message)
		{
            super(MessageErrorType.@RR_ERROR_CODE@,error,message);
        }

        /**
         * Construct a new @RR_ERROR_TYPE@ with a sub name and parameter.
         *
         * @param error The error type name, typically the fully qualified type of the exception
         * @param message A message to pass to the user
         * @param subname An optional sub name to further categorize the exception, or null
         * @param param_ An optional exception parameter, or null. Must be a type that can be serialized by Robot
         *     Raconteur.
         */
        public @RR_ERROR_TYPE@(String error, String message, String subname, Object param_)
		{
            super(MessageErrorType.@RR_ERROR_CODE@,error,message,subname,param_);
        }
    }")

foreach(RR_ERROR ${RR_ERRORS})
    # Each entry is "M,<Type>,<Code>,<TypeStr>" or "M2,<Type>,<Code>". Look up the class Javadoc text for the type.
    # The type is also used for the output file name, since the doc comment precedes "public class" in the decl.
    string(REPLACE "," ";" RR_ERROR_FIELDS "${RR_ERROR}")
    list(GET RR_ERROR_FIELDS 1 RR_ERROR_DECL_TYPE)
    list(GET RR_ERROR_FIELDS 2 RR_ERROR_DOC_CODE)
    if(DEFINED RR_JAVA_ERR_DOC_${RR_ERROR_DECL_TYPE})
        set(RR_ERROR_DOC "${RR_JAVA_ERR_DOC_${RR_ERROR_DECL_TYPE}}")
    else()
        set(RR_ERROR_DOC "Exception thrown for ${RR_ERROR_DOC_CODE} errors.")
    endif()
    # RR_ERROR_DOC is read by string(CONFIGURE) inside rr_swig_replace_errors through the @RR_ERROR_DOC@ placeholder
    rr_swig_replace_errors(
        "${RR_JAVA_ERR_DECL_M}"
        "${RR_JAVA_ERR_DECL_M2}"
        ""
        "${RR_ERROR}"
        "${RR_JAVA_ERR_OVERRIDE}"
        RR_ERROR_DECL
        REMOVE_OVERRIDE)
    if(NOT "${RR_ERROR_DECL}" STREQUAL "")
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ExceptionTemplate.java.in"
                       "${CMAKE_CURRENT_BINARY_DIR}/exceptionsrc/com/robotraconteur/${RR_ERROR_DECL_TYPE}.java" @ONLY)
    endif()
endforeach()

set(RR_JAVA_ERR_CASE_M
    "
             case  @RR_ERROR_CODE@:
                  return new  @RR_ERROR_TYPE@(errorstring,errorsubname,param2);
")

set(RR_JAVA_ERR_CASE_M2
    "
             case  @RR_ERROR_CODE@:
                  return new  @RR_ERROR_TYPE@(errorname,errorstring,errorsubname,param2);
")

set(RR_JAVA_ERR_CASE_M3
    "
             case  @RR_ERROR_CODE@:
                  return new  @RR_ERROR_TYPE@(errorname,errorstring);
")

rr_swig_replace_errors(
    "${RR_JAVA_ERR_CASE_M}"
    "${RR_JAVA_ERR_CASE_M2}"
    "${RR_CSHARP_ERR_CASE_M3}"
    "${RR_ERRORS}"
    "${RR_JAVA_ERR_OVERRIDE};MessageErrorType_RemoteError,RobotRaconteurRemoteException"
    RR_ERRORS_CASE
    IGNORE_CODE
    MessageErrorType_RemoteError)

set(RR_JAVA_ERR_CATCH_M
    "
             if (exception instanceof @RR_ERROR_TYPE@)
             {
                 entry.setError(MessageErrorType.@RR_ERROR_CODE@);
                 entry.addElement(\"errorname\", @RR_ERROR_TYPE_STR@);
                 entry.addElement(\"errorstring\", message);
                 return;
             }
")

rr_swig_replace_errors(
    "${RR_JAVA_ERR_CATCH_M}"
    ""
    "${RR_JAVA_ERR_CATCH_M}"
    "${RR_ERRORS}"
    "${RR_JAVA_ERR_OVERRIDE}"
    RR_ERRORS_CATCH
    OVERRIDE_ONLY)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/RobotRaconteurExceptionUtil.java.in"
               "${CMAKE_CURRENT_BINARY_DIR}/exceptionsrc/com/robotraconteur/RobotRaconteurExceptionUtil.java" @ONLY)
