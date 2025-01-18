//    Copyright 2025 olokreZ ( Долгополов Василий Васильевич | Dolgopolov Vasily Vasilievich )
//
//    Licensed under the Apache License, Version 2.0 (the "License");
//    you may not use this file except in compliance with the License.
//    You may obtain a copy of the License at
//
//        http://www.apache.org/licenses/LICENSE-2.0
//
//    Unless required by applicable law or agreed to in writing, software
//    distributed under the License is distributed on an "AS IS" BASIS,
//    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//    See the License for the specific language governing permissions and
//    limitations under the License.

//
// Created by olokr on 18.01.2025.
//

#ifndef IINTERFACE_HPP
#define IINTERFACE_HPP

namespace oloproxx::core {
	enum EStatusInit
	{
		eInterfaceStatusInitOk	  = 0,
		eInterfaceStatusInitError = 1,
	};

	class IInterface
	{
	protected:
		IInterface( ) = default;

	public:
		virtual EStatusInit initialize( ) = 0;
		virtual void	    shutdown( )	  = 0;
		virtual ~IInterface( )		  = default;
	};

	template< class T > class CInterface
	{
		// TODO: meta class
	};
}    // namespace oloproxx::core

#endif	  //IINTERFACE_HPP
