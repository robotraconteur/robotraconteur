// Copyright 2011-2020 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "RobotRaconteurWrapped.h"
#include <boost/algorithm/string.hpp>
#include <boost/make_shared.hpp>
#include <boost/foreach.hpp>
#include <boost/range/adaptors.hpp>
#include <limits>

// cSpell: ignore objectheapid, XINCREF, sphandler, WAMCU, WMDAMCU, rrerr
namespace RobotRaconteur
{

boost::mutex& RRNativeObjectHeapSupport::support_lock = *new boost::mutex();
RRNativeObjectHeapSupport* RRNativeObjectHeapSupport::support = NULL;

#ifdef RR_PYTHON
bool RRNativeDirectorSupport::running = false;
boost::shared_mutex RRNativeDirectorSupport::running_lock;

boost::mutex PythonObjectHeap::objects_lock;
std::map<int32_t, PyObject*> PythonObjectHeap::objects;
int32_t PythonObjectHeap::objectcount = 0;

int32_t PythonObjectHeap::AddObject(PyObject* obj)
{
    if (!obj)
        throw InvalidArgumentException("Object cannot be null");
    // The caller holds the GIL. objects_lock is never held while acquiring the GIL (see DeleteObject()), so taking
    // it here with the GIL held cannot deadlock
    Py_INCREF(obj);
    boost::mutex::scoped_lock lock(objects_lock);
    if (objectcount > (std::numeric_limits<int32_t>::max)() - 10)
        objectcount = 0;
    objectcount++;
    while (objects.find(objectcount) != objects.end())
        objectcount++;
    objects.insert(std::make_pair(objectcount, obj));
    return objectcount;
}

void PythonObjectHeap::DeleteObject(int32_t id)
{
    // Once the interpreter is shutting down, leave the object, as ReleaseDirector() leaves a director
    if (!RRNativeDirectorSupport::IsRunning())
        return;
    PyObject* obj = NULL;
    {
        boost::mutex::scoped_lock lock(objects_lock);
        std::map<int32_t, PyObject*>::iterator e = objects.find(id);
        if (e == objects.end())
            return;
        obj = e->second;
        objects.erase(e);
    }
    // ReleaseDirector() has already deleted the native director: release its Python object
    RR_Ensure_GIL py_gil;
    Py_DECREF(obj);
}

int32_t PythonObjectHeap::GetObjectCount()
{
    boost::mutex::scoped_lock lock(objects_lock);
    return boost::numeric_cast<int32_t>(objects.size());
}
#endif

static RR_SHARED_PTR<ServiceSubscriptionFilter> WrappedSubscribeService_LoadFilter(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& filter);

// Wrapped Service Factory

WrappedServiceFactory::WrappedServiceFactory(const std::string& defstring)
{
    this->defstring = defstring;
    servicedef = RR_MAKE_SHARED<ServiceDefinition>();
    servicedef->FromString(defstring);
}

WrappedServiceFactory::WrappedServiceFactory(const boost::shared_ptr<RobotRaconteur::ServiceDefinition>& def)
{
    this->defstring = def->ToString();
    servicedef = def;
}

// Keeps the original text of a definition registered from a string, so clients receive it as written
WrappedServiceFactory::WrappedServiceFactory(const boost::shared_ptr<RobotRaconteur::ServiceDefinition>& def,
                                             const std::string& defstring)
{
    this->defstring = defstring;
    servicedef = def;
}

std::string WrappedServiceFactory::GetServiceName() { return servicedef->Name; }

std::string WrappedServiceFactory::DefString() { return defstring; }

RR_SHARED_PTR<ServiceDefinition> WrappedServiceFactory::ServiceDef() { return servicedef; }

RR_SHARED_PTR<RobotRaconteur::StructureStub> WrappedServiceFactory::FindStructureStub(boost::string_ref s)
{
    RR_UNUSED(s);
    throw ServiceException("Invalid for wrapped service type");
}

RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList> WrappedServiceFactory::PackStructure(
    const RR_INTRUSIVE_PTR<RobotRaconteur::RRStructure>& structin)
{
    RR_UNUSED(structin);
    throw ServiceException("Invalid for wrapped service type");
}

RR_INTRUSIVE_PTR<RobotRaconteur::RRValue> WrappedServiceFactory::UnpackStructure(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList>& mstructin)
{
    RR_UNUSED(mstructin);
    throw ServiceException("Invalid for wrapped service type");
}

RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList> WrappedServiceFactory::PackPodArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::RRPodBaseArray>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::RRPodBaseArray> WrappedServiceFactory::UnpackPodArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList> WrappedServiceFactory::PackPodMultiDimArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::RRPodBaseMultiDimArray>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::RRPodBaseMultiDimArray> WrappedServiceFactory::UnpackPodMultiDimArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}

RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList> WrappedServiceFactory::PackNamedArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::RRNamedBaseArray>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::RRNamedBaseArray> WrappedServiceFactory::UnpackNamedArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList> WrappedServiceFactory::PackNamedMultiDimArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::RRNamedBaseMultiDimArray>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}
RR_INTRUSIVE_PTR<RobotRaconteur::RRNamedBaseMultiDimArray> WrappedServiceFactory::UnpackNamedMultiDimArray(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElementNestedElementList>& structure)
{
    RR_UNUSED(structure);
    throw ServiceException("Invalid for wrapped service type");
}

RR_SHARED_PTR<RobotRaconteur::ServiceStub> WrappedServiceFactory::CreateStub(
    boost::string_ref type, boost::string_ref path, const RR_SHARED_PTR<RobotRaconteur::ClientContext>& context)
{
    boost::tuple<boost::string_ref, boost::string_ref> res = SplitQualifiedName(type);

    boost::string_ref servicetype = res.get<0>();
    boost::string_ref objecttype = res.get<1>();
    if (servicetype != GetServiceName())
        return GetNode()->GetServiceType(servicetype)->CreateStub(type, path, context);
    for (std::vector<RR_SHARED_PTR<ServiceEntryDefinition> >::iterator ee = servicedef->Objects.begin();
         ee != servicedef->Objects.end(); ++ee)
    {
        if ((*ee)->Name == objecttype)
        {
            RR_SHARED_PTR<WrappedServiceStub> out = RR_MAKE_SHARED<WrappedServiceStub>(path, *ee, context);
            out->RRInitStub();
            return out;
        }
    }
    throw RobotRaconteur::ServiceException("Invalid service stub type.");
}

RR_SHARED_PTR<RobotRaconteur::ServiceSkel> WrappedServiceFactory::CreateSkel(
    boost::string_ref type, boost::string_ref path, const RR_SHARED_PTR<RobotRaconteur::RRObject>& obj,
    const RR_SHARED_PTR<RobotRaconteur::ServerContext>& context)
{
    boost::tuple<boost::string_ref, boost::string_ref> res = SplitQualifiedName(type);

    boost::string_ref servicetype = res.get<0>();
    boost::string_ref objecttype = res.get<1>();
    if (servicetype != GetServiceName())
        return GetNode()->GetServiceType(servicetype)->CreateSkel(type, path, obj, context);
    for (std::vector<RR_SHARED_PTR<ServiceEntryDefinition> >::iterator ee = servicedef->Objects.begin();
         ee != servicedef->Objects.end(); ++ee)
    {
        if ((*ee)->Name == objecttype)
        {
            RR_SHARED_PTR<WrappedServiceSkel> out = RR_MAKE_SHARED<WrappedServiceSkel>();
            out->Init(path.to_string(), obj, context);
            return out;
        }
    }
    throw RobotRaconteur::ServiceException("Invalid service skel type.");
}

// Wrapped Dynamic Service Factory
RR_SHARED_PTR<ServiceFactory> WrappedDynamicServiceFactory::CreateServiceFactory(boost::string_ref def)
{
    return RR_MAKE_SHARED<WrappedServiceFactory>(def.to_string());
}
std::vector<RR_SHARED_PTR<ServiceFactory> > WrappedDynamicServiceFactory::CreateServiceFactories(
    const std::vector<std::string>& def)
{
    std::vector<RR_SHARED_PTR<ServiceFactory> > out;
    for (std::vector<std::string>::const_iterator ee = def.begin(); ee != def.end(); ++ee)
    {
        out.push_back(RR_MAKE_SHARED<WrappedServiceFactory>(*ee));
    }
    return out;
}

// Wrapped Service Stub
WrappedServiceStub::WrappedServiceStub(boost::string_ref path, const RR_SHARED_PTR<ServiceEntryDefinition>& type,
                                       const RR_SHARED_PTR<RobotRaconteur::ClientContext>& c)
    : RobotRaconteur::ServiceStub(path, c)
{
    RR_objecttype = type;
    this->objectheapid = 0;
    director_closed = false;
#ifdef RR_PYTHON
    pystub = NULL;
    pystub_closed = false;
#endif
}

void WrappedServiceStub::RRInitStub()
{
    for (std::vector<RR_SHARED_PTR<MemberDefinition> >::iterator e = RR_objecttype->Members.begin();
         e != RR_objecttype->Members.end(); ++e)
    {
        RR_SHARED_PTR<PipeDefinition> p = boost::dynamic_pointer_cast<PipeDefinition>(*e);
        if (p)
        {
            bool unreliable = p->IsUnreliable();
            MemberDefinition_Direction direction = p->Direction();

            RR_SHARED_PTR<WrappedPipeClient> c =
                RR_MAKE_SHARED<WrappedPipeClient>(p->Name, shared_from_this(), p->Type, unreliable, direction);
            pipes.insert(std::make_pair(p->Name, c));
        }

        RR_SHARED_PTR<WireDefinition> w = boost::dynamic_pointer_cast<WireDefinition>(*e);
        if (w)
        {
            MemberDefinition_Direction direction = w->Direction();
            RR_SHARED_PTR<WrappedWireClient> c =
                RR_MAKE_SHARED<WrappedWireClient>(w->Name, shared_from_this(), w->Type, direction);
            wires.insert(std::make_pair(w->Name, c));
        }

        RR_SHARED_PTR<MemoryDefinition> m = boost::dynamic_pointer_cast<MemoryDefinition>(*e);
        if (m)
        {
            if (IsTypeNumeric(m->Type->Type))
            {
                MemberDefinition_Direction direction = m->Direction();
                if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                {
                    RR_SHARED_PTR<ArrayMemoryBase> o;
                    switch (m->Type->Type)
                    {
                    case DataTypes_double_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<double> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_single_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<float> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int8_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<int8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint8_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<uint8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int16_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<int16_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint16_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<uint16_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int32_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<int32_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint32_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<uint32_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int64_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<int64_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint64_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<uint64_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_cdouble_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<cdouble> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_csingle_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<cfloat> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_bool_t:
                        o = RR_MAKE_SHARED<ArrayMemoryClient<rr_bool> >(m->Name, shared_from_this(), direction);
                        break;
                    default:
                        throw InvalidArgumentException("Invalid memory data type");
                    }
                    arraymemories.insert(std::make_pair(m->Name, o));
                }
                else
                {
                    RR_SHARED_PTR<MultiDimArrayMemoryBase> o;
                    switch (m->Type->Type)
                    {
                    case DataTypes_double_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<double> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_single_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<float> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int8_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<int8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint8_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<uint8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int16_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<int16_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint16_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<uint16_t> >(m->Name, shared_from_this(),
                                                                                 direction);
                        break;
                    case DataTypes_int32_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<int32_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint32_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<uint32_t> >(m->Name, shared_from_this(),
                                                                                 direction);
                        break;
                    case DataTypes_int64_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<int64_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint64_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<uint64_t> >(m->Name, shared_from_this(),
                                                                                 direction);
                        break;
                    case DataTypes_cdouble_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<cdouble> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_csingle_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<cfloat> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_bool_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryClient<rr_bool> >(m->Name, shared_from_this(), direction);
                        break;
                    default:
                        throw InvalidArgumentException("Invalid memory data type");
                    }
                    multidimarraymemories.insert(std::make_pair(m->Name, o));
                }
            }
            else
            {
                MemberDefinition_Direction direction = m->Direction();
                std::vector<RR_SHARED_PTR<ServiceDefinition> > other_defs;

                RR_SHARED_PTR<ServiceEntryDefinition> service_entry =
                    rr_cast<ServiceEntryDefinition>(m->Type->ResolveNamedType());
                if (service_entry->RRDataType() == DataTypes_pod_t)
                {
                    size_t element_size = EstimatePodPackedElementSize(service_entry, other_defs, RRGetNode());
                    if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                    {
                        RR_SHARED_PTR<WrappedPodArrayMemoryClient> o = RR_MAKE_SHARED<WrappedPodArrayMemoryClient>(
                            m->Name, shared_from_this(), element_size, direction);
                        pod_arraymemories.insert(std::make_pair(m->Name, o));
                    }
                    else
                    {
                        RR_SHARED_PTR<WrappedPodMultiDimArrayMemoryClient> o =
                            RR_MAKE_SHARED<WrappedPodMultiDimArrayMemoryClient>(m->Name, shared_from_this(),
                                                                                element_size, direction);
                        pod_multidimarraymemories.insert(std::make_pair(m->Name, o));
                    }
                }
                else
                {
                    boost::tuple<DataTypes, size_t> t4 = GetNamedArrayElementTypeAndCount(service_entry);
                    size_t element_size = t4.get<1>();
                    if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                    {
                        RR_SHARED_PTR<WrappedNamedArrayMemoryClient> o = RR_MAKE_SHARED<WrappedNamedArrayMemoryClient>(
                            m->Name, shared_from_this(), element_size, direction);
                        namedarray_arraymemories.insert(std::make_pair(m->Name, o));
                    }
                    else
                    {
                        RR_SHARED_PTR<WrappedNamedMultiDimArrayMemoryClient> o =
                            RR_MAKE_SHARED<WrappedNamedMultiDimArrayMemoryClient>(m->Name, shared_from_this(),
                                                                                  element_size, direction);
                        namedarray_multidimarraymemories.insert(std::make_pair(m->Name, o));
                    }
                }
            }
        }
    }
}

RR_INTRUSIVE_PTR<MessageElement> WrappedServiceStub::PropertyGet(const std::string& PropertyName)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_PropertyGetReq, PropertyName);
    RR_INTRUSIVE_PTR<MessageEntry> res = ProcessRequest(req);
    return res->FindElement("value");
}

void WrappedServiceStub::PropertySet(const std::string& PropertyName, const RR_INTRUSIVE_PTR<MessageElement>& value)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_PropertySetReq, PropertyName);
    value->ElementName = "value";
    req->AddElement(value);
    RR_INTRUSIVE_PTR<MessageEntry> res = ProcessRequest(req);
}

RR_INTRUSIVE_PTR<MessageElement> WrappedServiceStub::FunctionCall(
    const std::string& FunctionName, const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& args)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, FunctionName);
    req->elements = args;
    RR_INTRUSIVE_PTR<MessageEntry> res = ProcessRequest(req);
    return res->FindElement("return");
}

RR_SHARED_PTR<WrappedGeneratorClient> WrappedServiceStub::GeneratorFunctionCall(
    const std::string& FunctionName, const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& args)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, FunctionName);
    req->elements = args;
    RR_INTRUSIVE_PTR<MessageEntry> res = ProcessRequest(req);
    return RR_MAKE_SHARED<WrappedGeneratorClient>(
        FunctionName, RRArrayToScalar(res->FindElement("index")->CastData<RRArray<int32_t> >()), shared_from_this());
}

void WrappedServiceStub::async_PropertyGet(const std::string& PropertyName, int32_t timeout,
                                           AsyncRequestDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncRequestDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncRequestDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_PropertyGetReq, PropertyName);
    AsyncProcessRequest(req,
                        boost::bind(&WrappedServiceStub::async_PropertyGet_handler,
                                    rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                    RR_BOOST_PLACEHOLDERS(_2), sphandler),
                        timeout);
}
void WrappedServiceStub::async_PropertySet(const std::string& PropertyName,
                                           const RR_INTRUSIVE_PTR<MessageElement>& value, int32_t timeout,
                                           AsyncRequestDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncRequestDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncRequestDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_PropertySetReq, PropertyName);
    value->ElementName = "value";
    req->AddElement(value);
    AsyncProcessRequest(req,
                        boost::bind(&WrappedServiceStub::async_PropertySet_handler,
                                    rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                    RR_BOOST_PLACEHOLDERS(_2), sphandler),
                        timeout);
}
void WrappedServiceStub::async_FunctionCall(const std::string& FunctionName,
                                            const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& args, int32_t timeout,
                                            AsyncRequestDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncRequestDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncRequestDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, FunctionName);
    req->elements = args;
    AsyncProcessRequest(req,
                        boost::bind(&WrappedServiceStub::async_FunctionCall_handler,
                                    rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                    RR_BOOST_PLACEHOLDERS(_2), sphandler),
                        timeout);
}

void WrappedServiceStub::async_GeneratorFunctionCall(const std::string& FunctionName,
                                                     const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& args,
                                                     int32_t timeout, AsyncGeneratorClientReturnDirector* handler,
                                                     int32_t id)
{
    RR_SHARED_PTR<AsyncGeneratorClientReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncGeneratorClientReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, FunctionName);
    req->elements = args;
    AsyncProcessRequest(req,
                        boost::bind(&WrappedServiceStub::async_GeneratorFunctionCall_handler,
                                    rr_cast<WrappedServiceStub>(shared_from_this()), FunctionName,
                                    RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), sphandler),
                        timeout);
}

void WrappedServiceStub::async_PropertyGet_handler(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m,
                                                   const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                   const RR_SHARED_PTR<AsyncRequestDirector>& handler)
{

    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));

        return;
    }
    if (m->Error != RobotRaconteur::MessageErrorType_None)
    {
        HandlerErrorInfo err2(m);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));
        return;
    }
    RR_INTRUSIVE_PTR<MessageElement> ret;
    try
    {
        ret = m->FindElement("value");
    }
    catch (RobotRaconteurException& exp)
    {
        HandlerErrorInfo err2(exp);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));
        return;
    }
    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(ret, err3));
}

void WrappedServiceStub::async_PropertySet_handler(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m,
                                                   const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                   const RR_SHARED_PTR<AsyncRequestDirector>& handler)
{

    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));

        return;
    }
    if (m->Error != RobotRaconteur::MessageErrorType_None)
    {
        HandlerErrorInfo err2(m);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));
        return;
    }
    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err3));
}

void WrappedServiceStub::async_FunctionCall_handler(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m,
                                                    const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                    const RR_SHARED_PTR<AsyncRequestDirector>& handler)
{

    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));

        return;
    }
    if (m->Error != RobotRaconteur::MessageErrorType_None)
    {
        HandlerErrorInfo err2(m);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));
        return;
    }

    RR_INTRUSIVE_PTR<MessageElement> ret;

    try
    {
        ret = m->FindElement("return");
    }
    catch (std::exception&)
    {}

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(ret, err3));
}

void WrappedServiceStub::async_GeneratorFunctionCall_handler(
    const std::string& FunctionName, const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m,
    const RR_SHARED_PTR<RobotRaconteurException>& err, const RR_SHARED_PTR<AsyncGeneratorClientReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedGeneratorClient>(), err2));
        return;
    }
    if (m->Error != RobotRaconteur::MessageErrorType_None)
    {
        HandlerErrorInfo err2(m);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedGeneratorClient>(), err2));
        return;
    }

    RR_INTRUSIVE_PTR<MessageElement> ret;

    try
    {
        ret = m->FindElement("return");
    }
    catch (std::exception&)
    {}

    RR_SHARED_PTR<WrappedGeneratorClient> gen_ret;
    try
    {
        gen_ret = RR_MAKE_SHARED<WrappedGeneratorClient>(
            FunctionName, RRArrayToScalar(m->FindElement("index")->CastData<RRArray<int32_t> >()), shared_from_this());
    }
    catch (RobotRaconteurException& exp)
    {
        HandlerErrorInfo err2(exp);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedGeneratorClient>(), err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(gen_ret, err3));
}

void WrappedServiceStub::async_FindObjRef(const std::string& path, int32_t timeout, AsyncStubReturnDirector* handler,
                                          int32_t id)
{
    RR_SHARED_PTR<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncFindObjRef(path,
                    boost::bind(&WrappedServiceStub::async_FindObjRef_handler,
                                rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                RR_BOOST_PLACEHOLDERS(_2), sphandler),
                    timeout);
}

void WrappedServiceStub::async_FindObjRef(const std::string& path, const std::string& ind, int32_t timeout,
                                          AsyncStubReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncFindObjRef(path, ind,
                    boost::bind(&WrappedServiceStub::async_FindObjRef_handler,
                                rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                RR_BOOST_PLACEHOLDERS(_2), sphandler),
                    timeout);
}

void WrappedServiceStub::async_FindObjRefTyped(const std::string& path, const std::string& type, int32_t timeout,
                                               AsyncStubReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncFindObjRefTyped(path, type,
                         boost::bind(&WrappedServiceStub::async_FindObjRef_handler,
                                     rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                     RR_BOOST_PLACEHOLDERS(_2), sphandler),
                         timeout);
}

void WrappedServiceStub::async_FindObjRefTyped(const std::string& path, const std::string& ind, const std::string& type,
                                               int32_t timeout, AsyncStubReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncFindObjRefTyped(path, ind, type,
                         boost::bind(&WrappedServiceStub::async_FindObjRef_handler,
                                     rr_cast<WrappedServiceStub>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                     RR_BOOST_PLACEHOLDERS(_2), sphandler),
                         timeout);
}

void WrappedServiceStub::async_FindObjRef_handler(const RR_SHARED_PTR<RRObject>& stub,
                                                  const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                  const RR_SHARED_PTR<AsyncStubReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedServiceStub>(), err2));
        return;
    }

    RR_SHARED_PTR<WrappedServiceStub> stub2 = rr_cast<WrappedServiceStub>(stub);

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(stub2, err3));
}

void WrappedServiceStub::DispatchEvent(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m)
{
    DIRECTOR_CALL3(WrappedServiceStubDirector,
                   RR_Director2->DispatchEvent(m->MemberName.str().to_string(), m->elements));
}

void WrappedServiceStub::DispatchPipeMessage(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPipeClient> >::iterator e = pipes.find(m->MemberName.str().to_string());
    if (e == pipes.end())
        throw MemberNotFoundException("Pipe Member Not Found");
    e->second->PipePacketReceived(m);
}

void WrappedServiceStub::DispatchWireMessage(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m)
{
    std::map<std::string, RR_SHARED_PTR<WrappedWireClient> >::iterator e = wires.find(m->MemberName.str().to_string());
    if (e == wires.end())
        throw MemberNotFoundException("Wire Member Not Found");
    e->second->WirePacketReceived(m);
}

RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry> WrappedServiceStub::CallbackCall(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m)
{
    RR_SHARED_PTR<CallbackDefinition> d;

    for (std::vector<RR_SHARED_PTR<MemberDefinition> >::iterator e = RR_objecttype->Members.begin();
         e != RR_objecttype->Members.end(); ++e)
    {
        if ((*e)->Name == m->MemberName.str())
        {
            d = boost::dynamic_pointer_cast<CallbackDefinition>(*e);
            break;
        }
    }

    if (!d)
        throw MemberNotFoundException("Member not found");

    RR_INTRUSIVE_PTR<MessageElement> mres;
    try
    {
        DIRECTOR_CALL(WrappedServiceStubDirector,
                      mres = RR_Director2->CallbackCall(m->MemberName.str().to_string(), m->elements));
    }
    catch (std::exception&)
    {
        throw;
    }
    catch (...)
    {

        throw UnknownException("RobotRaconteur.UnknownException", "Error occurred in callback");
    }

    if (!mres)
    {
        throw OperationFailedException("Exception occurred in callback");
    }

    RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry> res =
        CreateMessageEntry(RobotRaconteur::MessageEntryType_CallbackCallRet, m->MemberName);
    res->ServicePath = m->ServicePath;
    res->RequestID = m->RequestID;
    if (d->ReturnType->Type != DataTypes_void_t)
    {
        mres->ElementName = "return";
        res->AddElement(mres);
    }
    else
    {
        res->AddElement("return", RobotRaconteur::ScalarToRRArray<int32_t>(0));
    }

    return res;
}

