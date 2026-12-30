/*!
@file TrickHLA/MemoryServices.cpp
@ingroup TrickHLA
@brief Memory management services implementation class for TrickHLA.

@details This class provide the Trick-based memory management services used by
the TrickHLA source code for all memory management tasks.

@copyright Copyright 2026 United States Government as represented by the
Administrator of the National Aeronautics and Space Administration.
No copyright is claimed in the United States under Title 17, U.S. Code.
All Other Rights Reserved.

\par<b>Responsible Organization</b>
Simulation and Graphics Branch, Mail Code ER7\n
Software, Robotics & Simulation Division\n
NASA, Johnson Space Center\n
2101 NASA Parkway, Houston, TX  77058

@trick_parse{everything}

@python_module{TrickHLA}

@tldh
@trick_link_dependency{../../../source/TrickHLA/MemoryServices.cpp}

@revs_title
@revs_begin
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, July 2026, --, Initial implementation.}
@revs_end

*/

// System includes.
#include <climits>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <sstream>
#include <string>
// IWYU pragma: no_include <_stdlib.h>
// IWYU pragma: no_include <_string.h>
// IWYU pragma: no_include <_wchar.h>

// Trick includes.
#include "trick/MemoryManager.hh"
#include "trick/attributes.h"
#include "trick/message_type.h"

// TrickHLA includes.
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/MemoryServices.hh"
#include "TrickHLA/MemoryServices_impl.hh" // NOLINT(misc-include-cleaner)
#include "TrickHLA/Types.hh"

using namespace std;
using namespace TrickHLA;

/*!
 * @details This is a pure virtual destructor.
 * @job_class{shutdown}
 */
MemoryServices::~MemoryServices()
{
   return;
}

void *MemoryServices::declare_var(
   char const *declaration )
{
   return trick_MM->declare_var( declaration );
}

void *MemoryServices::declare_var(
   char const *enh_type_spec, std::size_t n_elems )
{
   return trick_MM->declare_var( enh_type_spec, (int)n_elems );
}

bool MemoryServices::delete_var(
   std::string const &var_name )
{
   // Delete the variable name in Trick memory.
   // NOTE: trick_MM->delete_var returns 0 on success and 1 on failure!
   if ( trick_MM->delete_var( const_cast< std::string & >( var_name ) ) ) {
      if ( DebugHandler::show( DEBUG_LEVEL_1_TRACE, DEBUG_SOURCE_MEMORY_SERVICES ) ) {
         ostringstream errmsg;
         errmsg << "Could not delete variable: '" << var_name << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }
      return false;
   }
   return true;
}

size_t MemoryServices::get_static_var_element_count(
   ATTRIBUTES *attr )
{
   size_t count = 0;

   if ( attr != nullptr ) {
      bool const is_array        = ( attr->num_index > 0 );
      bool const is_static_array = is_array && ( attr->index[attr->num_index - 1].size != 0 );

      if ( !is_array || is_static_array ) {
         // The user variable is either a primitive type or a static
         // multi-dimension array.
         count = 1;
         for ( int i = 0; i < attr->num_index; ++i ) {
            if ( attr->index[i].size > 0 ) {
               count *= attr->index[i].size;
            }
         }
      }
   }
   return count;
}

std::size_t MemoryServices::get_sizeof_type(
   std::string const &type_name )
{
   return trick_MM->sizeof_type( type_name.c_str() );
}

char *MemoryServices::cstrdup(
   char const *input )
{
   return trick_MM->mm_strdup( input );
}

char *MemoryServices::cstrdup(
   std::string const &input )
{
   return cstrdup( const_cast< char * >( input.c_str() ) );
}

wchar_t *MemoryServices::cwstrdup(
   char const *input )
{
   std::size_t const len  = std::strlen( input ) + 1; // flawfinder: ignore
   std::size_t       size = ( len <= INT_MAX ) ? (int)len : INT_MAX;

   /** @li Allocate the duplicate character string. */
   wchar_t *destination = nullptr;
   destination          = MemoryServices::declare_var( destination, "", 0, "", 1, &size );

   if ( destination != nullptr ) {
      /** @li Copy the contents of the original character string to the duplicate. */
      std::size_t const ret = std::mbstowcs( destination, input, size );
      if ( ret == static_cast< std::size_t >( -1 ) ) {
         // Delete the allocated memory.
         MemoryServices::delete_var( destination );
         destination = nullptr;
      }
   }

   /** @li Return the address of the new allocation. */
   return destination;
}

wchar_t *MemoryServices::cwstrdup(
   wchar_t const *input )
{
   std::size_t const len  = std::wcslen( input ) + 1; // flawfinder: ignore
   std::size_t       size = ( len <= INT_MAX ) ? (int)len : INT_MAX;

   /** @li Allocate the duplicate character string. */
   wchar_t *destination = nullptr;
   destination          = MemoryServices::declare_var( destination, "", 0, "", 1, &size );

   if ( destination != nullptr ) {
      /** @li Copy the contents of the original character string to the duplicate. */
      /** @li Return the address of the new allocation. */
      /** Protect against possible buffer overflow. */
      std::wcsncpy( destination, input, size - 1 ); // flawfinder: ignore
      destination[size - 1] = L'\0';
   }
   return destination;
}

wchar_t *MemoryServices::cwstrdup(
   std::wstring const &input )
{
   return cwstrdup( const_cast< wchar_t * >( input.c_str() ) );
}
