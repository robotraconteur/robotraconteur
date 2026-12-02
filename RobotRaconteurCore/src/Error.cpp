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

#ifdef ROBOTRACONTEUR_CORE_USE_STDAFX
#include "stdafx.h"
#endif

#include "RobotRaconteur/Error.h"
#include "RobotRaconteur/ErrorUtil.h"
#include "RobotRaconteur/RobotRaconteurConstants.h"
#include "RobotRaconteur/DataTypesPacking.h"

namespace RobotRaconteur
{

RobotRaconteurException::RobotRaconteurException() : std::runtime_error("")
{
    ErrorCode = MessageErrorType_None;
    what_string = RobotRaconteurException::ToString();
}

RobotRaconteurException::RobotRaconteurException(MessageErrorType ErrorCode, const std::string& error,
                                                 const std::string& message, const std::string& sub_name,
                                                 const RR_INTRUSIVE_PTR<RRValue>& param_)
    : std::runtime_error((error + " " + message).c_str())
{
    Error = error;
    Message = message;
    this->ErrorCode = ErrorCode;
    this->ErrorSubName = sub_name;
    this->ErrorParam = param_;
    what_string = RobotRaconteurException::ToString();
}

RobotRaconteurException::RobotRaconteurException(const std::string& message, std::exception& innerexception)
    : std::runtime_error(message.c_str())
{
    RR_UNUSED(innerexception);
    ErrorCode = MessageErrorType_UnknownError;
    Message = message;
    what_string = RobotRaconteurException::ToString();
}

std::string RobotRaconteurException::ToString() { return "RobotRaconteurException: " + Error + ": " + Message; }

const char* RobotRaconteurException::what() const throw() { return what_string.c_str(); }

#define RR_EXCEPTION_DEF_1(exp_cpp_type, exp_code, exp_type_str)                                                       \
    exp_cpp_type::exp_cpp_type(const std::string& message, const std::string& sub_type,                                \
                               const RR_INTRUSIVE_PTR<RRValue>& param_)                                                \
        : RobotRaconteurException(exp_code, exp_type_str, message, sub_type, param_)                                   \
    {}

#define RR_EXCEPTION_DEF_2(exp_cpp_type, exp_code)                                                                     \
    exp_cpp_type::exp_cpp_type(const std::string& error, const std::string& message, const std::string& sub_type,      \
                               const RR_INTRUSIVE_PTR<RRValue>& param_)                                                \
        : RobotRaconteurException(exp_code, error, message, sub_type, param_)                                          \
    {}                                                                                                                 \
    exp_cpp_type::exp_cpp_type(std::exception& innerexception)                                                         \
        : RobotRaconteurException(exp_code, typeid(innerexception).name(), innerexception.what(), "",                  \
                                  RR_INTRUSIVE_PTR<RRValue>())                                                         \
    {}

RR_EXCEPTION_TYPES_INIT(RR_EXCEPTION_DEF_1, RR_EXCEPTION_DEF_2)

#undef RR_EXCEPTION_DEF_1
#undef RR_EXCEPTION_DEF_2

void RobotRaconteurExceptionUtil::ExceptionToMessageEntry(std::exception& exception,
                                                          const RR_INTRUSIVE_PTR<MessageEntry>& entry)
{
    if (dynamic_cast<RobotRaconteurException*>(&exception) != 0)
    {
        RobotRaconteurException* r = static_cast<RobotRaconteurException*>(&exception);
        entry->Error = r->ErrorCode;
        entry->AddElement("errorname", stringToRRArray(r->Error));
        entry->AddElement("errorstring", stringToRRArray(r->Message));
        if (!r->ErrorSubName.empty())
        {
            entry->AddElement("errorsubname", stringToRRArray(r->ErrorSubName));
        }

        if (r->ErrorParam)
        {
            try
            {
                entry->AddElement("errorparam", detail::packing::PackVarType(r->ErrorParam, NULL));
            }
            catch (std::exception& exp)
            {
                // TODO: Log Error
            }
        }
    }
    else
    {
        entry->Error = MessageErrorType_RemoteError;
        entry->AddElement("errorname", stringToRRArray(std::string(typeid(exception).name())));
        entry->AddElement("errorstring", stringToRRArray(std::string(exception.what())));
    }
}

namespace
{
// An error reply from a remote node may lack these elements or carry another type. Use an empty string, so the
// exception is still built from the error code and the request is completed instead of stranded.
std::string MessageEntryErrorElementString(const RR_INTRUSIVE_PTR<MessageEntry>& entry, MessageStringRef name)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!entry->TryFindElement(name, el) || !el)
    {
        return "";
    }
    try
    {
        return el->CastDataToString();
    }
    catch (std::exception&)
    {
        return "";
    }
}
} // namespace

#define RR_MessageEntryToException_M1(exp_cpp_type, exp_code, exp_type_str)                                            \
    case exp_code:                                                                                                     \
        return RR_MAKE_SHARED<exp_cpp_type>(error_string, error_sub_name, error_param);

#define RR_MessageEntryToException_M2(exp_cpp_type, exp_code)                                                          \
    case exp_code:                                                                                                     \
        return RR_MAKE_SHARED<exp_cpp_type>(error_name, error_string, error_sub_name, error_param);