RR_SHARED_PTR<RobotRaconteur::WrappedPipeClient> WrappedServiceStub::GetPipe(const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPipeClient> >::iterator e = pipes.find(membername);
    if (e == pipes.end())
        throw MemberNotFoundException("Pipe Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::ArrayMemoryBase> WrappedServiceStub::GetArrayMemory(const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<ArrayMemoryBase> >::iterator e = arraymemories.find(membername);
    if (e == arraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedPodArrayMemoryClient> WrappedServiceStub::GetPodArrayMemory(
    const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPodArrayMemoryClient> >::iterator e = pod_arraymemories.find(membername);
    if (e == pod_arraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedNamedArrayMemoryClient> WrappedServiceStub::GetNamedArrayMemory(
    const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedNamedArrayMemoryClient> >::iterator e =
        namedarray_arraymemories.find(membername);
    if (e == namedarray_arraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::MultiDimArrayMemoryBase> WrappedServiceStub::GetMultiDimArrayMemory(
    const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<MultiDimArrayMemoryBase> >::iterator e = multidimarraymemories.find(membername);
    if (e == multidimarraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedPodMultiDimArrayMemoryClient> WrappedServiceStub::GetPodMultiDimArrayMemory(
    const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPodMultiDimArrayMemoryClient> >::iterator e =
        pod_multidimarraymemories.find(membername);
    if (e == pod_multidimarraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedNamedMultiDimArrayMemoryClient> WrappedServiceStub::GetNamedMultiDimArrayMemory(
    const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedNamedMultiDimArrayMemoryClient> >::iterator e =
        namedarray_multidimarraymemories.find(membername);
    if (e == namedarray_multidimarraymemories.end())
        throw MemberNotFoundException("Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedWireClient> WrappedServiceStub::GetWire(const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedWireClient> >::iterator e = wires.find(membername);
    if (e == wires.end())
        throw MemberNotFoundException("Wire Member Not Found");
    return e->second;
}

RR_SHARED_PTR<PipeClientBase> WrappedServiceStub::RRGetPipeClient(boost::string_ref membername)
{
    return GetPipe(membername.to_string());
}

RR_SHARED_PTR<WireClientBase> WrappedServiceStub::RRGetWireClient(boost::string_ref membername)
{
    return GetWire(membername.to_string());
}

void WrappedServiceStub::RRClose()
{
    boost::shared_ptr<WrappedServiceStubDirector> director1;

    {
        boost::unique_lock<boost::shared_mutex> lock2(RR_Director_lock);

        for (std::map<std::string, RR_SHARED_PTR<WrappedPipeClient> >::iterator e = pipes.begin(); e != pipes.end();
             ++e)
        {
            e->second->Shutdown();
        }

        for (std::map<std::string, RR_SHARED_PTR<WrappedWireClient> >::iterator e = wires.begin(); e != wires.end();
             ++e)
        {
            e->second->Shutdown();
        }

        // TODO: fill this in
        ServiceStub::RRClose();
        director1 = RR_Director;
        RR_Director.reset();

        director_closed = true;
    }

    director1.reset();

#ifdef RR_PYTHON

    {
        boost::mutex::scoped_lock lock(pystub_lock);

        pystub_closed = true;

        RR_Ensure_GIL py_gil;
        if (pystub != NULL)
        {
            DIRECTOR_CALL2(Py_XDECREF(pystub));
            pystub = NULL;
        }
    }
#endif
}

std::string WrappedServiceStub::RRType()
{
    RR_SHARED_PTR<ServiceDefinition> def = RR_objecttype->ServiceDefinition_.lock();
    if (!def)
    {
        return RR_objecttype->Name;
    }
    else
    {
        return def->Name + "." + RR_objecttype->Name;
    }
}

WrappedServiceStub::~WrappedServiceStub() {}

bool WrappedServiceStub::SetRRDirector(WrappedServiceStubDirector* director, int32_t id)
{
    boost::shared_ptr<WrappedServiceStubDirector> director2;

    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director2 = RR_Director;
        if (director_closed)
        {
            // The caller has already given up ownership (disowned the Python director): release it after the lock
            director2.reset(director,
                            boost::bind(&ReleaseDirector<WrappedServiceStubDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
            return false;
        }
        objectheapid = id;
        this->RR_Director.reset(
            director, boost::bind(&ReleaseDirector<WrappedServiceStubDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
        return true;
    }
}

boost::shared_ptr<WrappedDirectorLock> WrappedServiceStub::GetRRDirectorLock()
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    return boost::make_shared<WrappedDirectorLock>(RR_Director);
}

int WrappedServiceStub::GetObjectHeapID() { return objectheapid; }

// Wrapped Pipe Endpoint

uint32_t WrappedPipeEndpoint::SendPacket(const RR_INTRUSIVE_PTR<MessageElement>& packet)
{
    RR_SHARED_PTR<detail::sync_async_handler<uint32_t> > t = RR_MAKE_SHARED<detail::sync_async_handler<uint32_t> >();
    AsyncSendPacketBase(rr_cast<RRValue>(packet),
                        boost::bind(&WrappedPipeEndpoint::send_handler, RR_BOOST_PLACEHOLDERS(_1),
                                    RR_BOOST_PLACEHOLDERS(_2),
                                    boost::protect(boost::bind(&detail::sync_async_handler<uint32_t>::operator(), t,
                                                               RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)))));
    return *t->end();
}

void WrappedPipeEndpoint::AsyncSendPacket(const RR_INTRUSIVE_PTR<MessageElement>& packet,
                                          AsyncUInt32ReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncUInt32ReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncUInt32ReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncSendPacketBase(rr_cast<RRValue>(packet),
                        boost::bind(&WrappedPipeEndpoint::AsyncSendPacket_handler,
                                    rr_cast<WrappedPipeEndpoint>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                    RR_BOOST_PLACEHOLDERS(_2), sphandler));
}

void WrappedPipeEndpoint::AsyncSendPacket_handler(uint32_t id, const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                  const RR_SHARED_PTR<AsyncUInt32ReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(0, err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(id, err3));
}

RR_INTRUSIVE_PTR<MessageElement> WrappedPipeEndpoint::ReceivePacket()
{
    return rr_cast<MessageElement>(ReceivePacketBase());
}

RR_INTRUSIVE_PTR<MessageElement> WrappedPipeEndpoint::PeekNextPacket()
{
    return rr_cast<MessageElement>(PeekPacketBase());
}

RR_INTRUSIVE_PTR<MessageElement> WrappedPipeEndpoint::ReceivePacketWait(int32_t timeout)
{
    return rr_cast<MessageElement>(ReceivePacketBaseWait(timeout));
}

RR_INTRUSIVE_PTR<MessageElement> WrappedPipeEndpoint::PeekNextPacketWait(int32_t timeout)
{
    return rr_cast<MessageElement>(PeekPacketBaseWait(timeout));
}

WrappedTryReceivePacketWaitResult WrappedPipeEndpoint::TryReceivePacketWait(int32_t timeout, bool peek)
{
    RR_INTRUSIVE_PTR<RRValue> o;
    WrappedTryReceivePacketWaitResult res;
    res.res = TryReceivePacketBaseWait(o, timeout, peek);
    if (!res.res)
    {
        return res;
    }

    res.packet = rr_cast<MessageElement>(o);
    return res;
}

// Releases a director when it goes out of scope. Used after the closed callback, the last callback of a
// pipe endpoint or wire connection, so the director (which usually references the wrapping object) does not
// keep the endpoint alive when it was closed by the peer instead of by Close(). Sets closed, so that SetRRDirector()
// does not keep a director that is set after this
template <typename T>
class WrappedReleaseDirectorOnExit
{
  public:
    WrappedReleaseDirectorOnExit(boost::shared_mutex& lock, boost::shared_ptr<T>& director, bool& closed)
        : lock(lock), director(director), closed(closed)
    {}
    ~WrappedReleaseDirectorOnExit()
    {
        boost::shared_ptr<T> director1;
        {
            boost::unique_lock<boost::shared_mutex> lock1(lock);
            closed = true;
            director1.swap(director);
        }
    }

  private:
    boost::shared_mutex& lock;
    boost::shared_ptr<T>& director;
    bool& closed;
};

WrappedPipeEndpoint::WrappedPipeEndpoint(const RR_SHARED_PTR<PipeBase>& parent, int32_t index, uint32_t endpoint,
                                         const RR_SHARED_PTR<TypeDefinition>& type, bool unreliable,
                                         MemberDefinition_Direction direction)
    : PipeEndpointBase(parent, index, endpoint, unreliable, direction)
{
    this->Type = type;
    director_closed = false;
}

void WrappedPipeEndpoint::fire_PipeEndpointClosedCallback()
{
    try
    {
        boost::shared_lock<boost::shared_mutex> lock(RR_Director_lock);

        RR_SHARED_PTR<WrappedPipeBroadcaster> b = broadcaster.lock();
        if (b)
        {
            RR_SHARED_PTR<detail::PipeBroadcasterBase_connected_endpoint> cep = broadcaster_cep.lock();
            if (cep)
            {
                b->EndpointClosedBase(cep);
            }
        }
    }
    catch (std::exception&)
    {}

    WrappedReleaseDirectorOnExit<WrappedPipeEndpointDirector> release_director(RR_Director_lock, RR_Director,
                                                                               director_closed);
    DIRECTOR_CALL3(WrappedPipeEndpointDirector, RR_Director2->PipeEndpointClosedCallback());
}

void WrappedPipeEndpoint::fire_PacketReceivedEvent()
{
    DIRECTOR_CALL3(WrappedPipeEndpointDirector, RR_Director2->PacketReceivedEvent());
}

void WrappedPipeEndpoint::fire_PacketAckReceivedEvent(uint32_t packetnum)
{
    try
    {
        boost::shared_lock<boost::shared_mutex> lock(RR_Director_lock);

        RR_SHARED_PTR<WrappedPipeBroadcaster> b = broadcaster.lock();
        if (b)
        {
            RR_SHARED_PTR<detail::PipeBroadcasterBase_connected_endpoint> cep = broadcaster_cep.lock();
            if (cep)
            {
                b->PacketAckReceivedBase(cep, packetnum);
            }
        }
    }
    catch (std::exception&)
    {}

    DIRECTOR_CALL3(WrappedPipeEndpointDirector, RR_Director2->PacketAckReceivedEvent(packetnum));
}

// WrappedPipeClient

void WrappedPipeEndpoint::SetRRDirector(WrappedPipeEndpointDirector* director, int32_t id)
{
    boost::shared_ptr<WrappedPipeEndpointDirector> director2(
        director, boost::bind(&ReleaseDirector<WrappedPipeEndpointDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    // The closed callback can run before the director is set. It was the last callback, so nothing would release the
    // director later. Release it after the lock
    if (director_closed)
        return;
    this->RR_Director.swap(director2);
}

RR_SHARED_PTR<WrappedServiceStub> WrappedPipeEndpoint::GetStub()
{
    RR_SHARED_PTR<PipeBase> p = parent.lock();
    if (!p)
        throw InvalidOperationException("Invalid stub");
    RR_SHARED_PTR<PipeClientBase> p1 = RR_DYNAMIC_POINTER_CAST<PipeClientBase>(p);
    if (!p1)
        throw InvalidOperationException("Invalid stub");
    return RR_DYNAMIC_POINTER_CAST<WrappedServiceStub>(p1->GetStub());
}

void WrappedPipeEndpoint::Close()
{
    boost::shared_ptr<WrappedPipeEndpointDirector> director1;

    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    PipeEndpointBase::Close();
}

void WrappedPipeEndpoint::AsyncClose(int32_t timeout, AsyncVoidReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    boost::shared_ptr<WrappedPipeEndpointDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    PipeEndpointBase::AsyncClose(boost::bind(&WrappedPipeEndpoint::AsyncClose_handler,
                                             rr_cast<WrappedPipeEndpoint>(shared_from_this()),
                                             RR_BOOST_PLACEHOLDERS(_1), sphandler),
                                 timeout);
}

void WrappedPipeEndpoint::AsyncClose_handler(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                             const RR_SHARED_PTR<AsyncVoidReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(err3));
}

WrappedPipeEndpoint::~WrappedPipeEndpoint() {}

void WrappedPipeEndpoint::SetPipeBroadcaster(const RR_SHARED_PTR<WrappedPipeBroadcaster>& broadcaster,
                                             const RR_SHARED_PTR<detail::PipeBroadcasterBase_connected_endpoint>& cep)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_SHARED_PTR<WrappedPipeBroadcaster> broadcaster1 = this->broadcaster.lock();
    if (broadcaster1)
        throw InvalidOperationException("PipeBroadcaster already set");

    this->broadcaster = broadcaster;
    this->broadcaster_cep = cep;
}

RR_SHARED_PTR<WrappedPipeEndpoint> WrappedPipeClient::Connect(int32_t index)
{
    RR_SHARED_PTR<detail::sync_async_handler<PipeEndpointBase> > t =
        RR_MAKE_SHARED<detail::sync_async_handler<PipeEndpointBase> >();
    AsyncConnect_internal(index,
                          boost::bind(&detail::sync_async_handler<PipeEndpointBase>::operator(), t,
                                      RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)),
                          GetNode()->GetRequestTimeout());
    return boost::dynamic_pointer_cast<WrappedPipeEndpoint>(t->end());
}

void WrappedPipeClient::AsyncConnect(int32_t index, int32_t timeout, AsyncPipeEndpointReturnDirector* handler,
                                     int32_t id)
{
    RR_SHARED_PTR<AsyncPipeEndpointReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncPipeEndpointReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncConnect_internal(index,
                          boost::bind(&WrappedPipeClient::AsyncConnect_handler,
                                      rr_cast<WrappedPipeClient>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                      RR_BOOST_PLACEHOLDERS(_2), sphandler),
                          timeout);
}

void WrappedPipeClient::AsyncConnect_handler(const RR_SHARED_PTR<PipeEndpointBase>& ep,
                                             const RR_SHARED_PTR<RobotRaconteurException>& err,
                                             const RR_SHARED_PTR<AsyncPipeEndpointReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedPipeEndpoint>(), err2));
        return;
    }

    RR_SHARED_PTR<WrappedPipeEndpoint> ep2 = boost::dynamic_pointer_cast<WrappedPipeEndpoint>(ep);

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(ep2, err3));
}

WrappedPipeClient::WrappedPipeClient(const std::string& name, const RR_SHARED_PTR<ServiceStub>& stub,
                                     const RR_SHARED_PTR<TypeDefinition>& Type, bool unreliable,
                                     MemberDefinition_Direction direction)
    : PipeClientBase(name, stub, unreliable, direction)
{
    this->Type = Type;
    this->rawelements = true;
}

RR_SHARED_PTR<PipeEndpointBase> WrappedPipeClient::CreateNewPipeEndpoint(int32_t index, bool unreliable,
                                                                         MemberDefinition_Direction direction)
{
    return RR_MAKE_SHARED<WrappedPipeEndpoint>(rr_cast<WrappedPipeClient>(shared_from_this()), index, 0, Type,
                                               unreliable, direction);
}

// WrappedPipeServerConnectDirector
void WrappedPipeServerConnectDirector::PipeConnectCallbackFire(const RR_SHARED_PTR<PipeEndpointBase>& e)
{
    boost::shared_ptr<WrappedPipeEndpoint> e2 = rr_cast<WrappedPipeEndpoint>(e);
    DIRECTOR_CALL2(PipeConnectCallback(e2));
}

// WrappedPipeServer
WrappedPipeServer::WrappedPipeServer(const std::string& name, const RR_SHARED_PTR<ServiceSkel>& skel,
                                     const RR_SHARED_PTR<TypeDefinition>& Type, bool unreliable,
                                     MemberDefinition_Direction direction)
    : PipeServerBase(name, skel, unreliable, direction)
{
    this->Type = Type;
    this->rawelements = true;
}

WrappedPipeServer::~WrappedPipeServer() {}

void WrappedPipeServer::Shutdown()
{
    PipeServerBase::Shutdown();

    boost::mutex::scoped_lock lock(callback_lock);
    callback.clear();
}

RR_SHARED_PTR<PipeEndpointBase> WrappedPipeServer::CreateNewPipeEndpoint(int32_t index, uint32_t endpoint,
                                                                         bool unreliable,
                                                                         MemberDefinition_Direction direction)
{
    return RR_MAKE_SHARED<WrappedPipeEndpoint>(rr_cast<WrappedPipeServer>(shared_from_this()), index, endpoint, Type,
                                               unreliable, direction);
}

void WrappedPipeServer::fire_PipeConnectCallback(const RR_SHARED_PTR<PipeEndpointBase>& e)
{
    boost::function<void(const RR_SHARED_PTR<PipeEndpointBase>&)> callback1;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        callback1 = callback;
    }

    if (callback1)
    {
        callback1(e);
    }
}

void WrappedPipeServer::SetWrappedPipeConnectCallback(WrappedPipeServerConnectDirector* director, int32_t id)
{
    boost::mutex::scoped_lock lock(callback_lock);

    if (!director)
    {
        callback.clear();
        return;
    }

    RR_SHARED_PTR<WrappedPipeServerConnectDirector> director1(
        director, boost::bind(&ReleaseDirector<WrappedPipeServerConnectDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    callback =
        boost::bind(&WrappedPipeServerConnectDirector::PipeConnectCallbackFire, director1, RR_BOOST_PLACEHOLDERS(_1));
}

boost::function<void(const RR_SHARED_PTR<PipeEndpointBase>&)> WrappedPipeServer::GetPipeConnectCallback()
{
    boost::mutex::scoped_lock lock(callback_lock);
    return callback;
}

void WrappedPipeServer::SetPipeConnectCallback(boost::function<void(const RR_SHARED_PTR<PipeEndpointBase>&)> function)
{
    boost::mutex::scoped_lock lock(callback_lock);
    callback = function;
}

// WrappedPipeBroadcaster

bool WrappedPipeBroadcasterPredicateDirector::CallPredicate(uint32_t client_endpoint, int32_t index)
{
    bool res;
    DIRECTOR_CALL2(res = Predicate(client_endpoint, index));
    return res;
}

void WrappedPipeBroadcaster::Init(const RR_SHARED_PTR<WrappedPipeServer>& pipe, int32_t maximum_backlog)
{
    copy_element = true;
    InitBase(pipe, maximum_backlog);
}

void WrappedPipeBroadcaster::SendPacket(const RR_INTRUSIVE_PTR<MessageElement>& packet) { SendPacketBase(packet); }

void WrappedPipeBroadcaster::AsyncSendPacket(const RR_INTRUSIVE_PTR<MessageElement>& packet,
                                             AsyncVoidNoErrReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidNoErrReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidNoErrReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    AsyncSendPacketBase(packet,
                        boost::bind(&WrappedPipeBroadcaster::AsyncSendPacket_handler,
                                    RR_STATIC_POINTER_CAST<WrappedPipeBroadcaster>(shared_from_this()), sphandler));
}

void WrappedPipeBroadcaster::AsyncSendPacket_handler(const RR_SHARED_PTR<AsyncVoidNoErrReturnDirector>& handler)
{
    DIRECTOR_CALL2(handler->handler());
}

void WrappedPipeBroadcaster::AttachPipeServerEvents(const RR_SHARED_PTR<PipeServerBase>& p)
{
    RR_SHARED_PTR<WrappedPipeServer> p_T = rr_cast<WrappedPipeServer>(p);
    p_T->SetPipeConnectCallback(
        boost::bind(&WrappedPipeBroadcaster::EndpointConnectedBase, shared_from_this(), RR_BOOST_PLACEHOLDERS(_1)));
}

void WrappedPipeBroadcaster::AttachPipeEndpointEvents(
    const RR_SHARED_PTR<PipeEndpointBase>& ep, const RR_SHARED_PTR<detail::PipeBroadcasterBase_connected_endpoint>& cep)
{
    RR_SHARED_PTR<WrappedPipeEndpoint> ep_T = rr_cast<WrappedPipeEndpoint>(ep);
    ep_T->SetPipeBroadcaster(RR_STATIC_POINTER_CAST<WrappedPipeBroadcaster>(shared_from_this()), cep);
}

void WrappedPipeBroadcaster::SetPredicateDirector(WrappedPipeBroadcasterPredicateDirector* f, int32_t id)
{
    RR_SHARED_PTR<WrappedPipeBroadcasterPredicateDirector> f_sp(
        f, boost::bind(&ReleaseDirector<WrappedPipeBroadcasterPredicateDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    this->SetPredicate(boost::bind(&WrappedPipeBroadcasterPredicateDirector::CallPredicate, f_sp,
                                   RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
}

// WrappedWireConnection
RR_INTRUSIVE_PTR<MessageElement> WrappedWireConnection::GetInValue()
{
    return RRPrimUtil<RR_INTRUSIVE_PTR<MessageElement> >::PreUnpack(GetInValueBase());
}

RR_INTRUSIVE_PTR<MessageElement> WrappedWireConnection::GetOutValue()
{
    return RRPrimUtil<RR_INTRUSIVE_PTR<MessageElement> >::PreUnpack(GetOutValueBase());
}

void WrappedWireConnection::SetOutValue(const RR_INTRUSIVE_PTR<MessageElement>& value)
{
    SetOutValueBase(RRPrimUtil<RR_INTRUSIVE_PTR<MessageElement> >::PrePack(value));
}

WrappedWireConnection::WrappedWireConnection(const RR_SHARED_PTR<WireBase>& parent, uint32_t endpoint,
                                             const RR_SHARED_PTR<TypeDefinition>& Type,
                                             MemberDefinition_Direction direction)
    : WireConnectionBase(parent, endpoint, direction)
{
    this->Type = Type;
    director_closed = false;
}

void WrappedWireConnection::fire_WireValueChanged(const RR_INTRUSIVE_PTR<RRValue>& value, TimeSpec time)
{
    RR_SHARED_PTR<WrappedWireUnicastReceiver> r;
    {
        // SetWireUnicastReceiver writes it under RR_Director_lock
        boost::shared_lock<boost::shared_mutex> lock(RR_Director_lock);
        r = unicast_receiver.lock();
    }
    if (r)
    {
        r->ConnectionInValueChanged(RR_DYNAMIC_POINTER_CAST<WrappedWireConnection>(shared_from_this()),
                                    RR_DYNAMIC_POINTER_CAST<MessageElement>(value), time);
    }

    RR_INTRUSIVE_PTR<MessageElement> m = RRPrimUtil<RR_INTRUSIVE_PTR<MessageElement> >::PreUnpack(value);
    DIRECTOR_CALL3(WrappedWireConnectionDirector, RR_Director2->WireValueChanged(m, time));
}

void WrappedWireConnection::fire_WireClosedCallback()
{
    try
    {
        boost::shared_lock<boost::shared_mutex> lock(RR_Director_lock);

        RR_SHARED_PTR<WrappedWireBroadcaster> b = broadcaster.lock();
        if (b)
        {
            RR_SHARED_PTR<detail::WireBroadcaster_connected_connection> cep = broadcaster_cep.lock();
            if (cep)
            {
                b->ConnectionClosedBase(cep);
            }
        }
    }
    catch (std::exception&)
    {}

    try
    {
        boost::shared_lock<boost::shared_mutex> lock(RR_Director_lock);
        RR_SHARED_PTR<WrappedWireUnicastReceiver> r = unicast_receiver.lock();
        if (r)
        {
            r->ConnectionClosed(RR_DYNAMIC_POINTER_CAST<WrappedWireConnection>(shared_from_this()));
        }
    }
    catch (std::exception&)
    {}

    WrappedReleaseDirectorOnExit<WrappedWireConnectionDirector> release_director(RR_Director_lock, RR_Director,
                                                                                 director_closed);
    DIRECTOR_CALL3(WrappedWireConnectionDirector, RR_Director2->WireConnectionClosedCallback());
}

void WrappedWireConnection::SetRRDirector(WrappedWireConnectionDirector* director, int32_t id)
{
    boost::shared_ptr<WrappedWireConnectionDirector> director2(
        director, boost::bind(&ReleaseDirector<WrappedWireConnectionDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    // The closed callback can run before the director is set. It was the last callback, so nothing would release the
    // director later. Release it after the lock
    if (director_closed)
        return;
    this->RR_Director.swap(director2);
}

RR_SHARED_PTR<WrappedServiceStub> WrappedWireConnection::GetStub()
{
    RR_SHARED_PTR<WireBase> w = parent.lock();
    if (!w)
        throw InvalidOperationException("Invalid stub");
    RR_SHARED_PTR<WireClientBase> w2 = RR_DYNAMIC_POINTER_CAST<WireClientBase>(w);
    if (!w2)
        throw InvalidOperationException("Invalid stub");
    return RR_DYNAMIC_POINTER_CAST<WrappedServiceStub>(w2->GetStub());
}

WrappedWireConnection::~WrappedWireConnection() {}

void WrappedWireConnection::Close()
{

    boost::shared_ptr<WrappedWireConnectionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    WireConnectionBase::Close();
}

void WrappedWireConnection::AsyncClose(int32_t timeout, AsyncVoidReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    boost::shared_ptr<WrappedWireConnectionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    WireConnectionBase::AsyncClose(boost::bind(&WrappedWireConnection::AsyncClose_handler,
                                               rr_cast<WrappedWireConnection>(shared_from_this()),
                                               RR_BOOST_PLACEHOLDERS(_1), sphandler),
                                   timeout);
}

void WrappedWireConnection::AsyncClose_handler(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<AsyncVoidReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(err3));
}

void WrappedWireConnection::SetWireBroadcaster(const RR_SHARED_PTR<WrappedWireBroadcaster>& broadcaster,
                                               const RR_SHARED_PTR<detail::WireBroadcaster_connected_connection>& cep)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_SHARED_PTR<WrappedWireBroadcaster> broadcaster1 = this->broadcaster.lock();
    if (broadcaster1)
        throw InvalidOperationException("WireBroadcaster already set");

    this->broadcaster = broadcaster;
    this->broadcaster_cep = cep;
}

void WrappedWireConnection::SetWireUnicastReceiver(const RR_SHARED_PTR<WrappedWireUnicastReceiver>& receiver)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_SHARED_PTR<WrappedWireUnicastReceiver> receiver1 = this->unicast_receiver.lock();
    if (receiver1)
        throw InvalidOperationException("WireUnicastReceiver already set");

    this->unicast_receiver = receiver;
}

TryGetValueResult WrappedWireConnection::TryGetInValue()
{
    RR_INTRUSIVE_PTR<RRValue> value1;
    TryGetValueResult res;
    res.res = TryGetInValueBase(value1, res.ts);
    if (!res.res)
    {
        return res;
    }

    res.value = RR_DYNAMIC_POINTER_CAST<MessageElement>(value1);
    res.res = true;
    return res;
}

TryGetValueResult WrappedWireConnection::TryGetOutValue()
{
    RR_INTRUSIVE_PTR<RRValue> value1;
    TryGetValueResult res;
    res.res = TryGetOutValueBase(value1, res.ts);
    if (!res.res)
    {
        return res;
    }

    res.value = RR_DYNAMIC_POINTER_CAST<MessageElement>(value1);
    res.res = true;
    return res;
}

// WrappedWireClient

boost::function<void(const RR_SHARED_PTR<WrappedWireConnection>&)> WrappedWireClient::GetWireConnectCallback()
{
    throw InvalidOperationException("Not valid for client");
}

void WrappedWireClient::SetWireConnectCallback(
    boost::function<void(const RR_SHARED_PTR<WrappedWireConnection>&)> function)
{
    throw InvalidOperationException("Not valid for client");
}

RR_SHARED_PTR<WrappedWireConnection> WrappedWireClient::Connect()
{
    RR_SHARED_PTR<detail::sync_async_handler<WireConnectionBase> > t =
        RR_MAKE_SHARED<detail::sync_async_handler<WireConnectionBase> >();
    AsyncConnect_internal(boost::bind(&detail::sync_async_handler<WireConnectionBase>::operator(), t,
                                      RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)),
                          GetNode()->GetRequestTimeout());
    return boost::dynamic_pointer_cast<WrappedWireConnection>(t->end());
}

void WrappedWireClient::AsyncConnect(int32_t timeout, AsyncWireConnectionReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncWireConnectionReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncWireConnectionReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncConnect_internal(boost::bind(&WrappedWireClient::AsyncConnect_handler,
                                      rr_cast<WrappedWireClient>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                      RR_BOOST_PLACEHOLDERS(_2), sphandler),
                          timeout);
}

void WrappedWireClient::AsyncConnect_handler(const RR_SHARED_PTR<WireConnectionBase>& ep,
                                             const RR_SHARED_PTR<RobotRaconteurException>& err,
                                             const RR_SHARED_PTR<AsyncWireConnectionReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedWireConnection>(), err2));
        return;
    }

    RR_SHARED_PTR<WrappedWireConnection> ep2 = boost::dynamic_pointer_cast<WrappedWireConnection>(ep);

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(ep2, err3));
}

WrappedWireClient::WrappedWireClient(const std::string& name, const RR_SHARED_PTR<ServiceStub>& stub,
                                     const RR_SHARED_PTR<TypeDefinition>& Type, MemberDefinition_Direction direction)
    : WireClientBase(name, stub, direction)
{
    this->Type = Type;
    this->rawelements = true;
}

RR_SHARED_PTR<WireConnectionBase> WrappedWireClient::CreateNewWireConnection(MemberDefinition_Direction direction)
{
    return RR_MAKE_SHARED<WrappedWireConnection>(rr_cast<WrappedWireClient>(shared_from_this()), 0, Type, direction);
}

RR_INTRUSIVE_PTR<MessageElement> WrappedWireClient::PeekInValue(TimeSpec& ts)
{
    return RR_DYNAMIC_POINTER_CAST<MessageElement>(PeekInValueBase(ts));
}
RR_INTRUSIVE_PTR<MessageElement> WrappedWireClient::PeekOutValue(TimeSpec& ts)
{
    return RR_DYNAMIC_POINTER_CAST<MessageElement>(PeekOutValueBase(ts));
}
void WrappedWireClient::PokeOutValue(const RR_INTRUSIVE_PTR<MessageElement>& value) { PokeOutValueBase(value); }

void WrappedWireClient::AsyncPeekInValue(int32_t timeout, AsyncWirePeekReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncWirePeekReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncWirePeekReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncPeekInValueBase(boost::bind(&WrappedWireClient::AsyncPeekValue_handler,
                                     rr_cast<WrappedWireClient>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                     RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3), sphandler),
                         timeout);
}
void WrappedWireClient::AsyncPeekOutValue(int32_t timeout, AsyncWirePeekReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncWirePeekReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncWirePeekReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncPeekOutValueBase(boost::bind(&WrappedWireClient::AsyncPeekValue_handler,
                                      rr_cast<WrappedWireClient>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                      RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3), sphandler),
                          timeout);
}
void WrappedWireClient::AsyncPokeOutValue(const RR_INTRUSIVE_PTR<MessageElement>& value, int32_t timeout,
                                          AsyncVoidReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncPokeOutValueBase(value,
                          boost::bind(&WrappedWireClient::AsyncPokeValue_handler,
                                      rr_cast<WrappedWireClient>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                                      sphandler),
                          timeout);
}

void WrappedWireClient::AsyncPeekValue_handler(const RR_INTRUSIVE_PTR<RRValue>& value, const TimeSpec& ts,
                                               const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<AsyncWirePeekReturnDirector>& handler)
{
    if (err)
    {
        RR_INTRUSIVE_PTR<MessageElement> el;
        TimeSpec ts;
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(el, ts, err2));
        return;
    }

    HandlerErrorInfo err3;
    RR_INTRUSIVE_PTR<MessageElement> value2 = RR_DYNAMIC_POINTER_CAST<MessageElement>(value);
    DIRECTOR_CALL2(handler->handler(value2, ts, err3));
}
void WrappedWireClient::AsyncPokeValue_handler(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<AsyncVoidReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(err3));
}

void WrappedWireServerConnectDirector::WireConnectCallbackFire(const RR_SHARED_PTR<WireConnectionBase>& e)
{
    boost::shared_ptr<WrappedWireConnection> e2 = rr_cast<WrappedWireConnection>(e);
    DIRECTOR_CALL2(WireConnectCallback(e2));
}

WrappedWireServer::WrappedWireServer(const std::string& name, const RR_SHARED_PTR<ServiceSkel>& skel,
                                     const RR_SHARED_PTR<TypeDefinition>& Type, MemberDefinition_Direction direction)
    : WireServerBase(name, skel, direction)
{
    this->Type = Type;
    this->rawelements = true;
}

WrappedWireServer::~WrappedWireServer() {}

RR_SHARED_PTR<WireConnectionBase> WrappedWireServer::CreateNewWireConnection(uint32_t endpoint,
                                                                             MemberDefinition_Direction direction)
{
    return RR_MAKE_SHARED<WrappedWireConnection>(rr_cast<WrappedWireServer>(shared_from_this()), endpoint, Type,
                                                 direction);
}

void WrappedWireServer::fire_WireConnectCallback(const RR_SHARED_PTR<WireConnectionBase>& e)
{
    boost::function<void(const RR_SHARED_PTR<WireConnectionBase>&)> callback1;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        callback1 = callback;
    }

    if (callback1)
    {
        callback1(e);
    }
}

void WrappedWireServer::SetWrappedWireConnectCallback(WrappedWireServerConnectDirector* director, int32_t id)
{
    boost::mutex::scoped_lock lock(callback_lock);

    if (!director)
    {
        callback.clear();
        return;
    }

    RR_SHARED_PTR<WrappedWireServerConnectDirector> director1(
        director, boost::bind(&ReleaseDirector<WrappedWireServerConnectDirector>, RR_BOOST_PLACEHOLDERS(_1), id));

    callback =
        boost::bind(&WrappedWireServerConnectDirector::WireConnectCallbackFire, director1, RR_BOOST_PLACEHOLDERS(_1));
}

void WrappedWireServer::SetWireConnectCallback(boost::function<void(const RR_SHARED_PTR<WireConnectionBase>&)> function)
{
    boost::mutex::scoped_lock lock(callback_lock);
    callback = function;
}

void WrappedWireServer::SetWireWrappedPeekPokeCallbacks(
    const RR_SHARED_PTR<IWrappedWirePeekPokeCallbacks>& peek_poke_callbacks)
{
    boost::mutex::scoped_lock lock(callback_lock);
    wrapped_peek_poke_callbacks = peek_poke_callbacks;
}

void WrappedWireServer::Shutdown()
{
    WireServerBase::Shutdown();
    RR_SHARED_PTR<IWrappedWirePeekPokeCallbacks> cb;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        cb = wrapped_peek_poke_callbacks.lock();
        callback.clear();
        peek_invalue_director.reset();
        peek_outvalue_director.reset();
        poke_outvalue_director.reset();
    }
    if (cb)
    {
        cb->ReleaseCallbacks();
    }
}

void WrappedWireServer::SetPeekInValueCallback(WrappedWireServerPeekValueDirector* director, int32_t id)
{
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> spdirector;
    if (director)
    {
        spdirector.reset(
            director, boost::bind(&ReleaseDirector<WrappedWireServerPeekValueDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    }
    // do_PeekInValue/do_PeekOutValue and Shutdown use the director under callback_lock
    boost::mutex::scoped_lock lock(callback_lock);
    peek_invalue_director.swap(spdirector);
}
void WrappedWireServer::SetPeekOutValueCallback(WrappedWireServerPeekValueDirector* director, int32_t id)
{
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> spdirector;
    if (director)
    {
        spdirector.reset(
            director, boost::bind(&ReleaseDirector<WrappedWireServerPeekValueDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    }
    // do_PeekInValue/do_PeekOutValue and Shutdown use the director under callback_lock
    boost::mutex::scoped_lock lock(callback_lock);
    peek_outvalue_director.swap(spdirector);
}
void WrappedWireServer::SetPokeOutValueCallback(WrappedWireServerPokeValueDirector* director, int32_t id)
{
    RR_SHARED_PTR<WrappedWireServerPokeValueDirector> spdirector;
    if (director)
    {
        spdirector.reset(
            director, boost::bind(&ReleaseDirector<WrappedWireServerPokeValueDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    }
    // do_PokeOutValue and Shutdown use the director under callback_lock
    boost::mutex::scoped_lock lock(callback_lock);
    poke_outvalue_director.swap(spdirector);
}

RR_INTRUSIVE_PTR<RRValue> WrappedWireServer::do_PeekInValue(const uint32_t& ep)
{
    // Copy the callbacks under the lock and call them without it: a Python callback may call back into this wire
    // server, and other clients' requests should not wait for it
    RR_SHARED_PTR<IWrappedWirePeekPokeCallbacks> cb;
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> director;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        cb = wrapped_peek_poke_callbacks.lock();
        director = peek_invalue_director;
    }
    if (cb)
    {
        return cb->do_PeekInValue(ep);
    }
    if (director)
    {
        RR_INTRUSIVE_PTR<MessageElement> el;
        DIRECTOR_CALL2(el = director->PeekValue(ep));
        return el;
    }

    throw InvalidOperationException("");
}

RR_INTRUSIVE_PTR<RRValue> WrappedWireServer::do_PeekOutValue(const uint32_t& ep)
{
    // Copy the callbacks under the lock and call them without it: a Python callback may call back into this wire
    // server, and other clients' requests should not wait for it
    RR_SHARED_PTR<IWrappedWirePeekPokeCallbacks> cb;
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> director;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        cb = wrapped_peek_poke_callbacks.lock();
        director = peek_outvalue_director;
    }
    if (cb)
    {
        return cb->do_PeekOutValue(ep);
    }
    if (director)
    {
        RR_INTRUSIVE_PTR<MessageElement> el;
        DIRECTOR_CALL2(el = director->PeekValue(ep))
        return el;
    }

    throw InvalidOperationException("");
}

void WrappedWireServer::do_PokeOutValue(const RR_INTRUSIVE_PTR<RRValue>& value, const TimeSpec& ts, const uint32_t& ep)
{
    // Copy the callbacks under the lock and call them without it (see do_PeekInValue)
    RR_SHARED_PTR<IWrappedWirePeekPokeCallbacks> cb;
    RR_SHARED_PTR<WrappedWireServerPokeValueDirector> director;
    {
        boost::mutex::scoped_lock lock(callback_lock);
        cb = wrapped_peek_poke_callbacks.lock();
        director = poke_outvalue_director;
    }
    if (cb)
    {
        cb->do_PokeOutValue(value, ts, ep);
        return;
    }
    if (director)
    {
        RR_INTRUSIVE_PTR<MessageElement> el = RR_DYNAMIC_POINTER_CAST<MessageElement>(value);
        DIRECTOR_CALL2(director->PokeValue(el, ts, ep));
        return;
    }

    throw InvalidOperationException("");
}

bool WrappedWireBroadcasterPredicateDirector::CallPredicate(uint32_t client_endpoint)
{
    bool res;
    DIRECTOR_CALL2(res = Predicate(client_endpoint));
    return res;
}

void WrappedWireBroadcaster::Init(const RR_SHARED_PTR<WrappedWireServer>& wire)
{
    copy_element = true;
    InitBase(wire);
}

void WrappedWireBroadcaster::SetOutValue(const RR_INTRUSIVE_PTR<MessageElement>& value) { SetOutValueBase(value); }

void WrappedWireBroadcaster::AttachWireServerEvents(const RR_SHARED_PTR<WireServerBase>& w)
{
    RR_SHARED_PTR<WrappedWireServer> w_T = rr_cast<WrappedWireServer>(w);
    w_T->SetWireConnectCallback(
        boost::bind(&WrappedWireBroadcaster::ConnectionConnectedBase, shared_from_this(), RR_BOOST_PLACEHOLDERS(_1)));
    w_T->SetWireWrappedPeekPokeCallbacks(RR_DYNAMIC_POINTER_CAST<IWrappedWirePeekPokeCallbacks>(shared_from_this()));
}

void WrappedWireBroadcaster::AttachWireConnectionEvents(
    const RR_SHARED_PTR<WireConnectionBase>& w, const RR_SHARED_PTR<detail::WireBroadcaster_connected_connection>& cep)
{
    RR_SHARED_PTR<WrappedWireConnection> w_T = rr_cast<WrappedWireConnection>(w);
    w_T->SetWireBroadcaster(RR_STATIC_POINTER_CAST<WrappedWireBroadcaster>(shared_from_this()), cep);
}

void WrappedWireBroadcaster::SetPredicateDirector(WrappedWireBroadcasterPredicateDirector* f, int32_t id)
{
    RR_SHARED_PTR<WrappedWireBroadcasterPredicateDirector> f_sp(
        f, boost::bind(&ReleaseDirector<WrappedWireBroadcasterPredicateDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    this->SetPredicate(
        boost::bind(&WrappedWireBroadcasterPredicateDirector::CallPredicate, f_sp, RR_BOOST_PLACEHOLDERS(_2)));
}

void WrappedWireBroadcaster::SetPeekInValueCallback(WrappedWireServerPeekValueDirector* director, int32_t id)
{
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> spdirector;
    if (director)
    {
        spdirector.reset(
            director, boost::bind(&ReleaseDirector<WrappedWireServerPeekValueDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    }
    // do_PeekInValue reads the director under connected_wires_lock
    boost::mutex::scoped_lock lock(connected_wires_lock);
    peek_invalue_director.swap(spdirector);
}

void WrappedWireBroadcaster::ReleaseCallbacks() { SetPeekInValueCallback(NULL, 0); }

RR_INTRUSIVE_PTR<RRValue> WrappedWireBroadcaster::do_PeekInValue(const uint32_t& ep)
{
    RR_SHARED_PTR<WrappedWireServerPeekValueDirector> peek_invalue_director1;
    boost::mutex::scoped_lock lock(connected_wires_lock);
    peek_invalue_director1 = peek_invalue_director;
    if (peek_invalue_director1)
    {
        lock.unlock();
        RR_INTRUSIVE_PTR<MessageElement> el;
        DIRECTOR_CALL2(el = peek_invalue_director1->PeekValue(ep));
        return el;
    }

    if (!out_value_valid)
        throw ValueNotSetException("Value not set");
    RR_INTRUSIVE_PTR<MessageElement> value2 = ShallowCopyMessageElement(rr_cast<MessageElement>(out_value));
    return value2;
}
RR_INTRUSIVE_PTR<RRValue> WrappedWireBroadcaster::do_PeekOutValue(const uint32_t& ep)
{
    throw ReadOnlyMemberException("Read only member");
}
void WrappedWireBroadcaster::do_PokeOutValue(const RR_INTRUSIVE_PTR<RRValue>& value, const TimeSpec& ts,
                                             const uint32_t& ep)
{
    throw ReadOnlyMemberException("Read only member");
}

void WrappedWireUnicastReceiver::Init(const RR_SHARED_PTR<WrappedWireServer>& server)
{
    RR_SHARED_PTR<wireserver_type> wire_server = RR_DYNAMIC_POINTER_CAST<wireserver_type>(server);
    if (!wire_server)
        throw InvalidOperationException("WireServer required for WireUnicastReceiver");
    this->wire = wire_server;
    wire_server->SetWireConnectCallback(boost::bind(
        &WrappedWireUnicastReceiver::WrappedConnectionConnected,
        RR_DYNAMIC_POINTER_CAST<WrappedWireUnicastReceiver>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1)));
    wire_server->SetWireWrappedPeekPokeCallbacks(
        RR_DYNAMIC_POINTER_CAST<IWrappedWirePeekPokeCallbacks>(shared_from_this()));
    in_value_lifespan = -1;
}

void WrappedWireUnicastReceiver::WrappedConnectionConnected(const RR_SHARED_PTR<WireConnectionBase>& connection)
{
    RR_SHARED_PTR<WrappedWireConnection> connection1 = RR_DYNAMIC_POINTER_CAST<WrappedWireConnection>(connection);
    RR_SHARED_PTR<WrappedWireConnection> old_connection;
    {
        boost::mutex::scoped_lock lock(this_lock);
        old_connection.swap(active_connection);
        active_connection = connection1;
    }
    connection1->SetWireUnicastReceiver(RR_DYNAMIC_POINTER_CAST<WrappedWireUnicastReceiver>(shared_from_this()));
    // Close the previous connection without this_lock: Close() waits for the close to complete, and every client's
    // peek and poke on this receiver takes this_lock
    if (old_connection)
    {
        try
        {
            old_connection->Close();
        }
        catch (std::exception&)
        {}
    }
}

RR_INTRUSIVE_PTR<RRValue> WrappedWireUnicastReceiver::do_PeekInValue(const uint32_t& ep) { return ClientPeekInValue(); }

RR_INTRUSIVE_PTR<RRValue> WrappedWireUnicastReceiver::do_PeekOutValue(const uint32_t& ep)
{
    return ClientPeekOutValue();
}

void WrappedWireUnicastReceiver::do_PokeOutValue(const RR_INTRUSIVE_PTR<RRValue>& value, const TimeSpec& ts,
                                                 const uint32_t& ep)
{
    ClientPokeOutValue(rr_cast<MessageElement>(value), ts, ep);
}

void WrappedWireUnicastReceiver::AddInValueChangedListener(WrappedWireServerPokeValueDirector* director, int32_t id)
{
    RR_SHARED_PTR<WrappedWireServerPokeValueDirector> spdirector(
        director, boost::bind(&ReleaseDirector<WrappedWireServerPokeValueDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    InValueChanged.connect(boost::bind(&WrappedWireUnicastReceiver::ValueChanged, RR_BOOST_PLACEHOLDERS(_1),
                                       RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3), spdirector));
}

void WrappedWireUnicastReceiver::ValueChanged(const RR_INTRUSIVE_PTR<MessageElement>& m, const TimeSpec& ts,
                                              const uint32_t& ep,
                                              const RR_SHARED_PTR<WrappedWireServerPokeValueDirector>& spdirector)
{
    DIRECTOR_CALL2(spdirector->PokeValue(m, ts, ep))
}

bool WrappedWireUnicastReceiver::TryGetInValue(WrappedService_typed_packet& val, TimeSpec& time)
{
    uint32_t client;

    RR_INTRUSIVE_PTR<MessageElement> packet1;
    bool ret = WireUnicastReceiverBase::TryGetInValue(packet1, time, client);
    if (!ret)
        return false;
    val.packet = RR_STATIC_POINTER_CAST<MessageElement>(packet1);
    val.client = client;

    return true;
}

// Generator Function

WrappedGeneratorClient::WrappedGeneratorClient(const std::string& name, int32_t id,
                                               const RR_SHARED_PTR<ServiceStub>& stub)
    : GeneratorClientBase(name, id, stub)
{}

RR_INTRUSIVE_PTR<MessageElement> WrappedGeneratorClient::Next(const RR_INTRUSIVE_PTR<MessageElement>& v)
{
    return NextBase(v);
}

WrappedGeneratorClient_TryGetNextResult WrappedGeneratorClient::TryNext(const RR_INTRUSIVE_PTR<MessageElement>& v)
{
    WrappedGeneratorClient_TryGetNextResult res;
    try
    {
        res.res = true;
        res.value = NextBase(v);
    }
    catch (StopIterationException&)
    {
        res.res = false;
    }
    return res;
}

void WrappedGeneratorClient::AsyncNext(const RR_INTRUSIVE_PTR<MessageElement>& v, int32_t timeout,
                                       AsyncRequestDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncRequestDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncRequestDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    AsyncNextBase(v,
                  boost::bind(&WrappedGeneratorClient::AsyncNext_handler, RR_BOOST_PLACEHOLDERS(_1),
                              RR_BOOST_PLACEHOLDERS(_2), sphandler),
                  timeout);
}

void WrappedGeneratorClient::AsyncNext_handler(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageElement>& m,
                                               const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<AsyncRequestDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_INTRUSIVE_PTR<MessageElement>(), err2));

        return;
    }
    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(m, err3));
}

void WrappedGeneratorClient::AsyncAbort(int32_t timeout, AsyncVoidReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    GeneratorClientBase::AsyncAbort(
        boost::bind(&WrappedGeneratorClient::AsyncAbort_handler, RR_BOOST_PLACEHOLDERS(_1), sphandler), timeout);
}

void WrappedGeneratorClient::AsyncClose(int32_t timeout, AsyncVoidReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncVoidReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    GeneratorClientBase::AsyncClose(
        boost::bind(&WrappedGeneratorClient::AsyncAbort_handler, RR_BOOST_PLACEHOLDERS(_1), sphandler), timeout);
}

void WrappedGeneratorClient::AsyncAbort_handler(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                const RR_SHARED_PTR<AsyncVoidReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(err2));
        return;
    }

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(err3));
}

std::vector<RR_INTRUSIVE_PTR<MessageElement> > WrappedGeneratorClient::NextAll()
{
    std::vector<RR_INTRUSIVE_PTR<MessageElement> > o;
    try
    {
        while (true)
        {
            o.push_back(Next(RR_INTRUSIVE_PTR<MessageElement>()));
        }
    }
    catch (StopIterationException&)
    {}
    return o;
}

WrappedGeneratorServer::WrappedGeneratorServer(const std::string& name, int32_t index,
                                               const RR_SHARED_PTR<ServiceSkel>& skel,
                                               const RR_SHARED_PTR<ServerEndpoint>& ep,
                                               WrappedGeneratorServerDirector* director)
    : GeneratorServerBase(name, index, skel, ep)
{
    this->RR_Director.reset(director, boost::bind(&ReleaseDirector<WrappedGeneratorServerDirector>,
                                                  RR_BOOST_PLACEHOLDERS(_1), director->objectheapid));
}

void WrappedGeneratorServer::CallNext(const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    if (m->Error != MessageErrorType_None)
    {
        boost::shared_ptr<WrappedServiceSkelAsyncAdapter> async_adapter =
            boost::make_shared<WrappedServiceSkelAsyncAdapter>();
        async_adapter->SetHandler(boost::bind(&GeneratorServerBase::CallNext1<int32_t>, 0, RR_BOOST_PLACEHOLDERS(_2),
                                              index, skel, m, RobotRaconteur::ServerEndpoint::GetCurrentEndpoint()));

        try
        {
            if (m->Error == MessageErrorType_StopIteration)
            {
                DIRECTOR_CALL2(RR_Director->Close(async_adapter));
            }
            else
            {
                DIRECTOR_CALL2(RR_Director->Abort(async_adapter));
            }
        }
        catch (std::exception& exp)
        {
            GeneratorServerBase::CallNext1<int32_t>(0, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp), index,
                                                    skel, m, ep);
            return;
        }
        if (!async_adapter->IsAsync())
        {
            GeneratorServerBase::CallNext1<int32_t>(0, RR_SHARED_PTR<RobotRaconteurException>(), index, skel, m, ep);
        }
        return;
    }

    RR_INTRUSIVE_PTR<MessageElement> m2;
    boost::shared_ptr<WrappedServiceSkelAsyncAdapter> async_adapter2 =
        boost::make_shared<WrappedServiceSkelAsyncAdapter>();
    async_adapter2->SetHandler(boost::bind(&GeneratorServerBase::EndAsyncCallNext, skel, RR_BOOST_PLACEHOLDERS(_1),
                                           RR_BOOST_PLACEHOLDERS(_2), index, m,
                                           RobotRaconteur::ServerEndpoint::GetCurrentEndpoint()));

    try
    {
        RR_INTRUSIVE_PTR<MessageElement> m1;
        m->TryFindElement("parameter", m1);
        DIRECTOR_CALL2(m2 = RR_Director->Next(m1, async_adapter2));
        if (m2)
        {
            m2->ElementName = "return";
        }
    }
    catch (std::exception& exp)
    {
        GeneratorServerBase::EndAsyncCallNext(skel, RR_INTRUSIVE_PTR<MessageElement>(),
                                              RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp), index, m, ep);
        return;
    }
    if (!async_adapter2->IsAsync())
    {
        GeneratorServerBase::EndAsyncCallNext(skel, m2, RR_SHARED_PTR<RobotRaconteurException>(), index, m, ep);
    }
}

