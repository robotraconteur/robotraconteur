package com.robotraconteur.javatest;

import com.robotraconteur.*;

// ServiceSubscriptionManager.removeSubscription(String) (close = true, as in the other bindings) was misspelled
// removeSubscirption, and ServiceInfo2Subscription.removeServiceLostListener (the pair of addServiceLostListener) was
// removeLostListenerListener. Checked by reflection so the test reports the names instead of failing to compile.
public class SubscriptionMethodNamesTest
{
    private static void expectMethod(Class<?> c, String name, Class<?>... params)
    {
        try
        {
            c.getMethod(name, params);
        }
        catch (NoSuchMethodException e)
        {
            throw new RuntimeException(c.getSimpleName() + "." + name + " is missing");
        }
    }

    public static void run()
    {
        expectMethod(ServiceSubscriptionManager.class, "removeSubscription", String.class);
        expectMethod(ServiceSubscriptionManager.class, "removeSubscription", String.class, boolean.class);
        expectMethod(ServiceInfo2Subscription.class, "addServiceLostListener", Action3.class);
        expectMethod(ServiceInfo2Subscription.class, "removeServiceLostListener", Action3.class);
    }
}
