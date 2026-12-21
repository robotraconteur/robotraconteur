package com.robotraconteur;

import java.lang.annotation.*;

/**
 * Annotation that marks an interface as a Robot Raconteur service object interface.
 *
 * <p>This annotation is added by RobotRaconteurGen to the interfaces generated for {@code object} types declared
 * in service definitions. It is used at runtime to find the Robot Raconteur object type implemented by a service
 * object. Users do not normally need to use this annotation directly.</p>
 */
@Retention(RetentionPolicy.RUNTIME) public @interface RobotRaconteurServiceObjectInterface
{}