// Memory Member

#define RR_WAMCU_READ_TYPE(type)                                                                                       \
    RR_SHARED_PTR<ArrayMemory<type> > type##_var = boost::dynamic_pointer_cast<ArrayMemory<type> >(mem);               \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        RR_INTRUSIVE_PTR<RRArray<type> > dat = AllocateRRArray<type>(boost::numeric_cast<size_t>(count));              \
        type##_var->Read(memorypos, dat, 0, count);                                                                    \
        return dat;                                                                                                    \
    }

RR_INTRUSIVE_PTR<RRBaseArray> WrappedArrayMemoryClientUtil::Read(const RR_SHARED_PTR<ArrayMemoryBase>& mem,
                                                                 uint64_t memorypos, uint64_t count)
{
    RR_WAMCU_READ_TYPE(int8_t);
    RR_WAMCU_READ_TYPE(uint8_t);
    RR_WAMCU_READ_TYPE(int16_t);
    RR_WAMCU_READ_TYPE(uint16_t);
    RR_WAMCU_READ_TYPE(int32_t);
    RR_WAMCU_READ_TYPE(uint32_t);
    RR_WAMCU_READ_TYPE(int64_t);
    RR_WAMCU_READ_TYPE(uint64_t);
    RR_WAMCU_READ_TYPE(double);
    RR_WAMCU_READ_TYPE(float);
    RR_WAMCU_READ_TYPE(cdouble);
    RR_WAMCU_READ_TYPE(cfloat);
    RR_WAMCU_READ_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}

#define RR_WAMCU_WRITE_TYPE(type)                                                                                      \
    RR_SHARED_PTR<ArrayMemory<type> > type##_var = boost::dynamic_pointer_cast<ArrayMemory<type> >(mem);               \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        type##_var->Write(memorypos, rr_cast<RRArray<type> >(buffer), bufferpos, count);                               \
        return;                                                                                                        \
    }

void WrappedArrayMemoryClientUtil::Write(const RR_SHARED_PTR<ArrayMemoryBase>& mem, uint64_t memorypos,
                                         const RR_INTRUSIVE_PTR<RRBaseArray>& buffer, uint64_t bufferpos,
                                         uint64_t count)
{
    RR_WAMCU_WRITE_TYPE(int8_t);
    RR_WAMCU_WRITE_TYPE(uint8_t);
    RR_WAMCU_WRITE_TYPE(int16_t);
    RR_WAMCU_WRITE_TYPE(uint16_t);
    RR_WAMCU_WRITE_TYPE(int32_t);
    RR_WAMCU_WRITE_TYPE(uint32_t);
    RR_WAMCU_WRITE_TYPE(int64_t);
    RR_WAMCU_WRITE_TYPE(uint64_t);
    RR_WAMCU_WRITE_TYPE(double);
    RR_WAMCU_WRITE_TYPE(float);
    RR_WAMCU_WRITE_TYPE(cdouble);
    RR_WAMCU_WRITE_TYPE(cfloat);
    RR_WAMCU_WRITE_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}

#define RR_WAMCU_DIRECTION_TYPE(type)                                                                                  \
    RR_SHARED_PTR<ArrayMemoryClient<type> > type##_var = boost::dynamic_pointer_cast<ArrayMemoryClient<type> >(mem);   \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        return type##_var->Direction();                                                                                \
    }

MemberDefinition_Direction WrappedArrayMemoryClientUtil::Direction(const RR_SHARED_PTR<ArrayMemoryBase>& mem)
{
    RR_WAMCU_DIRECTION_TYPE(int8_t);
    RR_WAMCU_DIRECTION_TYPE(uint8_t);
    RR_WAMCU_DIRECTION_TYPE(int16_t);
    RR_WAMCU_DIRECTION_TYPE(uint16_t);
    RR_WAMCU_DIRECTION_TYPE(int32_t);
    RR_WAMCU_DIRECTION_TYPE(uint32_t);
    RR_WAMCU_DIRECTION_TYPE(int64_t);
    RR_WAMCU_DIRECTION_TYPE(uint64_t);
    RR_WAMCU_DIRECTION_TYPE(double);
    RR_WAMCU_DIRECTION_TYPE(float);
    RR_WAMCU_DIRECTION_TYPE(cdouble);
    RR_WAMCU_DIRECTION_TYPE(cfloat);
    RR_WAMCU_DIRECTION_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}

#define RR_WMDAMCU_READ_TYPE(type)                                                                                     \
    RR_SHARED_PTR<MultiDimArrayMemory<type> > type##_var =                                                             \
        boost::dynamic_pointer_cast<MultiDimArrayMemory<type> >(mem);                                                  \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        RR_INTRUSIVE_PTR<RRArray<type> > arraydat = AllocateRRArray<type>(elems);                                      \
                                                                                                                       \
        RR_INTRUSIVE_PTR<RRMultiDimArray<type> > dat =                                                                 \
            AllocateRRMultiDimArray<type>(VectorToRRArray<uint32_t>(count), arraydat);                                 \
                                                                                                                       \
        std::vector<uint64_t> bufferpos(count.size());                                                                 \
        std::fill(bufferpos.begin(), bufferpos.end(), 0);                                                              \
                                                                                                                       \
        type##_var->Read(memorypos, dat, bufferpos, count);                                                            \
                                                                                                                       \
        RR_SHARED_PTR<RRMultiDimArrayUntyped> dat2 = RR_MAKE_SHARED<RRMultiDimArrayUntyped>();                         \
        dat2->Dims = dat->Dims;                                                                                        \
        dat2->Array = dat->Array;                                                                                      \
                                                                                                                       \
        return dat2;                                                                                                   \
    }

RR_SHARED_PTR<RRMultiDimArrayUntyped> WrappedMultiDimArrayMemoryClientUtil::Read(
    const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem, std::vector<uint64_t> memorypos, std::vector<uint64_t> count)
{
    size_t elems = 1;
    for (std::vector<uint64_t>::iterator e = count.begin(); e != count.end(); ++e)
    {
        elems *= boost::numeric_cast<size_t>(*e);
    }

    RR_WMDAMCU_READ_TYPE(int8_t);
    RR_WMDAMCU_READ_TYPE(uint8_t);
    RR_WMDAMCU_READ_TYPE(int16_t);
    RR_WMDAMCU_READ_TYPE(uint16_t);
    RR_WMDAMCU_READ_TYPE(int32_t);
    RR_WMDAMCU_READ_TYPE(uint32_t);
    RR_WMDAMCU_READ_TYPE(int64_t);
    RR_WMDAMCU_READ_TYPE(uint64_t);
    RR_WMDAMCU_READ_TYPE(double);
    RR_WMDAMCU_READ_TYPE(float);
    RR_WMDAMCU_READ_TYPE(cdouble);
    RR_WMDAMCU_READ_TYPE(cfloat);
    RR_WMDAMCU_READ_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}

#define RR_WMDAMCU_WRITE_TYPE(type)                                                                                    \
    RR_SHARED_PTR<MultiDimArrayMemory<type> > type##_var =                                                             \
        boost::dynamic_pointer_cast<MultiDimArrayMemory<type> >(mem);                                                  \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        RR_INTRUSIVE_PTR<RRMultiDimArray<type> > buffer2 = AllocateRRMultiDimArray<type>(                              \
            rr_cast<RRArray<uint32_t> >(buffer->Dims), rr_cast<RRArray<type> >(buffer->Array));                        \
        type##_var->Write(memorypos, buffer2, bufferpos, count);                                                       \
        return;                                                                                                        \
    }

void WrappedMultiDimArrayMemoryClientUtil::Write(const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem,
                                                 std::vector<uint64_t> memorypos,
                                                 const RR_SHARED_PTR<RRMultiDimArrayUntyped>& buffer,
                                                 std::vector<uint64_t> bufferpos, std::vector<uint64_t> count)
{
    RR_WMDAMCU_WRITE_TYPE(int8_t);
    RR_WMDAMCU_WRITE_TYPE(uint8_t);
    RR_WMDAMCU_WRITE_TYPE(int16_t);
    RR_WMDAMCU_WRITE_TYPE(uint16_t);
    RR_WMDAMCU_WRITE_TYPE(int32_t);
    RR_WMDAMCU_WRITE_TYPE(uint32_t);
    RR_WMDAMCU_WRITE_TYPE(int64_t);
    RR_WMDAMCU_WRITE_TYPE(uint64_t);
    RR_WMDAMCU_WRITE_TYPE(double);
    RR_WMDAMCU_WRITE_TYPE(float);
    RR_WMDAMCU_WRITE_TYPE(cdouble);
    RR_WMDAMCU_WRITE_TYPE(cfloat);
    RR_WMDAMCU_WRITE_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}
#define RR_WMDAMCU_DIRECTION_TYPE(type)                                                                                \
    RR_SHARED_PTR<MultiDimArrayMemoryClient<type> > type##_var =                                                       \
        boost::dynamic_pointer_cast<MultiDimArrayMemoryClient<type> >(mem);                                            \
    if (type##_var)                                                                                                    \
    {                                                                                                                  \
        return type##_var->Direction();                                                                                \
    }

MemberDefinition_Direction WrappedMultiDimArrayMemoryClientUtil::Direction(
    const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem)
{
    RR_WMDAMCU_DIRECTION_TYPE(int8_t);
    RR_WMDAMCU_DIRECTION_TYPE(uint8_t);
    RR_WMDAMCU_DIRECTION_TYPE(int16_t);
    RR_WMDAMCU_DIRECTION_TYPE(uint16_t);
    RR_WMDAMCU_DIRECTION_TYPE(int32_t);
    RR_WMDAMCU_DIRECTION_TYPE(uint32_t);
    RR_WMDAMCU_DIRECTION_TYPE(int64_t);
    RR_WMDAMCU_DIRECTION_TYPE(uint64_t);
    RR_WMDAMCU_DIRECTION_TYPE(double);
    RR_WMDAMCU_DIRECTION_TYPE(float);
    RR_WMDAMCU_DIRECTION_TYPE(cdouble);
    RR_WMDAMCU_DIRECTION_TYPE(cfloat);
    RR_WMDAMCU_DIRECTION_TYPE(rr_bool);

    throw DataTypeException("Invalid memory data type");
}

// PodArrayMemory

WrappedPodArrayMemoryClient::WrappedPodArrayMemoryClient(const std::string& membername,
                                                         const RR_SHARED_PTR<ServiceStub>& stub, size_t element_size,
                                                         MemberDefinition_Direction direction)
    : ArrayMemoryClientBase(membername, stub, DataTypes_pod_t, element_size, direction)
{}

void WrappedPodArrayMemoryClient::Read(uint64_t memorypos, WrappedPodArrayMemoryClientBuffer* buffer,
                                       uint64_t bufferpos, uint64_t count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    ReadBase(memorypos, buffer, bufferpos, count);
}

void WrappedPodArrayMemoryClient::Write(uint64_t memorypos, WrappedPodArrayMemoryClientBuffer* buffer,
                                        uint64_t bufferpos, uint64_t count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    WriteBase(memorypos, buffer, bufferpos, count);
}

void WrappedPodArrayMemoryClient::UnpackReadResult(const RR_INTRUSIVE_PTR<MessageElementData>& res, void* buffer,
                                                   uint64_t bufferpos, uint64_t count)
{
    DIRECTOR_CALL2(((WrappedPodArrayMemoryClientBuffer*)buffer)
                       ->UnpackReadResult(rr_cast<MessageElementNestedElementList>(res), bufferpos, count));
}

RR_INTRUSIVE_PTR<MessageElementData> WrappedPodArrayMemoryClient::PackWriteRequest(const void* buffer,
                                                                                   uint64_t bufferpos, uint64_t count)
{
    RR_INTRUSIVE_PTR<MessageElementData> ret;
    DIRECTOR_CALL2(ret = ((WrappedPodArrayMemoryClientBuffer*)buffer)->PackWriteRequest(bufferpos, count));
    return ret;
}

size_t WrappedPodArrayMemoryClient::GetBufferLength(const void* buffer)
{
    uint64_t ret;
    DIRECTOR_CALL2(ret = ((WrappedPodArrayMemoryClientBuffer*)buffer)->GetBufferLength());
    return boost::numeric_cast<size_t>(ret);
}

WrappedPodMultiDimArrayMemoryClient::WrappedPodMultiDimArrayMemoryClient(const std::string& membername,
                                                                         const RR_SHARED_PTR<ServiceStub>& stub,
                                                                         size_t element_size,
                                                                         MemberDefinition_Direction direction)
    : MultiDimArrayMemoryClientBase(membername, stub, DataTypes_pod_t, element_size, direction)
{}
void WrappedPodMultiDimArrayMemoryClient::Read(const std::vector<uint64_t>& memorypos,
                                               WrappedPodMultiDimArrayMemoryClientBuffer* buffer,
                                               const std::vector<uint64_t>& bufferpos,
                                               const std::vector<uint64_t>& count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    ReadBase(memorypos, buffer, bufferpos, count);
}
void WrappedPodMultiDimArrayMemoryClient::Write(const std::vector<uint64_t>& memorypos,
                                                WrappedPodMultiDimArrayMemoryClientBuffer* buffer,
                                                const std::vector<uint64_t>& bufferpos,
                                                const std::vector<uint64_t>& count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    WriteBase(memorypos, buffer, bufferpos, count);
}
void WrappedPodMultiDimArrayMemoryClient::UnpackReadResult(const RR_INTRUSIVE_PTR<MessageElementData>& res,
                                                           void* buffer, const std::vector<uint64_t>& bufferpos,
                                                           const std::vector<uint64_t>& count, uint64_t elemcount)
{
    DIRECTOR_CALL2(((WrappedPodMultiDimArrayMemoryClientBuffer*)buffer)
                       ->UnpackReadResult(rr_cast<MessageElementNestedElementList>(res), bufferpos, count));
}

RR_INTRUSIVE_PTR<MessageElementData> WrappedPodMultiDimArrayMemoryClient::PackWriteRequest(
    const void* buffer, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count, uint64_t elemcount)
{
    RR_INTRUSIVE_PTR<MessageElementData> ret;
    DIRECTOR_CALL2(ret = ((WrappedPodMultiDimArrayMemoryClientBuffer*)buffer)->PackWriteRequest(bufferpos, count));
    return ret;
}

// NamedArrayMemory

WrappedNamedArrayMemoryClient::WrappedNamedArrayMemoryClient(const std::string& membername,
                                                             const RR_SHARED_PTR<ServiceStub>& stub,
                                                             size_t element_size, MemberDefinition_Direction direction)
    : ArrayMemoryClientBase(membername, stub, DataTypes_pod_t, element_size, direction)
{}

void WrappedNamedArrayMemoryClient::Read(uint64_t memorypos, WrappedNamedArrayMemoryClientBuffer* buffer,
                                         uint64_t bufferpos, uint64_t count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    ReadBase(memorypos, buffer, bufferpos, count);
}

void WrappedNamedArrayMemoryClient::Write(uint64_t memorypos, WrappedNamedArrayMemoryClientBuffer* buffer,
                                          uint64_t bufferpos, uint64_t count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    WriteBase(memorypos, buffer, bufferpos, count);
}

void WrappedNamedArrayMemoryClient::UnpackReadResult(const RR_INTRUSIVE_PTR<MessageElementData>& res, void* buffer,
                                                     uint64_t bufferpos, uint64_t count)
{
    DIRECTOR_CALL2(((WrappedNamedArrayMemoryClientBuffer*)buffer)
                       ->UnpackReadResult(rr_cast<MessageElementNestedElementList>(res), bufferpos, count));
}

RR_INTRUSIVE_PTR<MessageElementData> WrappedNamedArrayMemoryClient::PackWriteRequest(const void* buffer,
                                                                                     uint64_t bufferpos, uint64_t count)
{
    RR_INTRUSIVE_PTR<MessageElementData> ret;
    DIRECTOR_CALL2(ret = ((WrappedNamedArrayMemoryClientBuffer*)buffer)->PackWriteRequest(bufferpos, count));
    return ret;
}

size_t WrappedNamedArrayMemoryClient::GetBufferLength(const void* buffer)
{
    uint64_t ret;
    DIRECTOR_CALL2(ret = ((WrappedNamedArrayMemoryClientBuffer*)buffer)->GetBufferLength());
    return boost::numeric_cast<size_t>(ret);
}

WrappedNamedMultiDimArrayMemoryClient::WrappedNamedMultiDimArrayMemoryClient(const std::string& membername,
                                                                             const RR_SHARED_PTR<ServiceStub>& stub,
                                                                             size_t element_size,
                                                                             MemberDefinition_Direction direction)
    : MultiDimArrayMemoryClientBase(membername, stub, DataTypes_pod_t, element_size, direction)
{}
void WrappedNamedMultiDimArrayMemoryClient::Read(const std::vector<uint64_t>& memorypos,
                                                 WrappedNamedMultiDimArrayMemoryClientBuffer* buffer,
                                                 const std::vector<uint64_t>& bufferpos,
                                                 const std::vector<uint64_t>& count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    ReadBase(memorypos, buffer, bufferpos, count);
}
void WrappedNamedMultiDimArrayMemoryClient::Write(const std::vector<uint64_t>& memorypos,
                                                  WrappedNamedMultiDimArrayMemoryClientBuffer* buffer,
                                                  const std::vector<uint64_t>& bufferpos,
                                                  const std::vector<uint64_t>& count)
{
    if (!buffer)
        throw NullValueException("Buffer must not be null");
    WriteBase(memorypos, buffer, bufferpos, count);
}
void WrappedNamedMultiDimArrayMemoryClient::UnpackReadResult(const RR_INTRUSIVE_PTR<MessageElementData>& res,
                                                             void* buffer, const std::vector<uint64_t>& bufferpos,
                                                             const std::vector<uint64_t>& count, uint64_t elemcount)
{
    DIRECTOR_CALL2(((WrappedNamedMultiDimArrayMemoryClientBuffer*)buffer)
                       ->UnpackReadResult(rr_cast<MessageElementNestedElementList>(res), bufferpos, count));
}

RR_INTRUSIVE_PTR<MessageElementData> WrappedNamedMultiDimArrayMemoryClient::PackWriteRequest(
    const void* buffer, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count, uint64_t elemcount)
{
    RR_INTRUSIVE_PTR<MessageElementData> ret;
    DIRECTOR_CALL2(ret = ((WrappedNamedMultiDimArrayMemoryClientBuffer*)buffer)->PackWriteRequest(bufferpos, count));
    return ret;
}

// Service Discovery
ServiceInfo2Wrapped::ServiceInfo2Wrapped(const ServiceInfo2& value)
{
    Name = value.Name;
    RootObjectType = value.RootObjectType;
    RootObjectImplements = value.RootObjectImplements;
    ConnectionURL = value.ConnectionURL;
    NodeID = value.NodeID;
    NodeName = value.NodeName;

    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > map = AllocateEmptyRRMap<std::string, RRValue>();
    map->GetStorageContainer() = value.Attributes;
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> mmap =
        RobotRaconteur::detail::packing::PackMapType<std::string, RRValue>(map, NULL);
    Attributes = CreateMessageElement("value", mmap);
}

std::vector<RobotRaconteur::ServiceInfo2Wrapped> WrappedFindServiceByType(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& servicetype,
    const std::vector<std::string>& transportschemes)
{

    std::vector<ServiceInfo2> dat = node->FindServiceByType(servicetype, transportschemes);
    std::vector<ServiceInfo2Wrapped> ret;
    for (std::vector<ServiceInfo2>::iterator e = dat.begin(); e != dat.end(); ++e)
    {
        ret.push_back(ServiceInfo2Wrapped(*e));
    }
    return ret;
}

std::vector<RobotRaconteur::NodeInfo2> WrappedFindNodeByID(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                                           const NodeID& id,
                                                           const std::vector<std::string>& transportschemes)
{
    return node->FindNodeByID(id, transportschemes);
}

std::vector<RobotRaconteur::NodeInfo2> WrappedFindNodeByName(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                                             const std::string& name,
                                                             const std::vector<std::string>& transportschemes)
{
    return node->FindNodeByName(name, transportschemes);
}

void AsyncServiceInfo2VectorReturn_handler(const RR_SHARED_PTR<std::vector<ServiceInfo2> >& ret,
                                           const RR_SHARED_PTR<AsyncServiceInfo2VectorReturnDirector>& handler)
{
    std::vector<ServiceInfo2Wrapped> ret1;
    if (ret)
    {
        for (std::vector<ServiceInfo2>::iterator e = ret->begin(); e != ret->end(); e++)
        {
            ret1.push_back(ServiceInfo2Wrapped(*e));
        }
    }

    DIRECTOR_CALL2(handler->handler(ret1));
    return;
}

void AsyncNodeInfo2VectorReturn_handler(const RR_SHARED_PTR<std::vector<NodeInfo2> >& ret,
                                        const RR_SHARED_PTR<AsyncNodeInfo2VectorReturnDirector>& handler)
{
    std::vector<NodeInfo2> ret1 = *ret.get();

    DIRECTOR_CALL2(handler->handler(ret1));
    return;
}

void AsyncWrappedFindServiceByType(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& servicetype,
                                   const std::vector<std::string>& transportschemes, int32_t timeout,
                                   AsyncServiceInfo2VectorReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncServiceInfo2VectorReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncServiceInfo2VectorReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    node->AsyncFindServiceByType(
        servicetype, transportschemes,
        boost::bind(&AsyncServiceInfo2VectorReturn_handler, RR_BOOST_PLACEHOLDERS(_1), sphandler), timeout);
}

void AsyncWrappedFindNodeByID(const RR_SHARED_PTR<RobotRaconteurNode>& node, const NodeID& id,
                              const std::vector<std::string>& transportschemes, int32_t timeout,
                              AsyncNodeInfo2VectorReturnDirector* handler, int32_t id1)
{
    RR_SHARED_PTR<AsyncNodeInfo2VectorReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncNodeInfo2VectorReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id1));
    node->AsyncFindNodeByID(id, transportschemes,
                            boost::bind(&AsyncNodeInfo2VectorReturn_handler, RR_BOOST_PLACEHOLDERS(_1), sphandler),
                            timeout);
}

