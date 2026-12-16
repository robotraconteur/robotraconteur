// Copyright 2011-2026 Wason Technology, LLC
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

#ifndef ROBOTRACONTEUR_NO_MANAGED_TRANSPORT

%{
#include "RobotRaconteur/ManagedTransport.h"
%}

%shared_ptr(RobotRaconteur::ManagedTransport)

namespace RobotRaconteur
{

class ManagedTransport : public Transport
{
public:
	ManagedTransport(const boost::shared_ptr<RobotRaconteur::RobotRaconteurNode>& node, const std::string& broker_address,
		const std::vector<std::string>& schemes,
		const std::map<std::string, std::string>& options = std::map<std::string, std::string>());
	ManagedTransport(const boost::shared_ptr<RobotRaconteur::RobotRaconteurNode>& node, int64_t fd,
		const std::vector<std::string>& schemes,
		const std::map<std::string, std::string>& options = std::map<std::string, std::string>());

	RR_RELEASE_GIL()
	void Start();
	RR_KEEP_GIL()

	bool IsBrokerConnected();
	bool IsExclusiveRequested();
	std::vector<std::string> GetSchemes();
	NodeID GetBrokerNodeID();
	std::string GetBrokerServiceURL(const std::string& service);

	virtual std::string GetUrlSchemeString() const;
	virtual std::vector<std::string> GetServerListenUrls();
	void Close();

	std::map<std::string, std::string> GetConnectionAttributes(uint32_t endpoint);
	bool IsSecurePeerIdentityVerified(uint32_t endpoint);
	std::string GetSecurePeerIdentity(uint32_t endpoint);

	RR_MAKE_METHOD_PRIVATE(GetConnectionAttributes)
	std::map<std::string, std::string> GetConnectionAttributes(const boost::shared_ptr<RobotRaconteur::RRObject>& obj);
	RR_MAKE_METHOD_PRIVATE(IsSecurePeerIdentityVerified)
	bool IsSecurePeerIdentityVerified(const boost::shared_ptr<RobotRaconteur::RRObject>& obj);
	RR_MAKE_METHOD_PRIVATE(GetSecurePeerIdentity)
	std::string GetSecurePeerIdentity(const boost::shared_ptr<RobotRaconteur::RRObject>& obj);

	// Creates, registers and starts the transports listed in ROBOTRACONTEUR_MANAGED_BROKERS
	static std::vector<boost::shared_ptr<RobotRaconteur::ManagedTransport> > CreateFromEnvironment(
		const boost::shared_ptr<RobotRaconteur::RobotRaconteurNode>& node);
};

}

%template(vectorptr_managedtransport) std::vector<boost::shared_ptr<RobotRaconteur::ManagedTransport> >;

#endif
