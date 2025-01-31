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
// Created by olokr on 26.01.2025.
//

#pragma once
#include <engine/kernel/iinterface.hpp>
namespace oloproxx ::kernel {

	class ICommandLine : public CInterfaceT< ICommandLine >
	{
	public:
		virtual void CreateCommandLine( const char *commandline ) = 0;
		virtual void CreateCommandLine( int argc, char **argv )	  = 0;

		virtual const char *GetCmdline( ) const = 0;

		// Check whether a particular parameter exists
		virtual const char *CheckParam( const char *psz, const char **ppszValue = 0 ) const = 0;
		// A bool return of whether param exists, useful for just checking if param that is just a flag is set
		virtual bool HasParm( const char *psz ) const = 0;

		virtual void RemoveParm( const char *parm )			      = 0;
		virtual void AppendParm( const char *pszParm, const char *pszValues ) = 0;

		// Returns the argument after the one specified, or the default if not found
		virtual const char *ParmValue( const char *psz, const char *pDefaultVal = 0 ) const = 0;
		virtual int	    ParmValue( const char *psz, int nDefaultVal ) const		    = 0;
		virtual float	    ParmValue( const char *psz, float flDefaultVal ) const	    = 0;

		// Gets at particular parameters
		virtual int	    ParmCount( ) const		      = 0;
		virtual int	    FindParm( const char *psz ) const = 0;    // Returns 0 if not found.
		virtual const char *GetParm( int nIndex ) const	      = 0;

		// copies the string passwed
		virtual void SetParm( int nIndex, char const *pNewParm ) = 0;
	};

}    // namespace oloproxx::kernel

__INTERFACE_INSTANCE( oloproxx::kernel::ICommandLine, CommandLine )