void AsyncWrappedFindNodeByName(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& name,
                                const std::vector<std::string>& transportschemes, int32_t timeout,
                                AsyncNodeInfo2VectorReturnDirector* handler, int32_t id)
{
    RR_SHARED_PTR<AsyncNodeInfo2VectorReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncNodeInfo2VectorReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    node->AsyncFindNodeByName(name, transportschemes,
                              boost::bind(&AsyncNodeInfo2VectorReturn_handler, RR_BOOST_PLACEHOLDERS(_1), sphandler),
                              timeout);
}

void WrappedUpdateDetectedNodes(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::vector<std::string>& schemes)
{
    node->UpdateDetectedNodes(schemes);
}

void AsyncWrappedUpdateDetectedNodes(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                     const std::vector<std::string>& schemes, int32_t timeout,
                                     AsyncVoidNoErrReturnDirector* handler, int32_t id1)
{
    RR_SHARED_PTR<AsyncVoidNoErrReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncVoidNoErrReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id1));
    node->AsyncUpdateDetectedNodes(schemes, boost::bind(&AsyncVoidNoErrReturn_handler, sphandler), timeout);
}

std::vector<std::string> WrappedGetDetectedNodes(const RR_SHARED_PTR<RobotRaconteurNode>& node)
{
    std::vector<std::string> o;
    std::vector<NodeDiscoveryInfo> o1 = node->GetDetectedNodes();
    for (std::vector<NodeDiscoveryInfo>::iterator e = o1.begin(); e != o1.end(); e++)
    {
        o.push_back(e->NodeID.ToString());
    }
    return o;
}

NodeInfo2 WrappedGetDetectedNodeCacheInfo(const boost::shared_ptr<RobotRaconteurNode>& node,
                                          const RobotRaconteur::NodeID& nodeid)
{
    return node->GetDetectedNodeCacheInfo(nodeid);
}

bool WrappedTryGetDetectedNodeCacheInfo(const boost::shared_ptr<RobotRaconteurNode>& node,
                                        const RobotRaconteur::NodeID& nodeid, NodeInfo2& nodeinfo2)
{
    return node->TryGetDetectedNodeCacheInfo(nodeid, nodeinfo2);
}

void WrappedServiceSkel::Init(boost::string_ref s, const RR_SHARED_PTR<RRObject>& o,
                              const RR_SHARED_PTR<ServerContext>& c)
{

    boost::shared_ptr<WrappedRRObject> o2 = rr_cast<WrappedRRObject>(o);
    castobj = o2;

    boost::shared_ptr<WrappedServiceSkelDirector> RR_Director1 = o2->GetRRDirector();

    boost::shared_ptr<ServiceEntryDefinition> type1;
    std::string type = o->RRType();
    boost::tuple<boost::string_ref, boost::string_ref> s1 = SplitQualifiedName(type);

    std::vector<boost::shared_ptr<ServiceEntryDefinition> > objs =
        c->GetNode()->GetServiceType(s1.get<0>())->ServiceDef()->Objects;
    for (std::vector<boost::shared_ptr<ServiceEntryDefinition> >::iterator e = objs.begin(); e != objs.end(); ++e)
    {
        if ((*e)->Name == s1.get<1>())
        {
            type1 = *e;
        }
    }

    if (!type1)
        throw ServiceException("Unknown object type");

    Type = type1;
    ServiceSkel::Init(s, o, c);

    for (std::vector<RR_SHARED_PTR<MemberDefinition> >::iterator e = Type->Members.begin(); e != Type->Members.end();
         ++e)
    {
        RR_SHARED_PTR<PipeDefinition> p = boost::dynamic_pointer_cast<PipeDefinition>(*e);
        if (p)
        {
            bool unreliable = p->IsUnreliable();
            MemberDefinition_Direction direction = p->Direction();

            RR_SHARED_PTR<WrappedPipeServer> c =
                RR_MAKE_SHARED<WrappedPipeServer>(p->Name, shared_from_this(), p->Type, unreliable, direction);
            pipes.insert(std::make_pair(p->Name, c));
        }

        RR_SHARED_PTR<WireDefinition> w = boost::dynamic_pointer_cast<WireDefinition>(*e);
        if (w)
        {
            MemberDefinition_Direction direction = w->Direction();
            RR_SHARED_PTR<WrappedWireServer> c =
                RR_MAKE_SHARED<WrappedWireServer>(w->Name, shared_from_this(), w->Type, direction);
            wires.insert(std::make_pair(w->Name, c));
        }

        RR_SHARED_PTR<MemoryDefinition> m = boost::dynamic_pointer_cast<MemoryDefinition>(*e);
        if (m)
        {
            MemberDefinition_Direction direction = m->Direction();
            memorytypes.insert(make_pair(m->Name, m));
            if (IsTypeNumeric(m->Type->Type))
            {
                if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                {
                    RR_SHARED_PTR<void> o;
                    switch (m->Type->Type)
                    {
                    case DataTypes_double_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<double> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_single_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<float> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int8_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<int8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint8_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<uint8_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int16_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<int16_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint16_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<uint16_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int32_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<int32_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint32_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<uint32_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_int64_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<int64_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_uint64_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<uint64_t> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_cdouble_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<cdouble> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_csingle_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<cfloat> >(m->Name, shared_from_this(), direction);
                        break;
                    case DataTypes_bool_t:
                        o = RR_MAKE_SHARED<ArrayMemoryServiceSkel<rr_bool> >(m->Name, shared_from_this(), direction);
                        break;
                    default:
                        throw DataTypeException("Invalid memory data type");
                    }
                    memories.insert(std::make_pair(m->Name, o));
                }
                else
                {
                    RR_SHARED_PTR<void> o;
                    switch (m->Type->Type)
                    {
                    case DataTypes_double_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<double> >(m->Name, shared_from_this(),
                                                                                    direction);
                        break;
                    case DataTypes_single_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<float> >(m->Name, shared_from_this(),
                                                                                   direction);
                        break;
                    case DataTypes_int8_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<int8_t> >(m->Name, shared_from_this(),
                                                                                    direction);
                        break;
                    case DataTypes_uint8_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<uint8_t> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    case DataTypes_int16_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<int16_t> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    case DataTypes_uint16_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<uint16_t> >(m->Name, shared_from_this(),
                                                                                      direction);
                        break;
                    case DataTypes_int32_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<int32_t> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    case DataTypes_uint32_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<uint32_t> >(m->Name, shared_from_this(),
                                                                                      direction);
                        break;
                    case DataTypes_int64_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<int64_t> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    case DataTypes_uint64_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<uint64_t> >(m->Name, shared_from_this(),
                                                                                      direction);
                        break;
                    case DataTypes_cdouble_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<cdouble> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    case DataTypes_csingle_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<cfloat> >(m->Name, shared_from_this(),
                                                                                    direction);
                        break;
                    case DataTypes_bool_t:
                        o = RR_MAKE_SHARED<MultiDimArrayMemoryServiceSkel<rr_bool> >(m->Name, shared_from_this(),
                                                                                     direction);
                        break;
                    default:
                        throw DataTypeException("Invalid memory data type");
                    }
                    memories.insert(std::make_pair(m->Name, o));
                }
            }
            else
            {
                RR_SHARED_PTR<ServiceEntryDefinition> service_entry =
                    rr_cast<ServiceEntryDefinition>(m->Type->ResolveNamedType());
                if (service_entry->RRDataType() == DataTypes_pod_t)
                {
                    if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                    {
                        std::vector<RR_SHARED_PTR<ServiceDefinition> > other_defs;
                        size_t element_size = EstimatePodPackedElementSize(
                            rr_cast<ServiceEntryDefinition>(m->Type->ResolveNamedType()), other_defs, RRGetNode());
                        pod_memories.insert(
                            std::make_pair(m->Name, RR_MAKE_SHARED<WrappedPodArrayMemoryServiceSkel>(
                                                        m->Name, shared_from_this(), element_size, direction)));
                    }
                    else
                    {
                        std::vector<RR_SHARED_PTR<ServiceDefinition> > other_defs;
                        size_t element_size = EstimatePodPackedElementSize(
                            rr_cast<ServiceEntryDefinition>(m->Type->ResolveNamedType()), other_defs, RRGetNode());
                        pod_multidimmemories.insert(
                            std::make_pair(m->Name, RR_MAKE_SHARED<WrappedPodMultiDimArrayMemoryServiceSkel>(
                                                        m->Name, shared_from_this(), element_size, direction)));
                    }
                }
                else
                {
                    if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
                    {
                        std::vector<RR_SHARED_PTR<ServiceDefinition> > other_defs;
                        boost::tuple<DataTypes, size_t> t4 = GetNamedArrayElementTypeAndCount(service_entry);
                        size_t element_size = t4.get<1>();
                        namedarray_memories.insert(
                            std::make_pair(m->Name, RR_MAKE_SHARED<WrappedNamedArrayMemoryServiceSkel>(
                                                        m->Name, shared_from_this(), element_size, direction)));
                    }
                    else
                    {
                        std::vector<RR_SHARED_PTR<ServiceDefinition> > other_defs;
                        boost::tuple<DataTypes, size_t> t4 = GetNamedArrayElementTypeAndCount(service_entry);
                        size_t element_size = t4.get<1>();
                        namedarray_multidimmemories.insert(
                            std::make_pair(m->Name, RR_MAKE_SHARED<WrappedNamedMultiDimArrayMemoryServiceSkel>(
                                                        m->Name, shared_from_this(), element_size, direction)));
                    }
                }
            }
        }

        MemberDefinition_NoLock nolock = (*e)->NoLock();
        if (nolock == MemberDefinition_NoLock_all)
        {
            std::set<MessageEntryType> entry_types;
            nolocks.insert(std::make_pair((*e)->Name, entry_types));
        }

        if (nolock == MemberDefinition_NoLock_read)
        {
            if (RR_DYNAMIC_POINTER_CAST<PropertyDefinition>(*e))
            {
                std::set<MessageEntryType> entry_types;
                entry_types.insert(MessageEntryType_PropertyGetReq);
                nolocks.insert(std::make_pair((*e)->Name, entry_types));
            }
            if (RR_DYNAMIC_POINTER_CAST<MemoryDefinition>(*e))
            {
                std::set<MessageEntryType> entry_types;
                entry_types.insert(MessageEntryType_MemoryGetParam);
                entry_types.insert(MessageEntryType_MemoryRead);
                nolocks.insert(std::make_pair((*e)->Name, entry_types));
            }
        }
    }

    boost::shared_ptr<WrappedServiceSkel> sk = rr_cast<WrappedServiceSkel>(shared_from_this());
    this->RR_Director = RR_Director1;
    DIRECTOR_CALL(WrappedServiceSkelDirector, RR_Director2->Init(sk));
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallGetProperty(const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry> mr =
        CreateMessageEntry(RobotRaconteur::MessageEntryType_PropertyGetRes, m->MemberName);
    RR_INTRUSIVE_PTR<MessageElement> ret;

    boost::shared_ptr<WrappedServiceSkelAsyncAdapter> async_adapter =
        boost::make_shared<WrappedServiceSkelAsyncAdapter>();
    async_adapter->SetHandler(boost::bind(&ServiceSkel::EndAsyncCallGetProperty, shared_from_this(),
                                          RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), m,
                                          RobotRaconteur::ServerEndpoint::GetCurrentEndpoint()));
    DIRECTOR_CALL(WrappedServiceSkelDirector,
                  ret = RR_Director2->CallGetProperty(m->MemberName.str().to_string(), async_adapter))

    if (async_adapter->IsAsync())
    {
        return RR_INTRUSIVE_PTR<MessageEntry>();
    }

    ret->ElementName = "value";
    mr->AddElement(ret);
    return mr;
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallSetProperty(const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry> mr =
        CreateMessageEntry(RobotRaconteur::MessageEntryType_PropertySetRes, m->MemberName);
    RR_INTRUSIVE_PTR<MessageElement> m2 = m->FindElement("value");

    boost::shared_ptr<WrappedServiceSkelAsyncAdapter> async_adapter =
        boost::make_shared<WrappedServiceSkelAsyncAdapter>();
    async_adapter->SetHandler(boost::bind(&ServiceSkel::EndAsyncCallSetProperty, shared_from_this(),
                                          RR_BOOST_PLACEHOLDERS(_2), m,
                                          RobotRaconteur::ServerEndpoint::GetCurrentEndpoint()));
    DIRECTOR_CALL(WrappedServiceSkelDirector,
                  RR_Director2->CallSetProperty(m->MemberName.str().to_string(), m2, async_adapter))

    if (async_adapter->IsAsync())
    {
        return RR_INTRUSIVE_PTR<MessageEntry>();
    }

    return mr;
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallFunction(const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry> mr =
        CreateMessageEntry(RobotRaconteur::MessageEntryType_FunctionCallRes, m->MemberName);
    RR_INTRUSIVE_PTR<MessageElement> ret;
    boost::shared_ptr<WrappedServiceSkelAsyncAdapter> async_adapter =
        boost::make_shared<WrappedServiceSkelAsyncAdapter>();
    async_adapter->SetHandler(boost::bind(&ServiceSkel::EndAsyncCallFunction, shared_from_this(),
                                          RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), m,
                                          RobotRaconteur::ServerEndpoint::GetCurrentEndpoint()));

    DIRECTOR_CALL(WrappedServiceSkelDirector,
                  ret = RR_Director2->CallFunction(m->MemberName.str().to_string(), m->elements, async_adapter))

    if (async_adapter->IsAsync())
    {
        return RR_INTRUSIVE_PTR<MessageEntry>();
    }

    if (ret->ElementName != "return" && ret->ElementName != "index")
    {
        ret->ElementName = "return";
    }
    mr->AddElement(ret);
    return mr;
}

RR_SHARED_PTR<RRObject> WrappedServiceSkel::GetSubObj(boost::string_ref name, boost::string_ref ind)
{
    boost::shared_ptr<WrappedRRObject> ret;

    DIRECTOR_CALL(WrappedServiceSkelDirector, ret = RR_Director2->GetSubObj(name.to_string(), ind.to_string()));

    return ret;
}

std::string WrappedServiceSkel::GetObjectType() { return castobj->RRType(); }

void WrappedServiceSkel::ReleaseCastObject()
{
    for (std::map<std::string, RR_SHARED_PTR<WrappedPipeServer> >::iterator e = pipes.begin(); e != pipes.end(); ++e)
    {
        e->second->Shutdown();
    }

    for (std::map<std::string, RR_SHARED_PTR<WrappedWireServer> >::iterator e = wires.begin(); e != wires.end(); ++e)
    {
        e->second->Shutdown();
    }

    DIRECTOR_CALL(WrappedServiceSkelDirector, RR_Director2->ReleaseCastObject());
}

RR_SHARED_PTR<RobotRaconteur::WrappedPipeServer> WrappedServiceSkel::GetPipe(const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPipeServer> >::iterator e = pipes.find(membername);
    if (e == pipes.end())
        throw MemberNotFoundException("Pipe Member Not Found");
    return e->second;
}

RR_SHARED_PTR<RobotRaconteur::WrappedWireServer> WrappedServiceSkel::GetWire(const std::string& membername)
{
    std::map<std::string, RR_SHARED_PTR<WrappedWireServer> >::iterator e = wires.find(membername);
    if (e == wires.end())
        throw MemberNotFoundException("Wire Member Not Found");
    return e->second;
}

void WrappedServiceSkel::DispatchPipeMessage(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m, uint32_t endpoint)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPipeServer> >::iterator e = pipes.find(m->MemberName.str().to_string());
    if (e == pipes.end())
        throw MemberNotFoundException("Pipe Member Not Found");
    e->second->PipePacketReceived(m, endpoint);
}

void WrappedServiceSkel::DispatchWireMessage(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m, uint32_t endpoint)
{
    std::map<std::string, RR_SHARED_PTR<WrappedWireServer> >::iterator e = wires.find(m->MemberName.str().to_string());
    if (e == wires.end())
        throw MemberNotFoundException("Wire Member Not Found");
    e->second->WirePacketReceived(m, endpoint);
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallPipeFunction(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m, uint32_t endpoint)
{
    std::map<std::string, RR_SHARED_PTR<WrappedPipeServer> >::iterator e = pipes.find(m->MemberName.str().to_string());
    if (e == pipes.end())
        throw MemberNotFoundException("Pipe Member Not Found");
    return e->second->PipeCommand(m, endpoint);
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallWireFunction(
    const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m, uint32_t endpoint)
{
    std::map<std::string, RR_SHARED_PTR<WrappedWireServer> >::iterator e = wires.find(m->MemberName.str().to_string());
    if (e == wires.end())
        throw MemberNotFoundException("Wire Member Not Found");
    return e->second->WireCommand(m, endpoint);
}

void WrappedServiceSkel::WrappedDispatchEvent(const std::string& EventName,
                                              const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& args)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_EventReq, EventName);
    req->elements = args;
    req->ServicePath = GetServicePath();
    GetContext()->SendEvent(req);
}

RR_INTRUSIVE_PTR<MessageElement> WrappedServiceSkel::WrappedCallbackCall(
    const std::string& CallbackName, uint32_t endpoint, const std::vector<RR_INTRUSIVE_PTR<MessageElement> >& m)
{
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_CallbackCallReq, CallbackName);
    req->elements = m;
    req->ServicePath = GetServicePath();
    RR_INTRUSIVE_PTR<MessageEntry> res = GetContext()->ProcessCallbackRequest(req, endpoint);
    return res->FindElement("return");
}