RR_SHARED_PTR<RobotRaconteurException> RobotRaconteurExceptionUtil::MessageEntryToException(
    const RR_INTRUSIVE_PTR<MessageEntry>& entry)
{
    std::string error_name = MessageEntryErrorElementString(entry, "errorname");
    std::string error_string = MessageEntryErrorElementString(entry, "errorstring");
    std::string error_sub_name = MessageEntryErrorElementString(entry, "errorsubname");
    RR_INTRUSIVE_PTR<RRValue> error_param;

    RR_INTRUSIVE_PTR<MessageElement> param_m;
    if (entry->TryFindElement("errorparam", param_m))
    {
        try
        {
            error_param = detail::packing::UnpackVarType(param_m, NULL);
        }
        catch (std::exception& exp)
        {
            // TODO: log error
        }
    }

    switch (entry->Error)
    {
        RR_EXCEPTION_TYPES_INIT(RR_MessageEntryToException_M1, RR_MessageEntryToException_M2)
    default:
        break;
    }

    return RR_MAKE_SHARED<RobotRaconteurException>(entry->Error, error_name, error_string, error_sub_name, error_param);
}

#define RR_ThrowMessageEntryException_M1(exp_cpp_type, exp_code, exp_type_str)                                         \
    case exp_code:                                                                                                     \
        throw exp_cpp_type(error_string, error_sub_name, error_param);

#define RR_ThrowMessageEntryException_M2(exp_cpp_type, exp_code)                                                       \
    case exp_code:                                                                                                     \
        throw exp_cpp_type(error_name, error_string, error_sub_name, error_param);

void RobotRaconteurExceptionUtil::ThrowMessageEntryException(const RR_INTRUSIVE_PTR<MessageEntry>& entry)
{
    std::string error_name = MessageEntryErrorElementString(entry, "errorname");
    std::string error_string = MessageEntryErrorElementString(entry, "errorstring");
    std::string error_sub_name = MessageEntryErrorElementString(entry, "errorsubname");
    RR_INTRUSIVE_PTR<RRValue> error_param;

    RR_INTRUSIVE_PTR<MessageElement> param_m;
    if (entry->TryFindElement("errorparam", param_m))
    {
        try
        {
            error_param = detail::packing::UnpackVarType(param_m, NULL);
        }
        catch (std::exception& exp)
        {
            // TODO: log error
        }
    }

    switch (entry->Error)
    {
        RR_EXCEPTION_TYPES_INIT(RR_ThrowMessageEntryException_M1, RR_ThrowMessageEntryException_M2)
    default:
        break;
    }

    throw RobotRaconteurException(entry->Error, error_name, error_string, error_sub_name, error_param);
}

#define RR_DownCastException_M1(exp_cpp_type, exp_code, exp_type_str)                                                  \
    case exp_code:                                                                                                     \
        return RR_MAKE_SHARED<exp_cpp_type>(err.Message, err.ErrorSubName, err.ErrorParam);

#define RR_DownCastException_M2(exp_cpp_type, exp_code)                                                                \
    case exp_code:                                                                                                     \
        return RR_MAKE_SHARED<exp_cpp_type>(err.Error, err.Message, err.ErrorSubName, err.ErrorParam);

RR_SHARED_PTR<RobotRaconteurException> RobotRaconteurExceptionUtil::DownCastException(RobotRaconteurException& err)
{
    switch (err.ErrorCode)
    {
        RR_EXCEPTION_TYPES_INIT(RR_DownCastException_M1, RR_DownCastException_M2)
    default:
        break;
    }

    return RR_MAKE_SHARED<RobotRaconteurException>(err.ErrorCode, err.Error, err.Message, err.ErrorSubName,
                                                   err.ErrorParam);
}

RR_SHARED_PTR<RobotRaconteurException> RobotRaconteurExceptionUtil::DownCastException(
    const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    RobotRaconteurException* err1 = err.get();
    return DownCastException(*err1);
}

RR_SHARED_PTR<RobotRaconteurException> RobotRaconteurExceptionUtil::ExceptionToSharedPtr(std::exception& err,
                                                                                         MessageErrorType default_type)
{
    RobotRaconteurException* err2 = dynamic_cast<RobotRaconteurException*>(&err);
    if (err2)
    {
        return DownCastException(*err2);
    }
    else
    {
        if (default_type == MessageErrorType_UnknownError)
        {
            return RR_MAKE_SHARED<UnknownException>(std::string(typeid(err).name()), std::string(err.what()));
        }
        else
        {
            RobotRaconteurException err3(default_type, std::string(typeid(err).name()), std::string(err.what()), "",
                                         RR_INTRUSIVE_PTR<RRValue>());
            return DownCastException(err3);
        }
    }
}

#define RR_DownCastAndThrowException_M1(exp_cpp_type, exp_code, exp_type_str)                                          \
    case exp_code:                                                                                                     \
        throw exp_cpp_type(err.Message, err.ErrorSubName, err.ErrorParam);

#define RR_DownCastAndThrowException_M2(exp_cpp_type, exp_code)                                                        \
    case exp_code:                                                                                                     \
        throw exp_cpp_type(err.Error, err.Message, err.ErrorSubName, err.ErrorParam);

void RobotRaconteurExceptionUtil::DownCastAndThrowException(RobotRaconteurException& err)
{
    switch (err.ErrorCode)
    {
        RR_EXCEPTION_TYPES_INIT(RR_DownCastAndThrowException_M1, RR_DownCastAndThrowException_M2)
    default:
        break;
    }

    throw RobotRaconteurException(err.ErrorCode, err.Error, err.Message, err.ErrorSubName, err.ErrorParam);
}

void RobotRaconteurExceptionUtil::DownCastAndThrowException(const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    RobotRaconteurException* err1 = err.get();
    DownCastAndThrowException(*err1);
}
} // namespace RobotRaconteur
