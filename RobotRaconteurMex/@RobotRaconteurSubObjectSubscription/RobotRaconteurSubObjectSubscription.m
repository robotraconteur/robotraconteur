function c=RobotRaconteurSubObjectSubscription(objecttype,stubid)
%RobotRaconteurSubObjectSubscription Subscription for a sub object of the default client
%
%    Created using RobotRaconteurServiceSubscription.SubscribeSubObject(service_path). An example:
%
%        subobject_sub = service_sub.SubscribeSubObject('*.my_sub_object')
%
%    Sub objects are objects within a service that are not the root object. Sub objects are typically
%    referenced using objref members, however they can also be referenced using a service path.
%    The SubObjectSubscription class is used to automatically access sub objects of the default client.
%
%    The service path is broken up into segments using periods. See the Robot Raconteur
%    documentation for more information. The first level of the service path may be "*" to match any service name.
%    For instance, the service path "*.sub_obj" will match any service name, and use the "sub_obj" objref.
%
%    The following functions are available:
%
%    subobject_sub.Close()          - Close the subscription
%    subobject_sub.GetDefaultClient() - Get the sub object of the "default client" of the service subscription. An error
%                                       will be thrown if no clients are connected.
%    subobject_sub.GetDefaultClientWait(timeout) - Same as GetDefaultClient(), but waits for a client to connect with an
%                                                  optional timeout. timeout is in seconds.
%
%    See also RobotRaconteur.SubscribeService, RobotRaconteur.SubscribeServiceByType, RobotRaconteurServiceSubscription,
%        RobotRaconteurWireSubscription, RobotRaconteurPipeSubscription

c=struct;
c.rrobjecttype=objecttype;
c.rrstubid=stubid;

c=class(c,'RobotRaconteurSubObjectSubscription');