RR_INTRUSIVE_PTR<MessageEntry> WrappedServiceSkel::CallMemoryFunction(const RR_INTRUSIVE_PTR<MessageEntry>& mm,
                                                                      const RR_SHARED_PTR<Endpoint>& e)
{

    if (memorytypes.count(mm->MemberName.str().to_string()) == 0)
        throw MemberNotFoundException("Member not found");

    boost::shared_ptr<MemoryDefinition> m = memorytypes.at(mm->MemberName.str().to_string());

    if (IsTypeNumeric(m->Type->Type))
    {
        if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
        {
            WrappedArrayMemoryDirector* mem;
            DIRECTOR_CALL(WrappedServiceSkelDirector,
                          mem = RR_Director2->GetArrayMemory(mm->MemberName.str().to_string()));

            switch (m->Type->Type)
            {
            case DataTypes_double_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<double> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<double> >(mem));
                break;
            case DataTypes_single_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<float> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<float> >(mem));
                break;
            case DataTypes_int8_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<int8_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<int8_t> >(mem));
                break;
            case DataTypes_uint8_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<uint8_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<uint8_t> >(mem));
                break;
            case DataTypes_int16_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<int16_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<int16_t> >(mem));
                break;
            case DataTypes_uint16_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<uint16_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<uint16_t> >(mem));
                break;
            case DataTypes_int32_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<int32_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<int32_t> >(mem));
                break;
            case DataTypes_uint32_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<uint32_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<uint32_t> >(mem));
                break;
            case DataTypes_int64_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<int64_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<int64_t> >(mem));
                break;
            case DataTypes_uint64_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<uint64_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<uint64_t> >(mem));
                break;
            case DataTypes_cdouble_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<cdouble> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<cdouble> >(mem));
                break;
            case DataTypes_csingle_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<cfloat> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<cfloat> >(mem));
                break;
            case DataTypes_bool_t:
                return boost::static_pointer_cast<ArrayMemoryServiceSkel<rr_bool> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedArrayMemory<rr_bool> >(mem));
                break;
            default:
                throw DataTypeException("Invalid memory data type");
            }
        }
        else
        {
            WrappedMultiDimArrayMemoryDirector* mem;
            DIRECTOR_CALL(WrappedServiceSkelDirector,
                          mem = RR_Director2->GetMultiDimArrayMemory(mm->MemberName.str().to_string()));

            switch (m->Type->Type)
            {
            case DataTypes_double_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<double> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<double> >(mem));
                break;
            case DataTypes_single_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<float> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<float> >(mem));
                break;
            case DataTypes_int8_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<int8_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<int8_t> >(mem));
                break;
            case DataTypes_uint8_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<uint8_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<uint8_t> >(mem));
                break;
            case DataTypes_int16_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<int16_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<int16_t> >(mem));
                break;
            case DataTypes_uint16_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<uint16_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<uint16_t> >(mem));
                break;
            case DataTypes_int32_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<int32_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<int32_t> >(mem));
                break;
            case DataTypes_uint32_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<uint32_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<uint32_t> >(mem));
                break;
            case DataTypes_int64_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<int64_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<int64_t> >(mem));
                break;
            case DataTypes_uint64_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<uint64_t> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<uint64_t> >(mem));
                break;
            case DataTypes_cdouble_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<cdouble> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<cdouble> >(mem));
                break;
            case DataTypes_csingle_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<cfloat> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<cfloat> >(mem));
                break;
            case DataTypes_bool_t:
                return boost::static_pointer_cast<MultiDimArrayMemoryServiceSkel<rr_bool> >(
                           memories.at(mm->MemberName.str().to_string()))
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedMultiDimArrayMemory<rr_bool> >(mem));
                break;
            default:
                throw DataTypeException("Invalid memory data type");
            }
        }
    }
    else
    {
        RR_SHARED_PTR<ServiceEntryDefinition> service_entry =
            rr_cast<ServiceEntryDefinition>(m->Type->ResolveNamedType());
        if (service_entry->RRDataType() == DataTypes_pod_t)
        {
            if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
            {
                WrappedPodArrayMemoryDirector* mem;
                DIRECTOR_CALL(WrappedServiceSkelDirector,
                              mem = RR_Director2->GetPodArrayMemory(mm->MemberName.str().to_string()));

                return pod_memories.at(mm->MemberName.str().to_string())
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedPodArrayMemory>(mem));
            }
            else
            {
                WrappedPodMultiDimArrayMemoryDirector* mem;
                DIRECTOR_CALL(WrappedServiceSkelDirector,
                              mem = RR_Director2->GetPodMultiDimArrayMemory(mm->MemberName.str().to_string()));

                return pod_multidimmemories.at(mm->MemberName.str().to_string())
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedPodMultiDimArrayMemory>(mem));
            }
        }
        else
        {
            if (m->Type->ArrayType == DataTypes_ArrayTypes_array)
            {
                WrappedNamedArrayMemoryDirector* mem;
                DIRECTOR_CALL(WrappedServiceSkelDirector,
                              mem = RR_Director2->GetNamedArrayMemory(mm->MemberName.str().to_string()));

                return namedarray_memories.at(mm->MemberName.str().to_string())
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedNamedArrayMemory>(mem));
            }
            else
            {
                WrappedNamedMultiDimArrayMemoryDirector* mem;
                DIRECTOR_CALL(WrappedServiceSkelDirector,
                              mem = RR_Director2->GetNamedMultiDimArrayMemory(mm->MemberName.str().to_string()));

                return namedarray_multidimmemories.at(mm->MemberName.str().to_string())
                    ->CallMemoryFunction(mm, e, boost::make_shared<WrappedNamedMultiDimArrayMemory>(mem));
            }
        }
    }

    throw InternalErrorException("Internal error");
}

int32_t WrappedServiceSkel::RegisterGeneratorServer(const std::string& function_name,
                                                    WrappedGeneratorServerDirector* gen)
{
    {
        boost::mutex::scoped_lock lock(generators_lock);
        int32_t rr_index = get_new_generator_index();
        generators.insert(std::make_pair(rr_index, RR_MAKE_SHARED<WrappedGeneratorServer>(
                                                       function_name, rr_index, shared_from_this(),
                                                       RobotRaconteur::ServerEndpoint::GetCurrentEndpoint(), gen)));
        return rr_index;
    }
}

bool WrappedServiceSkel::IsRequestNoLock(const RR_INTRUSIVE_PTR<RobotRaconteur::MessageEntry>& m)
{
    std::map<std::string, std::set<MessageEntryType> >::iterator e = nolocks.find(m->MemberName.str().to_string());
    if (e != nolocks.end())
    {
        if (e->second.empty())
        {
            return true;
        }

        if (e->second.find(m->EntryType) != e->second.end())
        {
            return true;
        }
    }

    return false;
}

// Pod array memory skels

WrappedServiceSkelAsyncAdapter::WrappedServiceSkelAsyncAdapter() { is_async = false; }

void WrappedServiceSkelAsyncAdapter::SetHandler(
    boost::function<void(const RR_INTRUSIVE_PTR<MessageElement>&, const RR_SHARED_PTR<RobotRaconteurException>&)>
        handler)
{
    this->handler = handler;
}

void WrappedServiceSkelAsyncAdapter::MakeAsync() { is_async = true; }

bool WrappedServiceSkelAsyncAdapter::IsAsync() { return is_async; }

void WrappedServiceSkelAsyncAdapter::End(const HandlerErrorInfo& err)
{
    if (err.error_code != 0)
    {
        handler(RR_INTRUSIVE_PTR<MessageElement>(), err.ToException());
        return;
    }

    handler(RR_INTRUSIVE_PTR<MessageElement>(), RR_SHARED_PTR<RobotRaconteurException>());
}

void WrappedServiceSkelAsyncAdapter::End(const RR_INTRUSIVE_PTR<MessageElement>& ret, const HandlerErrorInfo& err)
{
    if (err.error_code != 0)
    {
        handler(ret, err.ToException());
        return;
    }

    handler(ret, RR_SHARED_PTR<RobotRaconteurException>());
}

WrappedPodArrayMemory::WrappedPodArrayMemory(WrappedPodArrayMemoryDirector* RR_Director)
{
    if (!RR_Director)
        throw InvalidArgumentException("RR_Director cannot be null");
    this->RR_Director.reset(RR_Director, boost::bind(&ReleaseDirector<WrappedPodArrayMemoryDirector>,
                                                     RR_BOOST_PLACEHOLDERS(_1), RR_Director->objectheapid));
}

uint64_t WrappedPodArrayMemory::Length()
{
    uint64_t l;
    DIRECTOR_CALL(WrappedPodArrayMemoryDirector, l = RR_Director2->Length());
    return l;
}
DataTypes WrappedPodArrayMemory::ElementTypeID() { return DataTypes_pod_t; }

RR_INTRUSIVE_PTR<MessageElementNestedElementList> WrappedPodArrayMemory::Read(uint64_t memorypos, uint64_t bufferpos,
                                                                              uint64_t count)
{
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> o;
    DIRECTOR_CALL(WrappedPodArrayMemoryDirector, o = RR_Director2->Read(memorypos, bufferpos, count));
    return o;
}
void WrappedPodArrayMemory::Write(uint64_t memorypos, const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& buffer,
                                  uint64_t bufferpos, uint64_t count)
{
    DIRECTOR_CALL(WrappedPodArrayMemoryDirector, RR_Director2->Write(memorypos, buffer, bufferpos, count));
}

WrappedPodArrayMemoryServiceSkel::WrappedPodArrayMemoryServiceSkel(const std::string& membername,
                                                                   const RR_SHARED_PTR<ServiceSkel>& skel,
                                                                   size_t element_size,
                                                                   MemberDefinition_Direction direction)
    : ArrayMemoryServiceSkelBase(membername, skel, DataTypes_pod_t, element_size, direction)
{}

RR_INTRUSIVE_PTR<MessageElementData> WrappedPodArrayMemoryServiceSkel::DoRead(uint64_t memorypos, uint64_t bufferpos,
                                                                              uint64_t count,
                                                                              const RR_SHARED_PTR<ArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedPodArrayMemory> mem1 = rr_cast<WrappedPodArrayMemory>(mem);
    return mem1->Read(memorypos, bufferpos, count);
}
void WrappedPodArrayMemoryServiceSkel::DoWrite(uint64_t memorypos, const RR_INTRUSIVE_PTR<MessageElementData>& buffer,
                                               uint64_t bufferpos, uint64_t count,
                                               const RR_SHARED_PTR<ArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedPodArrayMemory> mem1 = rr_cast<WrappedPodArrayMemory>(mem);
    mem1->Write(memorypos, rr_cast<MessageElementNestedElementList>(buffer), bufferpos, count);
}

WrappedPodMultiDimArrayMemory::WrappedPodMultiDimArrayMemory(WrappedPodMultiDimArrayMemoryDirector* RR_Director)
{
    if (!RR_Director)
        throw InvalidArgumentException("RR_Director cannot be null");
    this->RR_Director.reset(RR_Director, boost::bind(&ReleaseDirector<WrappedPodMultiDimArrayMemoryDirector>,
                                                     RR_BOOST_PLACEHOLDERS(_1), RR_Director->objectheapid));
}
std::vector<uint64_t> WrappedPodMultiDimArrayMemory::Dimensions()
{
    std::vector<uint64_t> l;
    DIRECTOR_CALL(WrappedPodMultiDimArrayMemoryDirector, l = RR_Director2->Dimensions());
    return l;
}
uint64_t WrappedPodMultiDimArrayMemory::DimCount()
{
    uint64_t l;
    DIRECTOR_CALL(WrappedPodMultiDimArrayMemoryDirector, l = RR_Director2->DimCount());
    return l;
}

DataTypes WrappedPodMultiDimArrayMemory::ElementTypeID() { return DataTypes_pod_t; }
RR_INTRUSIVE_PTR<MessageElementNestedElementList> WrappedPodMultiDimArrayMemory::Read(
    const std::vector<uint64_t>& memorypos, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count)
{
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> o;
    DIRECTOR_CALL(WrappedPodMultiDimArrayMemoryDirector, o = RR_Director2->Read(memorypos, bufferpos, count));
    return o;
}
void WrappedPodMultiDimArrayMemory::Write(const std::vector<uint64_t>& memorypos,
                                          const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& buffer,
                                          const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count)
{
    DIRECTOR_CALL(WrappedPodMultiDimArrayMemoryDirector, RR_Director2->Write(memorypos, buffer, bufferpos, count));
}

WrappedPodMultiDimArrayMemoryServiceSkel::WrappedPodMultiDimArrayMemoryServiceSkel(
    const std::string& membername, const RR_SHARED_PTR<ServiceSkel>& skel, size_t element_size,
    MemberDefinition_Direction direction)
    : MultiDimArrayMemoryServiceSkelBase(membername, skel, DataTypes_pod_t, element_size, direction)
{}
RR_INTRUSIVE_PTR<MessageElementData> WrappedPodMultiDimArrayMemoryServiceSkel::DoRead(
    const std::vector<uint64_t>& memorypos, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count,
    uint32_t elem_count, const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedPodMultiDimArrayMemory> mem1 = rr_cast<WrappedPodMultiDimArrayMemory>(mem);
    return mem1->Read(memorypos, bufferpos, count);
}
void WrappedPodMultiDimArrayMemoryServiceSkel::DoWrite(const std::vector<uint64_t>& memorypos,
                                                       const RR_INTRUSIVE_PTR<MessageElementData>& buffer,
                                                       const std::vector<uint64_t>& bufferpos,
                                                       const std::vector<uint64_t>& count, uint32_t elem_count,
                                                       const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedPodMultiDimArrayMemory> mem1 = rr_cast<WrappedPodMultiDimArrayMemory>(mem);
    mem1->Write(memorypos, rr_cast<MessageElementNestedElementList>(buffer), bufferpos, count);
}

// WrappedNamedArray Service Skels
WrappedNamedArrayMemoryServiceSkel::WrappedNamedArrayMemoryServiceSkel(const std::string& membername,
                                                                       const RR_SHARED_PTR<ServiceSkel>& skel,
                                                                       size_t element_size,
                                                                       MemberDefinition_Direction direction)
    : ArrayMemoryServiceSkelBase(membername, skel, DataTypes_namedarray_t, element_size, direction)
{}

RR_INTRUSIVE_PTR<MessageElementData> WrappedNamedArrayMemoryServiceSkel::DoRead(
    uint64_t memorypos, uint64_t bufferpos, uint64_t count, const RR_SHARED_PTR<ArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedNamedArrayMemory> mem1 = rr_cast<WrappedNamedArrayMemory>(mem);
    return mem1->Read(memorypos, bufferpos, count);
}
void WrappedNamedArrayMemoryServiceSkel::DoWrite(uint64_t memorypos, const RR_INTRUSIVE_PTR<MessageElementData>& buffer,
                                                 uint64_t bufferpos, uint64_t count,
                                                 const RR_SHARED_PTR<ArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedNamedArrayMemory> mem1 = rr_cast<WrappedNamedArrayMemory>(mem);
    mem1->Write(memorypos, rr_cast<MessageElementNestedElementList>(buffer), bufferpos, count);
}

WrappedNamedArrayMemory::WrappedNamedArrayMemory(WrappedNamedArrayMemoryDirector* RR_Director)
{
    if (!RR_Director)
        throw InvalidArgumentException("RR_Director cannot be null");
    this->RR_Director.reset(RR_Director, boost::bind(&ReleaseDirector<WrappedNamedArrayMemoryDirector>,
                                                     RR_BOOST_PLACEHOLDERS(_1), RR_Director->objectheapid));
}

uint64_t WrappedNamedArrayMemory::Length()
{
    uint64_t l;
    DIRECTOR_CALL(WrappedNamedArrayMemoryDirector, l = RR_Director2->Length());
    return l;
}
DataTypes WrappedNamedArrayMemory::ElementTypeID() { return DataTypes_namedarray_t; }

RR_INTRUSIVE_PTR<MessageElementNestedElementList> WrappedNamedArrayMemory::Read(uint64_t memorypos, uint64_t bufferpos,
                                                                                uint64_t count)
{
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> o;
    DIRECTOR_CALL(WrappedNamedArrayMemoryDirector, o = RR_Director2->Read(memorypos, bufferpos, count));
    return o;
}
void WrappedNamedArrayMemory::Write(uint64_t memorypos, const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& buffer,
                                    uint64_t bufferpos, uint64_t count)
{
    DIRECTOR_CALL(WrappedNamedArrayMemoryDirector, RR_Director2->Write(memorypos, buffer, bufferpos, count));
}

WrappedNamedMultiDimArrayMemory::WrappedNamedMultiDimArrayMemory(WrappedNamedMultiDimArrayMemoryDirector* RR_Director)
{
    if (!RR_Director)
        throw InvalidArgumentException("RR_Director cannot be null");
    this->RR_Director.reset(RR_Director, boost::bind(&ReleaseDirector<WrappedNamedMultiDimArrayMemoryDirector>,
                                                     RR_BOOST_PLACEHOLDERS(_1), RR_Director->objectheapid));
}
std::vector<uint64_t> WrappedNamedMultiDimArrayMemory::Dimensions()
{
    std::vector<uint64_t> l;
    DIRECTOR_CALL(WrappedNamedMultiDimArrayMemoryDirector, l = RR_Director2->Dimensions());
    return l;
}
uint64_t WrappedNamedMultiDimArrayMemory::DimCount()
{
    uint64_t l;
    DIRECTOR_CALL(WrappedNamedMultiDimArrayMemoryDirector, l = RR_Director2->DimCount());
    return l;
}

DataTypes WrappedNamedMultiDimArrayMemory::ElementTypeID() { return DataTypes_namedarray_t; }
RR_INTRUSIVE_PTR<MessageElementNestedElementList> WrappedNamedMultiDimArrayMemory::Read(
    const std::vector<uint64_t>& memorypos, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count)
{
    RR_INTRUSIVE_PTR<MessageElementNestedElementList> o;
    DIRECTOR_CALL(WrappedNamedMultiDimArrayMemoryDirector, o = RR_Director2->Read(memorypos, bufferpos, count));
    return o;
}
void WrappedNamedMultiDimArrayMemory::Write(const std::vector<uint64_t>& memorypos,
                                            const RR_INTRUSIVE_PTR<MessageElementNestedElementList>& buffer,
                                            const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count)
{
    DIRECTOR_CALL(WrappedNamedMultiDimArrayMemoryDirector, RR_Director2->Write(memorypos, buffer, bufferpos, count));
}

WrappedNamedMultiDimArrayMemoryServiceSkel::WrappedNamedMultiDimArrayMemoryServiceSkel(
    const std::string& membername, const RR_SHARED_PTR<ServiceSkel>& skel, size_t element_size,
    MemberDefinition_Direction direction)
    : MultiDimArrayMemoryServiceSkelBase(membername, skel, DataTypes_namedarray_t, element_size, direction)
{}
RR_INTRUSIVE_PTR<MessageElementData> WrappedNamedMultiDimArrayMemoryServiceSkel::DoRead(
    const std::vector<uint64_t>& memorypos, const std::vector<uint64_t>& bufferpos, const std::vector<uint64_t>& count,
    uint32_t elem_count, const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedNamedMultiDimArrayMemory> mem1 = rr_cast<WrappedNamedMultiDimArrayMemory>(mem);
    return mem1->Read(memorypos, bufferpos, count);
}
void WrappedNamedMultiDimArrayMemoryServiceSkel::DoWrite(const std::vector<uint64_t>& memorypos,
                                                         const RR_INTRUSIVE_PTR<MessageElementData>& buffer,
                                                         const std::vector<uint64_t>& bufferpos,
                                                         const std::vector<uint64_t>& count, uint32_t elem_count,
                                                         const RR_SHARED_PTR<MultiDimArrayMemoryBase>& mem)
{
    RR_SHARED_PTR<WrappedNamedMultiDimArrayMemory> mem1 = rr_cast<WrappedNamedMultiDimArrayMemory>(mem);
    mem1->Write(memorypos, rr_cast<MessageElementNestedElementList>(buffer), bufferpos, count);
}

// WrappedRRObject

WrappedRRObject::WrappedRRObject(const std::string& type, WrappedServiceSkelDirector* RR_Director, int32_t id)
{
    this->Type = type;
    this->RR_Director.reset(RR_Director,
                            boost::bind(&ReleaseDirector<WrappedServiceSkelDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
}
std::string WrappedRRObject::RRType() { return Type; }

WrappedRRObject::~WrappedRRObject() {}

boost::shared_ptr<WrappedServiceSkelDirector> WrappedRRObject::GetRRDirector()
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    return RR_Director;
}

boost::thread_specific_ptr<RR_INTRUSIVE_PTR<MessageEntry> > RRDirectorExceptionHelper::last_err;

void RRDirectorExceptionHelper::Reset() { last_err.reset(); }

static std::string RRDirectorExceptionHelper_SetError_replace_newline(const std::string& exception_str)
{
    std::string exception_str1 = exception_str;
    boost::replace_all(exception_str1, "\n", "\\n");
    boost::replace_all(exception_str1, "\r", "");
    return exception_str1;
}

void RRDirectorExceptionHelper::SetError(const RR_INTRUSIVE_PTR<MessageEntry>& err, const std::string& exception_str)
{
    RR_SHARED_PTR<RobotRaconteurNode> default_node = RobotRaconteurNode::weak_sp().lock();
    if (default_node)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(default_node, User, -1,
                                           "Exception caught from wrapped language, passing to C++: "
                                               << RRDirectorExceptionHelper_SetError_replace_newline(exception_str));
    }
    last_err.reset(new RR_INTRUSIVE_PTR<MessageEntry>(err));
}

bool RRDirectorExceptionHelper::IsErrorPending() { return last_err.get() != NULL; }

RR_INTRUSIVE_PTR<MessageEntry> RRDirectorExceptionHelper::GetError() { return *last_err.get(); }

void AsyncStubReturn_handler(const RR_SHARED_PTR<RRObject>& obj, const RR_SHARED_PTR<RobotRaconteurException>& err,
                             const RR_SHARED_PTR<AsyncStubReturnDirector>& handler)
{
    if (err)
    {
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(RR_SHARED_PTR<WrappedServiceStub>(), err2));
        return;
    }

    RR_SHARED_PTR<WrappedServiceStub> stub = boost::dynamic_pointer_cast<WrappedServiceStub>(obj);

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(stub, err3));
}

void AsyncVoidNoErrReturn_handler(const RR_SHARED_PTR<AsyncVoidNoErrReturnDirector>& handler)
{
    DIRECTOR_CALL2(handler->handler());
}

void AsyncStringReturn_handler(const RR_SHARED_PTR<std::string>& str, const RR_SHARED_PTR<RobotRaconteurException>& err,
                               const RR_SHARED_PTR<AsyncStringReturnDirector>& handler)
{
    if (err)
    {
        std::string ret = "";
        HandlerErrorInfo err2(err);
        DIRECTOR_CALL2(handler->handler(ret, err2));
        return;
    }

    std::string* str2 = str.get();

    HandlerErrorInfo err3;
    DIRECTOR_CALL2(handler->handler(*str2, err3));
}

