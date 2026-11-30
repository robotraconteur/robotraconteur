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

#include "RobotRaconteur/ServiceFactory.h"
#include "RobotRaconteur/DataTypes.h"
#include "RobotRaconteur/ServiceDefinition.h"
#include <boost/algorithm/string.hpp>
#include <boost/thread/mutex.hpp>

namespace RobotRaconteur
{

RR_SHARED_PTR<RobotRaconteurNode> ServiceFactory::GetNode()
{
    RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
    if (!n)
        throw InvalidOperationException("Node has been released");
    return n;
}

void ServiceFactory::SetNode(const RR_SHARED_PTR<RobotRaconteurNode>& node)
{
    if (!this->node.expired())
        throw InvalidOperationException("Factory already registered");
    this->node = node;
}

// Protects the lazy initialization of ServiceFactory::sdef in all factories
static boost::mutex ServiceFactory_sdef_lock;

RR_SHARED_PTR<ServiceDefinition> ServiceFactory::ServiceDef()
{
    boost::mutex::scoped_lock lock(ServiceFactory_sdef_lock);
    if (sdef == 0)
    {
        // Parse before publishing, so that other threads and a failed parse never see a partial definition
        RR_SHARED_PTR<ServiceDefinition> sdef1 = RR_MAKE_SHARED<ServiceDefinition>();
        sdef1->FromString(DefString());
        sdef = sdef1;
    }
    return sdef;
}

std::string ServiceFactory::RemovePath(boost::string_ref path) { return SplitQualifiedName(path).get<1>().to_string(); }
} // namespace RobotRaconteur
