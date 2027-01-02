/*!
@file TrickHLA/encoding/VariableArrayEncoderBase.cpp
@ingroup TrickHLA
@brief This class represents the variable array base encoder implementation.

@copyright Copyright 2025 United States Government as represented by the
Administrator of the National Aeronautics and Space Administration.
No copyright is claimed in the United States under Title 17, U.S. Code.
All Other Rights Reserved.

\par<b>Responsible Organization</b>
Simulation and Graphics Branch, Mail Code ER7\n
Software, Robotics & Simulation Division\n
NASA, Johnson Space Center\n
2101 NASA Parkway, Houston, TX  77058

@tldh
@trick_link_dependency{VariableArrayEncoderBase.cpp}
@trick_link_dependency{EncoderBase.cpp}
@trick_link_dependency{../DebugHandler.cpp}
@trick_link_dependency{../Types.cpp}
@trick_link_dependency{../utils/Utilities.cpp}


@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, June 2025, --, Initial implementation.}
@revs_end

*/

// System include files.
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

// Trick include files.
#include "trick/attributes.h"
#include "trick/parameter_types.h"

// TrickHLA include files.
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/HLAStandardSupport.hh"
#include "TrickHLA/MemoryServices.hh"
#include "TrickHLA/MemoryServices_impl.hh" // NOLINT(misc-include-cleaner)
#include "TrickHLA/encoding/EncoderBase.hh"
#include "TrickHLA/encoding/VariableArrayEncoderBase.hh"

// HLA include files.
#include "RTI/encoding/DataElement.h" // NOLINT(misc-include-cleaner)

using namespace RTI1516_NAMESPACE;
using namespace std;
using namespace TrickHLA;

VariableArrayEncoderBase::VariableArrayEncoderBase(
   void         *addr,
   ATTRIBUTES   *attr,
   string const &name )
   : EncoderBase( name ),
     address( addr ),
     type( ( attr != nullptr ) ? attr->type : TRICK_VOID ),
     type_name( ( attr != nullptr ) ? attr->type_name : "UNSUPPORTED_TYPE" ),
     type_size( ( attr != nullptr ) ? MemoryServices::get_sizeof_type( attr->type_name ) : 0 ),
     var_address( nullptr ),
     var_element_count( 0 ),
     data_elements()
{
   if ( this->address == nullptr ) {
      ostringstream errmsg;
      errmsg << "The variable address is <nullptr> for variable '"
             << data_name << "'. Please make sure the Trick variable"
             << " is allocated memory by the Trick Memory Manager.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   if ( attr == nullptr ) {
      ostringstream errmsg;
      errmsg << "Unexpected <nullptr> Trick attributes. Please make sure the"
             << " variable is allocated memory by the Trick Memory Manager.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
      return;
   }

   // Set the persistent flags about the trick variable.
   this->is_array_flag         = ( attr->num_index > 0 );
   this->is_1d_array_flag      = ( attr->num_index == 1 );
   this->is_static_array_flag  = is_array() && ( attr->index[attr->num_index - 1].size != 0 );
   this->is_dynamic_array_flag = is_array() && ( attr->index[attr->num_index - 1].size == 0 );

   if ( is_static_in_size() ) {
      this->var_element_count = MemoryServices::get_static_var_element_count( attr );
   } else {
      // Dynamic variable array size calculation.
      calculate_var_element_count();
   }
}

VariableArrayEncoderBase::~VariableArrayEncoderBase()
{
   while ( !data_elements.empty() ) {
      delete data_elements.back();
      data_elements.back() = nullptr;
      data_elements.pop_back();
   }
}

void VariableArrayEncoderBase::update_before_encode()
{
   return;
}

void VariableArrayEncoderBase::update_after_decode()
{
   return;
}

size_t VariableArrayEncoderBase::get_data_size()
{
   size_t byte_count = 0;

   if ( address != nullptr ) {
      calculate_var_element_count();

      switch ( type ) {
         case TRICK_STRING: {
            if ( is_dynamic_array() ) {
               string const *str_array = *static_cast< std::string ** >( address );
               for ( size_t i = 0; i < var_element_count; ++i ) {
                  byte_count += str_array[i].size(); // cppcheck-suppress [useStlAlgorithm]
               }
            } else {
               byte_count = var_element_count;
            }
            break;
         }
         case TRICK_WSTRING: {
            if ( is_dynamic_array() ) {
               wstring const *wstr_array = *static_cast< std::wstring ** >( address );
               for ( size_t i = 0; i < var_element_count; ++i ) {
                  byte_count += wstr_array[i].size(); // cppcheck-suppress [useStlAlgorithm]
               }
               byte_count *= sizeof( wchar_t );
            } else {
               byte_count = sizeof( wchar_t ) * var_element_count;
            }
            break;
         }
         default: {
            byte_count = type_size * var_element_count;
            break;
         }
      }
   }
   return byte_count;
}

void VariableArrayEncoderBase::calculate_var_element_count()
{
   // Calculate the size if the variable is dynamic and the variable address
   // has changed from our cached address.
   if ( is_dynamic_array() && ( *static_cast< void ** >( address ) != var_address ) ) {

      // Remember the actual Trick variable address.
      var_address = *static_cast< void ** >( address );

      // Dynamic array is a pointer so check for nullptr.
      if ( var_address != nullptr ) {
         this->var_element_count = MemoryServices::get_size( var_address );
      } else {
         this->var_element_count = 0;
      }
   }
}

void VariableArrayEncoderBase::resize_trick_var(
   size_t const new_size )
{
   // Trick array variable size does not match the new size.
   if ( is_dynamic_array()
        && ( new_size > 0 )
        && ( ( new_size != var_element_count )
             || ( *( static_cast< void ** >( address ) ) == nullptr ) ) ) {

      if ( ( type == TRICK_STRING ) || ( type == TRICK_WSTRING ) ) {
         // MemoryServices::resize_array does not support std::string or std::wstring
         // so reallocate a new array and delete the old one.
         if ( *( static_cast< void ** >( address ) ) != nullptr ) {
            MemoryServices::delete_var( *( static_cast< void ** >( address ) ) );
         }
         *( static_cast< void ** >( address ) ) =
            static_cast< void * >( MemoryServices::declare_var( type_name.c_str(), new_size ) );
      } else {
         if ( *( static_cast< void ** >( address ) ) == nullptr ) {
            *( static_cast< void ** >( address ) ) =
               static_cast< void * >( MemoryServices::declare_var( type_name.c_str(), new_size ) );
         } else {
            *( static_cast< void ** >( address ) ) =
               static_cast< void * >( MemoryServices::resize_array(
                  *( static_cast< void ** >( address ) ), new_size ) );
         }
      }

      // Update the cached variable address and element count for the new size.
      this->var_address       = *static_cast< void ** >( address );
      this->var_element_count = new_size;

      if ( *static_cast< void ** >( address ) == nullptr ) {
         ostringstream errmsg;
         errmsg << "Could not allocate memory for Trick variable"
                << " '" << data_name << "' of Trick determined type (name:'"
                << trickTypeCharString( type, type_name.c_str() )
                << "', type:" << type << ") for user defined type '"
                << type_name << "' for " << new_size << " elements!\n";
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
      }
   }
}