void WrappedExceptionHandler(const std::exception* err, const RR_SHARED_PTR<AsyncVoidReturnDirector>& handler)
{
    if (err == NULL)
        return;
    try
    {
        const RobotRaconteurException* rrerr = dynamic_cast<const RobotRaconteurException*>(err);
        if (rrerr)
        {
            HandlerErrorInfo err2(*rrerr);
            DIRECTOR_CALL2(handler->handler(err2));
        }
        else
        {
            HandlerErrorInfo err2;
            err2.error_code = MessageErrorType_UnknownError;
            err2.errorname = std::string(typeid(*err).name());
            err2.errormessage = err->what();
            DIRECTOR_CALL2(handler->handler(err2));
        }
    }
    catch (std::exception&)
    {}
}

void TimerHandlerFunc(const TimerEvent& ev, const RR_SHARED_PTR<AsyncTimerEventReturnDirector>& d)
{
    TimerEvent ev2 = ev;
    HandlerErrorInfo err3;
    DIRECTOR_CALL2(d->handler(ev2, err3);)
}

void WrappedUserAuthenticator::SetRRDirector(WrappedUserAuthenticatorDirector* director, int id)
{
    RR_Director.reset(director,
                      boost::bind(&ReleaseDirector<WrappedUserAuthenticatorDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
}

RR_SHARED_PTR<AuthenticatedUser> WrappedUserAuthenticator::AuthenticateUser(
    boost::string_ref username, const std::map<std::string, RR_INTRUSIVE_PTR<RRValue> >& credentials,
    const RR_SHARED_PTR<ServerContext>& context, const RR_SHARED_PTR<ITransportConnection>& tc)
{
    if (!RR_Director)
        throw InvalidOperationException("Director not set for authenticator");
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred1 = AllocateEmptyRRMap<std::string, RRValue>();
    cred1->GetStorageContainer() = credentials;
    RR_INTRUSIVE_PTR<MessageElement> cred2 =
        CreateMessageElement("credentials", context->GetNode()->PackMapType<std::string, RRValue>(cred1));
    RR_SHARED_PTR<AuthenticatedUser> ares2;
    DIRECTOR_CALL2(ares2 = RR_Director->AuthenticateUser(username.to_string(), cred2, context));
    return ares2;
}

// Subscriptions

bool WrappedServiceSubscriptionFilterPredicateDirector::CallPredicate(const ServiceInfo2& info)
{
    ServiceInfo2Wrapped info2(info);

    bool res;
    DIRECTOR_CALL2(res = this->Predicate(info2));
    return res;
}

void WrappedServiceSubscriptionFilter::SetRRPredicateDirector(
    WrappedServiceSubscriptionFilterPredicateDirector* director, int32_t id)
{
    Predicate.reset(director, boost::bind(&ReleaseDirector<WrappedServiceSubscriptionFilterPredicateDirector>,
                                          RR_BOOST_PLACEHOLDERS(_1), id));
}

WrappedServiceInfo2Subscription::WrappedServiceInfo2Subscription(
    const RR_SHARED_PTR<ServiceInfo2Subscription>& subscription)
{
    this->subscription = subscription;
}

std::map<ServiceSubscriptionClientID, ServiceInfo2Wrapped> WrappedServiceInfo2Subscription::GetDetectedServiceInfo2()
{

    std::map<ServiceSubscriptionClientID, ServiceInfo2> a = subscription->GetDetectedServiceInfo2();
    std::map<ServiceSubscriptionClientID, ServiceInfo2Wrapped> b;

    typedef std::map<ServiceSubscriptionClientID, ServiceInfo2>::value_type e_type;

    BOOST_FOREACH (const e_type& e, a)
    {
        b.insert(std::make_pair(e.first, ServiceInfo2Wrapped(e.second)));
    }

    return b;
}

void WrappedServiceInfo2Subscription::Close()
{
    boost::shared_ptr<WrappedServiceInfo2SubscriptionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    subscription->Close();
}

void WrappedServiceInfo2Subscription::SetRRDirector(WrappedServiceInfo2SubscriptionDirector* director, int32_t id)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_Director.reset(director, boost::bind(&ReleaseDirector<WrappedServiceInfo2SubscriptionDirector>,
                                            RR_BOOST_PLACEHOLDERS(_1), id));
    if (!events_connected)
    {
        events_connected.data() = true;
        RR_WEAK_PTR<WrappedServiceInfo2Subscription> weak_this = shared_from_this();
        subscription->AddServiceDetectedListener(boost::bind(&WrappedServiceInfo2Subscription::ServiceDetected,
                                                             weak_this, RR_BOOST_PLACEHOLDERS(_1),
                                                             RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
        subscription->AddServiceLostListener(boost::bind(&WrappedServiceInfo2Subscription::ServiceLost, weak_this,
                                                         RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2),
                                                         RR_BOOST_PLACEHOLDERS(_3)));
    }
}

boost::shared_ptr<RobotRaconteur::RobotRaconteurNode> WrappedServiceInfo2Subscription::GetNode()
{
    return subscription->GetNode();
}

void WrappedServiceInfo2Subscription::ServiceDetected(RR_WEAK_PTR<WrappedServiceInfo2Subscription> this_,
                                                      const RR_SHARED_PTR<ServiceInfo2Subscription>& subscription,
                                                      const ServiceSubscriptionClientID& id, const ServiceInfo2& info)
{
    RR_SHARED_PTR<WrappedServiceInfo2Subscription> this1 = this_.lock();
    if (!this1)
        return;
    this1->ServiceDetected1(subscription, id, info);
}

void WrappedServiceInfo2Subscription::ServiceLost(RR_WEAK_PTR<WrappedServiceInfo2Subscription> this_,
                                                  const RR_SHARED_PTR<ServiceInfo2Subscription>& subscription,
                                                  const ServiceSubscriptionClientID& id, const ServiceInfo2& info)
{
    RR_SHARED_PTR<WrappedServiceInfo2Subscription> this1 = this_.lock();
    if (!this1)
        return;
    this1->ServiceLost1(subscription, id, info);
}

void WrappedServiceInfo2Subscription::ServiceDetected1(const RR_SHARED_PTR<ServiceInfo2Subscription>& subscription,
                                                       const ServiceSubscriptionClientID& id, const ServiceInfo2& info)
{
    RR_SHARED_PTR<WrappedServiceInfo2Subscription> s = shared_from_this();
    ServiceInfo2Wrapped info2(info);
    DIRECTOR_CALL3(WrappedServiceInfo2SubscriptionDirector, RR_Director2->ServiceDetected(s, id, info2));
}

void WrappedServiceInfo2Subscription::ServiceLost1(const RR_SHARED_PTR<ServiceInfo2Subscription>& subscription,
                                                   const ServiceSubscriptionClientID& id, const ServiceInfo2& info)
{
    RR_SHARED_PTR<WrappedServiceInfo2Subscription> s = shared_from_this();
    ServiceInfo2Wrapped info2(info);
    DIRECTOR_CALL3(WrappedServiceInfo2SubscriptionDirector, RR_Director2->ServiceLost(s, id, info2));
}

WrappedServiceSubscription::WrappedServiceSubscription(const RR_SHARED_PTR<ServiceSubscription>& subscription)
{
    this->subscription = subscription;
}

std::map<ServiceSubscriptionClientID, RR_SHARED_PTR<WrappedServiceStub> > WrappedServiceSubscription::
    GetConnectedClients()
{
    std::map<ServiceSubscriptionClientID, RR_SHARED_PTR<WrappedServiceStub> > o;
    typedef std::map<ServiceSubscriptionClientID, RR_SHARED_PTR<RRObject> >::value_type e_type;
    std::map<ServiceSubscriptionClientID, RR_SHARED_PTR<RRObject> > a = subscription->GetConnectedClients();
    BOOST_FOREACH (e_type& e, a)
    {
        RR_SHARED_PTR<WrappedServiceStub> e1 = RR_DYNAMIC_POINTER_CAST<WrappedServiceStub>(e.second);

        if (!e1)
            continue;
        o.insert(std::make_pair(e.first, e1));
    }

    return o;
}

void WrappedServiceSubscription::Close()
{
    boost::shared_ptr<WrappedServiceSubscriptionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1 = RR_Director;
        RR_Director.reset();
    }

    subscription->Close();

    std::vector<RR_WEAK_PTR<WrappedWireSubscription> > wire_subscriptions1;
    std::vector<RR_WEAK_PTR<WrappedPipeSubscription> > pipe_subscriptions1;
    {
        boost::mutex::scoped_lock lock(member_subscriptions_lock);
        wire_subscriptions1.swap(wire_subscriptions);
        pipe_subscriptions1.swap(pipe_subscriptions);
    }
    BOOST_FOREACH (RR_WEAK_PTR<WrappedWireSubscription>& w, wire_subscriptions1)
    {
        RR_SHARED_PTR<WrappedWireSubscription> w1 = w.lock();
        if (w1)
            w1->ReleaseRRDirector();
    }
    BOOST_FOREACH (RR_WEAK_PTR<WrappedPipeSubscription>& p, pipe_subscriptions1)
    {
        RR_SHARED_PTR<WrappedPipeSubscription> p1 = p.lock();
        if (p1)
            p1->ReleaseRRDirector();
    }
}

void WrappedServiceSubscription::ClaimClient(const RR_SHARED_PTR<WrappedServiceStub>& client)
{
    subscription->ClaimClient(client);
}

void WrappedServiceSubscription::ReleaseClient(const RR_SHARED_PTR<WrappedServiceStub>& client)
{
    subscription->ReleaseClient(client);
}

uint32_t WrappedServiceSubscription::GetConnectRetryDelay() { return subscription->GetConnectRetryDelay(); }

void WrappedServiceSubscription::SetConnectRetryDelay(uint32_t delay_milliseconds)
{
    subscription->SetConnectRetryDelay(delay_milliseconds);
}

RR_SHARED_PTR<WrappedWireSubscription> WrappedServiceSubscription::SubscribeWire(const std::string& membername,
                                                                                 const std::string& servicepath)
{
    RR_SHARED_PTR<WrappedWireSubscription> o =
        RR_MAKE_SHARED<WrappedWireSubscription>(subscription, membername, servicepath);
    detail::ServiceSubscription_custom_member_subscribers::SubscribeWire(subscription, o);
    {
        boost::mutex::scoped_lock lock(member_subscriptions_lock);
        wire_subscriptions.push_back(o);
    }
    return o;
}

RR_SHARED_PTR<WrappedPipeSubscription> WrappedServiceSubscription::SubscribePipe(const std::string& membername,
                                                                                 const std::string& servicepath,
                                                                                 uint32_t max_recv_packets)
{
    RR_SHARED_PTR<WrappedPipeSubscription> o =
        RR_MAKE_SHARED<WrappedPipeSubscription>(subscription, membername, servicepath, max_recv_packets);
    detail::ServiceSubscription_custom_member_subscribers::SubscribePipe(subscription, o);
    {
        boost::mutex::scoped_lock lock(member_subscriptions_lock);
        pipe_subscriptions.push_back(o);
    }
    return o;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedServiceSubscription::GetDefaultClient()
{
    return rr_cast<WrappedServiceStub>(subscription->GetDefaultClient<RRObject>());
}

WrappedServiceSubscription_TryDefaultClientRes WrappedServiceSubscription::TryGetDefaultClient()
{
    WrappedServiceSubscription_TryDefaultClientRes o;
    o.res = subscription->TryGetDefaultClient<WrappedServiceStub>(o.client);
    return o;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedServiceSubscription::GetDefaultClientWait(int32_t timeout)
{
    return rr_cast<WrappedServiceStub>(subscription->GetDefaultClientWait<RRObject>(timeout));
}

WrappedServiceSubscription_TryDefaultClientRes WrappedServiceSubscription::TryGetDefaultClientWait(int32_t timeout)
{
    WrappedServiceSubscription_TryDefaultClientRes o;
    o.res = subscription->TryGetDefaultClientWait<WrappedServiceStub>(o.client, timeout);
    return o;
}

void WrappedServiceSubscription::AsyncGetDefaultClient(int32_t timeout, AsyncStubReturnDirector* handler, int32_t id)
{
    boost::shared_ptr<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    subscription->AsyncGetDefaultClient<RRObject>(
        boost::bind(&AsyncStubReturn_handler, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), sphandler),
        timeout);
}

void WrappedServiceSubscription::SetRRDirector(WrappedServiceSubscriptionDirector* director, int32_t id)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_Director.reset(director,
                      boost::bind(&ReleaseDirector<WrappedServiceSubscriptionDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    if (!events_connected)
    {
        events_connected.data() = true;
        RR_WEAK_PTR<WrappedServiceSubscription> weak_this = shared_from_this();
        subscription->AddClientConnectListener(boost::bind(&WrappedServiceSubscription::ClientConnected, weak_this,
                                                           RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2),
                                                           RR_BOOST_PLACEHOLDERS(_3)));
        subscription->AddClientDisconnectListener(boost::bind(&WrappedServiceSubscription::ClientDisconnected,
                                                              weak_this, RR_BOOST_PLACEHOLDERS(_1),
                                                              RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
        subscription->AddClientConnectFailedListener(
            boost::bind(&WrappedServiceSubscription::ClientConnectFailed, weak_this, RR_BOOST_PLACEHOLDERS(_1),
                        RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3), RR_BOOST_PLACEHOLDERS(_4)));
    }
}

void WrappedServiceSubscription::ClientConnected(RR_WEAK_PTR<WrappedServiceSubscription> this_,
                                                 const RR_SHARED_PTR<ServiceSubscription>& subscription,
                                                 const ServiceSubscriptionClientID& id,
                                                 const RR_SHARED_PTR<RRObject>& client)
{
    RR_SHARED_PTR<WrappedServiceSubscription> this1 = this_.lock();
    if (!this1)
        return;
    this1->ClientConnected1(subscription, id, client);
}
void WrappedServiceSubscription::ClientDisconnected(RR_WEAK_PTR<WrappedServiceSubscription> this_,
                                                    const RR_SHARED_PTR<ServiceSubscription>& subscription,
                                                    const ServiceSubscriptionClientID& id,
                                                    const RR_SHARED_PTR<RRObject>& client)
{
    RR_SHARED_PTR<WrappedServiceSubscription> this1 = this_.lock();
    if (!this1)
        return;
    this1->ClientDisconnected1(subscription, id, client);
}

void WrappedServiceSubscription::ClientConnectFailed(RR_WEAK_PTR<WrappedServiceSubscription> this_,
                                                     const boost::shared_ptr<ServiceSubscription>& subscription,
                                                     const ServiceSubscriptionClientID& id,
                                                     const std::vector<std::string>& url,
                                                     const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    RR_SHARED_PTR<WrappedServiceSubscription> this1 = this_.lock();
    if (!this1)
        return;
    this1->ClientConnectFailed1(subscription, id, url, err);
}

void WrappedServiceSubscription::ClientConnected1(const RR_SHARED_PTR<ServiceSubscription>& subscription,
                                                  const ServiceSubscriptionClientID& id,
                                                  const RR_SHARED_PTR<RRObject>& client)
{
    RR_SHARED_PTR<WrappedServiceSubscription> s = shared_from_this();
    RR_SHARED_PTR<WrappedServiceStub> client2 = RR_DYNAMIC_POINTER_CAST<WrappedServiceStub>(client);
    DIRECTOR_CALL3(WrappedServiceSubscriptionDirector, RR_Director2->ClientConnected(s, id, client2));
}
void WrappedServiceSubscription::ClientDisconnected1(const RR_SHARED_PTR<ServiceSubscription>& subscription,
                                                     const ServiceSubscriptionClientID& id,
                                                     const RR_SHARED_PTR<RRObject>& client)
{
    RR_SHARED_PTR<WrappedServiceSubscription> s = shared_from_this();
    RR_SHARED_PTR<WrappedServiceStub> client2 = RR_DYNAMIC_POINTER_CAST<WrappedServiceStub>(client);
    DIRECTOR_CALL3(WrappedServiceSubscriptionDirector, RR_Director2->ClientDisconnected(s, id, client2));
}

void WrappedServiceSubscription::ClientConnectFailed1(const boost::shared_ptr<ServiceSubscription>& subscription,
                                                      const ServiceSubscriptionClientID& id,
                                                      const std::vector<std::string>& url,
                                                      const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    RR_SHARED_PTR<WrappedServiceSubscription> s = shared_from_this();
    HandlerErrorInfo err2(err);
    DIRECTOR_CALL3(WrappedServiceSubscriptionDirector, RR_Director2->ClientConnectFailed(s, id, url, err2));
}

boost::shared_ptr<RobotRaconteur::RobotRaconteurNode> WrappedServiceSubscription::GetNode()
{
    return subscription->GetNode();
}

std::vector<std::string> WrappedServiceSubscription::GetServiceURL() { return subscription->GetServiceURL(); }

void WrappedServiceSubscription::UpdateServiceURL(const std::vector<std::string>& url, const std::string& username,
                                                  const boost::intrusive_ptr<MessageElementData>& credentials,
                                                  const std::string& objecttype, bool close_connected)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = GetNode();
    boost::intrusive_ptr<RRMap<std::string, RRValue> > credentials2;
    if (credentials)
        credentials2 = rr_cast<RRMap<std::string, RRValue> >(
            node->UnpackMapType<std::string, RRValue>(rr_cast<MessageElementNestedElementList>(credentials)));

    subscription->UpdateServiceURL(url, username, credentials2, objecttype, close_connected);
}
void WrappedServiceSubscription::UpdateServiceURL(const std::string& url, const std::string& username,
                                                  const boost::intrusive_ptr<MessageElementData>& credentials,
                                                  const std::string& objecttype, bool close_connected)
{
    std::vector<std::string> url2;
    url2.push_back(url);
    UpdateServiceURL(url2, username, credentials, objecttype, close_connected);
}

void WrappedServiceSubscription::UpdateServiceByType(const std::vector<std::string>& service_types,
                                                     const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& filter)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = GetNode();
    RR_SHARED_PTR<ServiceSubscriptionFilter> filter2 = WrappedSubscribeService_LoadFilter(node, filter);
    subscription->UpdateServiceByType(service_types, filter2);
}

RR_SHARED_PTR<WrappedSubObjectSubscription> WrappedServiceSubscription::SubscribeSubObject(
    const std::string& service_path, const std::string& objecttype)
{
    RR_SHARED_PTR<SubObjectSubscription> o = subscription->SubscribeSubObject(service_path, objecttype);
    RR_SHARED_PTR<WrappedSubObjectSubscription> o2 = RR_MAKE_SHARED<WrappedSubObjectSubscription>(o);
    return o2;
}

WrappedWireSubscription::WrappedWireSubscription(const RR_SHARED_PTR<ServiceSubscription>& parent,
                                                 const std::string& membername, const std::string& servicepath)
    : WireSubscriptionBase(parent, membername, servicepath)
{}

WrappedService_typed_packet WrappedWireSubscription::GetInValue(TimeSpec* time)
{
    RR_SHARED_PTR<WireConnectionBase> connection1;

    WrappedService_typed_packet o;

    o.packet = RR_STATIC_POINTER_CAST<MessageElement>(GetInValueBase(time, &connection1));
    if (!connection1)
        throw InvalidOperationException("Invalid subscription wire client");
    RR_SHARED_PTR<WrappedWireConnection> connection2 = rr_cast<WrappedWireConnection>(connection1);
    o.type = connection2->Type;
    // TODO: Make this more efficient
    try
    {
        o.stub = connection2->GetStub();
        o.context = o.stub->GetContext();
    }
    catch (InvalidOperationException&)
    {
        throw ValueNotSetException("Value not set");
    }

    return o;
}

bool WrappedWireSubscription::TryGetInValue(WrappedService_typed_packet& val, TimeSpec* time)
{
    RR_SHARED_PTR<WireConnectionBase> connection1;

    RR_INTRUSIVE_PTR<RRValue> packet1;
    bool ret = TryGetInValueBase(packet1, time, &connection1);
    if (!ret)
        return false;
    val.packet = RR_STATIC_POINTER_CAST<MessageElement>(packet1);
    if (!connection1)
        throw InvalidOperationException("Invalid subscription wire client");
    RR_SHARED_PTR<WrappedWireConnection> connection2 = rr_cast<WrappedWireConnection>(connection1);
    val.type = connection2->Type;

    // TODO: Make this more efficient
    try
    {
        val.stub = connection2->GetStub();
        val.context = val.stub->GetContext();
    }
    catch (InvalidOperationException&)
    {
        return false;
    }
    return ret;
}

void WrappedWireSubscription::SetRRDirector(WrappedWireSubscriptionDirector* director, int32_t id)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_Director.reset(director,
                      boost::bind(&ReleaseDirector<WrappedWireSubscriptionDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
}

void WrappedWireSubscription::ReleaseRRDirector()
{
    RR_SHARED_PTR<WrappedWireSubscriptionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1.swap(RR_Director);
    }
}

void WrappedWireSubscription::Close()
{
    ReleaseRRDirector();
    WireSubscriptionBase::Close();
}

void WrappedWireSubscription::fire_WireValueChanged(const RR_INTRUSIVE_PTR<RRValue>& value, const TimeSpec& time,
                                                    const RR_SHARED_PTR<WireConnectionBase>& connection)
{
    WrappedService_typed_packet val;
    val.packet = RR_STATIC_POINTER_CAST<MessageElement>(value);
    RR_SHARED_PTR<WrappedWireConnection> connection2 = rr_cast<WrappedWireConnection>(connection);
    val.type = connection2->Type;
    // TODO: Make this more efficient
    try
    {
        val.stub = connection2->GetStub();
        val.context = val.stub->GetContext();
    }
    catch (InvalidOperationException&)
    {
        return;
    }
    RR_SHARED_PTR<WrappedWireSubscription> s = RR_STATIC_POINTER_CAST<WrappedWireSubscription>(shared_from_this());
    DIRECTOR_CALL3(WrappedWireSubscriptionDirector, RR_Director2->WireValueChanged(s, val, time));
}

WrappedWireSubscription_send_iterator::WrappedWireSubscription_send_iterator(
    const RR_SHARED_PTR<WrappedWireSubscription>& sub)
    : iter(sub)
{}

RR_SHARED_PTR<WrappedWireConnection> WrappedWireSubscription_send_iterator::Next()
{
    current_connection = RR_DYNAMIC_POINTER_CAST<WrappedWireConnection>(iter.Next());
    return current_connection;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedWireSubscription_send_iterator::GetStub()
{
    if (!current_connection)
    {
        throw InvalidOperationException("Invalid stub");
    }
    return current_connection->GetStub();
}

void WrappedWireSubscription_send_iterator::SetOutValue(const RR_INTRUSIVE_PTR<MessageElement>& value)
{
    iter.SetOutValue(value);
}

RR_SHARED_PTR<TypeDefinition> WrappedWireSubscription_send_iterator::GetType()
{
    if (!current_connection)
    {
        throw InvalidOperationException("Invalid operation");
    }

    return current_connection->Type;
}

WrappedWireSubscription_send_iterator::~WrappedWireSubscription_send_iterator() {}

WrappedPipeSubscription::WrappedPipeSubscription(const RR_SHARED_PTR<ServiceSubscription>& parent,
                                                 const std::string& membername, const std::string& servicepath,
                                                 int32_t max_recv_packets, int32_t max_send_backlog)
    : PipeSubscriptionBase(parent, membername, servicepath, max_recv_packets, max_send_backlog)
{}

WrappedService_typed_packet WrappedPipeSubscription::ReceivePacket()
{
    WrappedService_typed_packet o;
    bool ret = TryReceivePacket(o);
    if (!ret)
    {
        throw InvalidOperationException("PipeSubscription Receive Queue Empty");
    }
    return o;
}
bool WrappedPipeSubscription::TryReceivePacket(WrappedService_typed_packet& packet)
{
    return TryReceivePacketWait(packet, 0, false);
}
bool WrappedPipeSubscription::TryReceivePacketWait(WrappedService_typed_packet& packet, int32_t timeout, bool peek)
{
    while (true)
    {
        RR_SHARED_PTR<PipeEndpointBase> endpoint1;
        RR_INTRUSIVE_PTR<RRValue> packet1;
        bool ret = TryReceivePacketBaseWait(packet1, timeout, peek, &endpoint1);
        if (!ret)
            return false;
        packet.packet = RR_STATIC_POINTER_CAST<MessageElement>(packet1);
        if (!endpoint1)
            throw InvalidOperationException("Invalid subscription pipe endpoint");
        RR_SHARED_PTR<WrappedPipeEndpoint> endpoint2 = rr_cast<WrappedPipeEndpoint>(endpoint1);
        packet.type = endpoint2->Type;
        // TODO: Make this more efficient
        try
        {
            packet.stub = endpoint2->GetStub();
            packet.context = packet.stub->GetContext();
        }
        catch (InvalidOperationException&)
        {
            if (peek)
                return false;
            // The packet was already removed from the queue, but its client is closing, so it cannot be unpacked.
            // Return the next queued packet instead of reporting an empty queue while packets from other
            // connections are waiting
            timeout = 0;
            continue;
        }
        return true;
    }
}

void WrappedPipeSubscription::SetRRDirector(WrappedPipeSubscriptionDirector* director, int32_t id)
{
    boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
    RR_Director.reset(director,
                      boost::bind(&ReleaseDirector<WrappedPipeSubscriptionDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
}

void WrappedPipeSubscription::ReleaseRRDirector()
{
    RR_SHARED_PTR<WrappedPipeSubscriptionDirector> director1;
    {
        boost::unique_lock<boost::shared_mutex> lock(RR_Director_lock);
        director1.swap(RR_Director);
    }
}

void WrappedPipeSubscription::Close()
{
    ReleaseRRDirector();
    PipeSubscriptionBase::Close();
}

void WrappedPipeSubscription::fire_PipePacketReceived()
{
    RR_SHARED_PTR<WrappedPipeSubscription> s = RR_STATIC_POINTER_CAST<WrappedPipeSubscription>(shared_from_this());
    DIRECTOR_CALL3(WrappedPipeSubscriptionDirector, RR_Director2->PipePacketReceived(s));
}

WrappedPipeSubscription_send_iterator::WrappedPipeSubscription_send_iterator(
    const RR_SHARED_PTR<WrappedPipeSubscription>& sub)
    : iter(sub)
{}

RR_SHARED_PTR<WrappedPipeEndpoint> WrappedPipeSubscription_send_iterator::Next()
{
    current_connection = RR_DYNAMIC_POINTER_CAST<WrappedPipeEndpoint>(iter.Next());
    return current_connection;
}

void WrappedPipeSubscription_send_iterator::AsyncSendPacket(const RR_INTRUSIVE_PTR<MessageElement>& value)
{
    iter.AsyncSendPacket(value);
}

RR_SHARED_PTR<TypeDefinition> WrappedPipeSubscription_send_iterator::GetType()
{
    if (!current_connection)
    {
        throw InvalidOperationException("Invalid operation");
    }
    return current_connection->Type;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedPipeSubscription_send_iterator::GetStub()
{

    if (!current_connection)
    {
        throw InvalidOperationException("Invalid stub");
    }
    return current_connection->GetStub();
}

WrappedPipeSubscription_send_iterator::~WrappedPipeSubscription_send_iterator() {}

WrappedSubObjectSubscription::WrappedSubObjectSubscription(const RR_SHARED_PTR<SubObjectSubscription>& subscription)
{
    this->subscription = subscription;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedSubObjectSubscription::GetDefaultClient()
{
    return rr_cast<WrappedServiceStub>(subscription->GetDefaultClient<RRObject>());
}

WrappedServiceSubscription_TryDefaultClientRes WrappedSubObjectSubscription::TryGetDefaultClient()
{
    WrappedServiceSubscription_TryDefaultClientRes o;
    o.res = subscription->TryGetDefaultClient<WrappedServiceStub>(o.client);
    return o;
}

RR_SHARED_PTR<WrappedServiceStub> WrappedSubObjectSubscription::GetDefaultClientWait(int32_t timeout)
{
    return rr_cast<WrappedServiceStub>(subscription->GetDefaultClientWait<RRObject>(timeout));
}

WrappedServiceSubscription_TryDefaultClientRes WrappedSubObjectSubscription::TryGetDefaultClientWait(int32_t timeout)
{
    WrappedServiceSubscription_TryDefaultClientRes o;
    o.res = subscription->TryGetDefaultClientWait<WrappedServiceStub>(o.client, timeout);
    return o;
}

void WrappedSubObjectSubscription::AsyncGetDefaultClient(int32_t timeout, AsyncStubReturnDirector* handler, int32_t id)
{
    boost::shared_ptr<AsyncStubReturnDirector> sphandler(
        handler, boost::bind(&ReleaseDirector<AsyncStubReturnDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    subscription->AsyncGetDefaultClient<RRObject>(
        boost::bind(&AsyncStubReturn_handler, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), sphandler),
        timeout);
}

void WrappedSubObjectSubscription::Close() { subscription->Close(); }

RR_SHARED_PTR<RobotRaconteurNode> WrappedSubObjectSubscription::GetNode() { return subscription->GetNode(); }

std::vector<ServiceSubscriptionClientID> WrappedServiceInfo2SubscriptionServicesToVector(
    std::map<ServiceSubscriptionClientID, ServiceInfo2Wrapped>& infos)
{
    std::vector<ServiceSubscriptionClientID> o;
    BOOST_FOREACH (const ServiceSubscriptionClientID& id, infos | boost::adaptors::map_keys)
    {
        o.push_back(id);
    }
    return o;
}

std::vector<ServiceSubscriptionClientID> WrappedServiceSubscriptionClientsToVector(
    std::map<ServiceSubscriptionClientID, RR_SHARED_PTR<WrappedServiceStub> >& clients)
{
    std::vector<ServiceSubscriptionClientID> o;
    BOOST_FOREACH (const ServiceSubscriptionClientID& id, clients | boost::adaptors::map_keys)
    {
        o.push_back(id);
    }
    return o;
}

static RR_SHARED_PTR<ServiceSubscriptionFilter> WrappedSubscribeService_LoadFilter(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& filter)
{
    RR_SHARED_PTR<ServiceSubscriptionFilter> filter2;
    if (filter)
    {
        filter2 = RR_MAKE_SHARED<ServiceSubscriptionFilter>();
        filter2->ServiceNames = filter->ServiceNames;
        filter2->TransportSchemes = filter->TransportSchemes;
        filter2->Attributes = filter->Attributes;
        filter2->AttributesMatchOperation = filter->AttributesMatchOperation;
        filter2->MaxConnections = filter->MaxConnections;
        BOOST_FOREACH (RR_SHARED_PTR<WrappedServiceSubscriptionFilterNode>& n, filter->Nodes)
        {
            if (!n)
                continue;
            RR_SHARED_PTR<ServiceSubscriptionFilterNode> n2 = RR_MAKE_SHARED<ServiceSubscriptionFilterNode>();
            n2->NodeID = n->NodeID;
            n2->NodeName = n->NodeName;
            n2->Username = n->Username;
            n2->Credentials = node->UnpackMapType<std::string, RRValue>(
                RR_DYNAMIC_POINTER_CAST<MessageElementNestedElementList>(n->Credentials));
            filter2->Nodes.push_back(n2);
        }

        if (filter->Predicate)
        {
            filter2->Predicate = boost::bind(&WrappedServiceSubscriptionFilterPredicateDirector::CallPredicate,
                                             filter->Predicate, RR_BOOST_PLACEHOLDERS(_1));
        }
    }

    return filter2;
}

RR_SHARED_PTR<WrappedServiceInfo2Subscription> WrappedSubscribeServiceInfo2(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::vector<std::string>& service_types,
    const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& filter)
{
    RR_SHARED_PTR<ServiceSubscriptionFilter> filter2 = WrappedSubscribeService_LoadFilter(node, filter);

    RR_SHARED_PTR<ServiceInfo2Subscription> sub = node->SubscribeServiceInfo2(service_types, filter2);

    return RR_MAKE_SHARED<WrappedServiceInfo2Subscription>(sub);
}

RR_SHARED_PTR<WrappedServiceSubscription> WrappedSubscribeServiceByType(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::vector<std::string>& service_types,
    const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& filter)
{

    RR_SHARED_PTR<ServiceSubscriptionFilter> filter2 = WrappedSubscribeService_LoadFilter(node, filter);

    RR_SHARED_PTR<ServiceSubscription> sub = node->SubscribeServiceByType(service_types, filter2);

    return RR_MAKE_SHARED<WrappedServiceSubscription>(sub);
}

RR_SHARED_PTR<WrappedServiceSubscription> WrappedSubscribeService(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::vector<std::string>& url, const std::string& username,
    const boost::intrusive_ptr<MessageElementData>& credentials, const std::string& objecttype)
{
    boost::intrusive_ptr<RRMap<std::string, RRValue> > credentials2;
    if (credentials)
        credentials2 = rr_cast<RRMap<std::string, RRValue> >(
            node->UnpackMapType<std::string, RRValue>(rr_cast<MessageElementNestedElementList>(credentials)));

    RR_SHARED_PTR<ServiceSubscription> sub = node->SubscribeService(url, username, credentials2, objecttype);
    return RR_MAKE_SHARED<WrappedServiceSubscription>(sub);
}

RR_SHARED_PTR<WrappedServiceSubscription> WrappedSubscribeService(
    const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& url, const std::string& username,
    const boost::intrusive_ptr<MessageElementData>& credentials, const std::string& objecttype)
{
    boost::intrusive_ptr<RRMap<std::string, RRValue> > credentials2;
    if (credentials)
        credentials2 = rr_cast<RRMap<std::string, RRValue> >(
            node->UnpackMapType<std::string, RRValue>(rr_cast<MessageElementNestedElementList>(credentials)));

    RR_SHARED_PTR<ServiceSubscription> sub = node->SubscribeService(url, username, credentials2, objecttype);
    return RR_MAKE_SHARED<WrappedServiceSubscription>(sub);
}

// WrappedServiceSubscriptionManager

WrappedServiceSubscriptionManagerDetails::WrappedServiceSubscriptionManagerDetails()
{
    ConnectionMethod = ServiceSubscriptionManager_CONNECTION_METHOD_DEFAULT;
    Enabled = false;
}

WrappedServiceSubscriptionManagerDetails::WrappedServiceSubscriptionManagerDetails(
    const std::string& Name, ServiceSubscriptionManager_CONNECTION_METHOD ConnectionMethod,
    const std::vector<std::string>& Urls, const std::string& UrlUsername,
    const RR_INTRUSIVE_PTR<MessageElementData>& UrlCredentials, const std::vector<std::string>& ServiceTypes,
    const RR_SHARED_PTR<WrappedServiceSubscriptionFilter>& Filter, bool Enabled)
    : Name(Name), ConnectionMethod(ConnectionMethod), Urls(Urls), UrlUsername(UrlUsername),
      UrlCredentials(UrlCredentials), ServiceTypes(ServiceTypes), Filter(Filter), Enabled(Enabled)
{}

static void WrappedSubscriptionManager_convert_details(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                                       const WrappedServiceSubscriptionManagerDetails& in,
                                                       ServiceSubscriptionManagerDetails& out)
{
    out.Name = in.Name;
    out.ConnectionMethod = in.ConnectionMethod;
    out.Urls = in.Urls;
    out.UrlUsername = in.UrlUsername;
    boost::intrusive_ptr<RRMap<std::string, RRValue> > credentials2;
    if (in.UrlCredentials)
        credentials2 = rr_cast<RRMap<std::string, RRValue> >(
            node->UnpackMapType<std::string, RRValue>(rr_cast<MessageElementNestedElementList>(in.UrlCredentials)));
    out.UrlCredentials = credentials2;
    out.ServiceTypes = in.ServiceTypes;
    out.Filter = WrappedSubscribeService_LoadFilter(node, in.Filter);
    out.Enabled = in.Enabled;
}

static void WrappedSubscriptionManager_convert_details(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                                       const ServiceSubscriptionManagerDetails& in,
                                                       WrappedServiceSubscriptionManagerDetails& out)
{
    out.Name = in.Name;
    out.ConnectionMethod = in.ConnectionMethod;
    out.Urls = in.Urls;
    out.ServiceTypes = in.ServiceTypes;
    out.Enabled = in.Enabled;
}

WrappedServiceSubscriptionManager::WrappedServiceSubscriptionManager()

{
    _Init(std::vector<WrappedServiceSubscriptionManagerDetails>(), RobotRaconteurNode::sp());
}

WrappedServiceSubscriptionManager::WrappedServiceSubscriptionManager(const boost::shared_ptr<RobotRaconteurNode>& node)
{
    _Init(std::vector<WrappedServiceSubscriptionManagerDetails>(), node);
}

WrappedServiceSubscriptionManager::WrappedServiceSubscriptionManager(
    const std::vector<WrappedServiceSubscriptionManagerDetails>& details)
{
    _Init(details, RobotRaconteurNode::sp());
}

WrappedServiceSubscriptionManager::WrappedServiceSubscriptionManager(
    const std::vector<WrappedServiceSubscriptionManagerDetails>& details, const RR_SHARED_PTR<RobotRaconteurNode>& node)
{
    _Init(details, node);
}

void WrappedServiceSubscriptionManager::_Init(const std::vector<WrappedServiceSubscriptionManagerDetails>& details,
                                              const RR_SHARED_PTR<RobotRaconteurNode>& node)
{

    std::vector<ServiceSubscriptionManagerDetails> details2;
    BOOST_FOREACH (const WrappedServiceSubscriptionManagerDetails& d, details)
    {
        ServiceSubscriptionManagerDetails d2;
        WrappedSubscriptionManager_convert_details(node, d, d2);
        details2.push_back(d2);
    }

    RR_SHARED_PTR<RobotRaconteurNode> node1 = node;
    if (!node1)
        node1 = RobotRaconteurNode::sp();
    subscription_manager = RR_MAKE_SHARED<ServiceSubscriptionManager>(node1);
    subscription_manager->Init(details2);
}

void WrappedServiceSubscriptionManager::AddSubscription(const WrappedServiceSubscriptionManagerDetails& details)
{
    ServiceSubscriptionManagerDetails details2;
    WrappedSubscriptionManager_convert_details(GetNode(), details, details2);
    subscription_manager->AddSubscription(details2);
}

void WrappedServiceSubscriptionManager::RemoveSubscription(const std::string& name, bool close)
{
    subscription_manager->RemoveSubscription(name, close);
    boost::mutex::scoped_lock lock(this_lock);
    subscriptions.erase(name);
}

void WrappedServiceSubscriptionManager::EnableSubscription(const std::string& name)
{
    subscription_manager->EnableSubscription(name);
}

void WrappedServiceSubscriptionManager::DisableSubscription(const std::string& name, bool close)
{
    subscription_manager->DisableSubscription(name, close);
    if (close)
    {
        boost::mutex::scoped_lock lock(this_lock);
        subscriptions.erase(name);
    }
}

RR_SHARED_PTR<WrappedServiceSubscription> WrappedServiceSubscriptionManager::GetSubscription(const std::string& name,
                                                                                             bool force_create)
{
    {
        boost::mutex::scoped_lock lock(this_lock);
        boost::unordered_map<std::string, RR_SHARED_PTR<WrappedServiceSubscription> >::iterator e =
            subscriptions.find(name);
        if (e != subscriptions.end())
        {
            return e->second;
        }
    }

    RR_SHARED_PTR<ServiceSubscription> sub = subscription_manager->GetSubscription(name, force_create);
    if (!sub)
    {
        return RR_SHARED_PTR<WrappedServiceSubscription>();
    }

    RR_SHARED_PTR<WrappedServiceSubscription> sub2 = RR_MAKE_SHARED<WrappedServiceSubscription>(sub);
    {
        boost::mutex::scoped_lock lock(this_lock);
        subscriptions.insert(std::make_pair(name, sub2));
    }
    return sub2;
}

bool WrappedServiceSubscriptionManager::IsConnected(const std::string& name)
{
    return subscription_manager->IsConnected(name);
}

bool WrappedServiceSubscriptionManager::IsEnabled(const std::string& name)
{
    return subscription_manager->IsEnabled(name);
}

void WrappedServiceSubscriptionManager::Close(bool close_subscriptions)
{
    subscription_manager->Close(close_subscriptions);
    boost::mutex::scoped_lock lock(this_lock);
    subscriptions.clear();
}

std::vector<std::string> WrappedServiceSubscriptionManager::GetSubscriptionNames()
{
    return subscription_manager->GetSubscriptionNames();
}

std::vector<WrappedServiceSubscriptionManagerDetails> WrappedServiceSubscriptionManager::GetSubscriptionDetails()
{
    std::vector<ServiceSubscriptionManagerDetails> details = subscription_manager->GetSubscriptionDetails();
    std::vector<WrappedServiceSubscriptionManagerDetails> details2;
    BOOST_FOREACH (const ServiceSubscriptionManagerDetails& d, details)
    {
        WrappedServiceSubscriptionManagerDetails d2;
        WrappedSubscriptionManager_convert_details(GetNode(), d, d2);
        details2.push_back(d2);
    }
    return details2;
}

RR_SHARED_PTR<RobotRaconteurNode> WrappedServiceSubscriptionManager::GetNode()
{
    return subscription_manager->GetNode();
}

HandlerErrorInfo::HandlerErrorInfo() { this->error_code = 0; }
HandlerErrorInfo::HandlerErrorInfo(const RobotRaconteurException& exp)
{
    this->error_code = exp.ErrorCode;
    this->errormessage = exp.Message;
    this->errorname = exp.Error;
    this->errorsubname = exp.ErrorSubName;
    try
    {
        this->param_ = CreateMessageElement("errorparam", detail::packing::PackVarType(exp.ErrorParam, NULL));
    }
    catch (std::exception&)
    {
        // TODO: log error
    }
}
HandlerErrorInfo::HandlerErrorInfo(const boost::shared_ptr<RobotRaconteurException>& exp)
{
    if (!exp)
    {
        this->error_code = 0;
    }
    else
    {
        this->error_code = exp->ErrorCode;
        this->errormessage = exp->Message;
        this->errorname = exp->Error;
        this->errorsubname = exp->ErrorSubName;
        try
        {
            this->param_ = CreateMessageElement("errorparam", detail::packing::PackVarType(exp->ErrorParam, NULL));
        }
        catch (std::exception&)
        {
            // TODO: log error
        }
    }
}

HandlerErrorInfo::HandlerErrorInfo(const boost::intrusive_ptr<MessageEntry>& m)
{
    if (!m)
    {
        error_code = 0;
    }
    else
    {
        this->error_code = m->Error;
        this->errorname = m->FindElement("errorname")->CastDataToString();
        this->errormessage = m->FindElement("errorstring")->CastDataToString();
        RR_INTRUSIVE_PTR<MessageElement> errorsubname;
        if (m->TryFindElement("errorsubname", errorsubname))
        {
            this->errorsubname = errorsubname->CastDataToString();
        }
        RR_INTRUSIVE_PTR<MessageElement> param_;
        if (m->TryFindElement("errorparam", param_))
        {
            this->param_ = param_;
        }
    }
}

HandlerErrorInfo::HandlerErrorInfo(uint32_t error_code, const std::string& errorname, const std::string& errormessage,
                                   const std::string& errorsubname,
                                   const boost::intrusive_ptr<RobotRaconteur::MessageElement>& param_)
{
    this->error_code = error_code;
    this->errorname = errorname;
    this->errormessage = errormessage;
    this->errorsubname = errorsubname;
    this->param_ = param_;
}

void HandlerErrorInfo::ToMessageEntry(const RR_INTRUSIVE_PTR<MessageEntry>& m) const
{
    m->elements.clear();
    m->Error = (MessageErrorType)error_code;
    m->AddElement("errorname", stringToRRArray(errorname));
    m->AddElement("errorstring", stringToRRArray(errormessage));
    if (!errorsubname.empty())
    {
        m->AddElement("errorsubname", stringToRRArray(errorsubname));
    }

    if (param_)
    {
        try
        {
            param_->ElementName = "errorparam";
            m->elements.push_back(param_);
        }
        catch (std::exception&)
        {
            // TODO: Log Error
        }
    }
}

RR_SHARED_PTR<RobotRaconteurException> HandlerErrorInfo::ToException() const
{
    if (error_code == 0)
    {
        return RR_SHARED_PTR<RobotRaconteurException>();
    }

    RR_INTRUSIVE_PTR<RRValue> err1;
    if (param_)
    {
        try
        {
            err1 = detail::packing::UnpackVarType(param_, NULL);
        }
        catch (std::exception&)
        {
            // TODO: Log Error
        }
    }

    RR_SHARED_PTR<RobotRaconteurException> err = RR_MAKE_SHARED<RobotRaconteurException>(
        (MessageErrorType)error_code, errorname, errormessage, errorsubname, err1);

    return err;
}

void UserLogRecordHandlerBase::SetHandler(UserLogRecordHandlerDirector* director, int32_t id)
{
    RR_SHARED_PTR<UserLogRecordHandlerDirector> spdirector;
    if (director)
    {
        spdirector.reset(director,
                         boost::bind(&ReleaseDirector<UserLogRecordHandlerDirector>, RR_BOOST_PLACEHOLDERS(_1), id));
    }
    boost::mutex::scoped_lock lock(handler_director_lock);
    handler_director.swap(spdirector);
}

void UserLogRecordHandlerBase::HandleLogRecord(const RRLogRecord& record)
{
    try
    {
        RR_SHARED_PTR<UserLogRecordHandlerDirector> spdirector;
        {
            boost::mutex::scoped_lock lock(handler_director_lock);
            spdirector = handler_director;
        }
        if (spdirector)
        {
            DIRECTOR_CALL2(spdirector->HandleLogRecord(record));
        }
    }
    catch (std::exception& err)
    {
        std::cerr << "Error handling log record in wrapped language: " << err.what() << std::endl;
    }
}

#ifdef RR_PYTHON
bool PythonTracebackPrintExc = false;
void SetPythonTracebackPrintExc(bool value) { PythonTracebackPrintExc = value; }
void InitPythonTracebackPrintExc()
{
    PythonTracebackPrintExc = false;
    const char* p_cstr = std::getenv("ROBOTRACONTEUR_PYTHON_TRACEBACK_PRINT_EXC");
    if (!p_cstr)
    {
        return;
    }

    std::string p(p_cstr);
    boost::to_lower(p);
    boost::trim(p);
    if (p == "true" || p == "on" || p == "1")
    {
        PythonTracebackPrintExc = true;
        return;
    }
}
#endif

} // namespace RobotRaconteur
