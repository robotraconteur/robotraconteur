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

// RobotRaconteur::Utf8String: a std::string return value that holds UTF-8 text
//
// Python and Go use the std::string typemaps, which already treat the text as UTF-8. C# and Java
// have their own typemaps that return it as UTF-8 bytes: their default std::string typemaps decode
// with the ANSI code page (C# on Windows) or as modified UTF-8 (Java, which cannot read characters
// outside the BMP). Pass UTF-8 text in as boost::string_ref (boost_string_ref.i).

%{
namespace RobotRaconteur
{
typedef std::string Utf8String;
}
%}
namespace RobotRaconteur
{
typedef std::string Utf8String;
}

// The C# and Java typemaps are in RobotRaconteurNET/NETStringTypemaps.i and
// RobotRaconteurJava/JavaStringTypemaps.i
