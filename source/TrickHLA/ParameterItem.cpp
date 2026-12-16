/*!
@file TrickHLA/ParameterItem.cpp
@ingroup TrickHLA
@brief This class represents a queue for holding HLA parameters.

@copyright Copyright 2019 United States Government as represented by the
Administrator of the National Aeronautics and Space Administration.
No copyright is claimed in the United States under Title 17, U.S. Code.
All Other Rights Reserved.

\par<b>Responsible Organization</b>
Simulation and Graphics Branch, Mail Code ER7\n
Software, Robotics & Simulation Division\n
NASA, Johnson Space Center\n
2101 NASA Parkway, Houston, TX  77058

@tldh
@trick_link_dependency{DebugHandler.cpp}
@trick_link_dependency{Item.cpp}
@trick_link_dependency{ParameterItem.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA/ER7, TrickHLA, Feb 2009, --, Initial implementation.}
@rev_entry{Dan Dexter, NASA ER7, TrickHLA, March 2019, --, Version 2 origin.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@revs_end

*/

// System includes.
#include <cstring>
#include <string>
// IWYU pragma: no_include <_string.h>

// Trick includes.
#include "trick/message_type.h"

// TrickHLA includes.
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/HLAStandardSupport.hh"
#include "TrickHLA/Item.hh"
#include "TrickHLA/MemoryServices.hh"
#include "TrickHLA/MemoryServices_impl.hh" // IWYU pragma: keep
#include "TrickHLA/ParameterItem.hh"

// C++11 deprecated dynamic exception specifications for a function so we need
// to silence the warnings coming from the IEEE 1516 declared functions.
// This should work for both GCC and Clang.
#if defined( IEEE_1516_2010 )
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wdeprecated"
#endif

// HLA include files.
#include "RTI/VariableLengthData.h"

#if defined( IEEE_1516_2010 )
#   pragma GCC diagnostic pop
#endif

using namespace RTI1516_NAMESPACE;
using namespace std;
using namespace TrickHLA;

/*!
@job_class{initialization}
*/
ParameterItem::ParameterItem(
   std::size_t const                            parameter_index,
   RTI1516_NAMESPACE::VariableLengthData const *param_value )
   : Item(),
     index( parameter_index ),
     size( 0 ),
     data( nullptr )
{
   if ( param_value != nullptr ) {
      size = param_value->size();
      if ( size > 0 ) {
         data = MemoryServices::declare_var( data, size );
         std::memcpy( data, param_value->data(), size ); // flawfinder: ignore
      }
   }
}

/*!
@job_class{initialization}
*/
ParameterItem::ParameterItem(
   ParameterItem const &rhs )
   : Item(),
     index( rhs.index ),
     size( ( rhs.data != nullptr ) ? rhs.size : 0 ),
     data( nullptr )
{
   if ( ( size > 0 ) && ( rhs.data != nullptr ) ) {
      data = MemoryServices::declare_var( data, size );
      std::memcpy( data, rhs.data, size ); // flawfinder: ignore
   }
}

/*!
@job_class{shutdown}
*/
ParameterItem::~ParameterItem()
{
   clear();
}

void ParameterItem::clear()
{
   if ( data != nullptr ) {
      if ( MemoryServices::is_alloced( data )
           && !MemoryServices::delete_var( data ) ) {
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Failed to delete Trick Memory for 'data'\n", MSG_WARNING );
      }
      data  = nullptr;
      size  = 0;
      index = 0;
   }
}
