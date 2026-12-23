/*!
@file TrickHLA/Interaction.cpp
@ingroup TrickHLA
@brief This class represents an HLA Interaction that is managed by Trick.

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
@trick_link_dependency{Federate.cpp}
@trick_link_dependency{Interaction.cpp}
@trick_link_dependency{InteractionHandler.cpp}
@trick_link_dependency{InteractionItem.cpp}
@trick_link_dependency{Parameter.cpp}
@trick_link_dependency{ParameterItem.cpp}
@trick_link_dependency{Types.cpp}
@trick_link_dependency{time/Int64BaseTime.cpp}
@trick_link_dependency{time/Int64Interval.cpp}
@trick_link_dependency{time/Int64Time.cpp}
@trick_link_dependency{utils/MutexLock.cpp}
@trick_link_dependency{utils/MutexProtection.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, L3 Titan Group, DSES, Aug 2006, --, Initial implementation.}
@rev_entry{Dan Dexter, NASA ER7, TrickHLA, March 2019, --, Version 2 origin.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@revs_end

*/

// System includes.
#include <cstring>
#include <iomanip>
#include <sstream>
#include <string>
// IWYU pragma: no_include <_string.h>

// Trick includes.
#include "trick/message_type.h"

// TrickHLA includes.
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/Federate.hh"
#include "TrickHLA/HLAStandardSupport.hh"
#include "TrickHLA/Interaction.hh"
#include "TrickHLA/InteractionHandler.hh"
#include "TrickHLA/InteractionItem.hh"
#include "TrickHLA/ItemQueue.hh"
#include "TrickHLA/MemoryServices.hh"
#include "TrickHLA/MemoryServices_impl.hh" // NOLINT(misc-include-cleaner)
#include "TrickHLA/Parameter.hh"
#include "TrickHLA/ParameterItem.hh"
#include "TrickHLA/Types.hh"
#include "TrickHLA/time/Int64BaseTime.hh"
#include "TrickHLA/time/Int64Time.hh"
#include "TrickHLA/time/TimeManagementServices.hh"
#include "TrickHLA/utils/MutexLock.hh"
#include "TrickHLA/utils/MutexProtection.hh"
#include "TrickHLA/utils/StringUtilities.hh"
#include "TrickHLA/utils/Utilities.hh"

// C++11 deprecated dynamic exception specifications for a function so we need
// to silence the warnings coming from the IEEE 1516 declared functions.
// This should work for both GCC and Clang.
#if defined( IEEE_1516_2010 )
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wdeprecated"
#endif

// HLA include files.
#include "RTI/Enums.h" // IWYU pragma: keep
#include "RTI/Exception.h"
#include "RTI/RTIambassador.h"
#include "RTI/Typedefs.h"
#include "RTI/VariableLengthData.h"
#include "RTI/time/HLAinteger64Time.h" // NOLINT(misc-include-cleaner)

#if defined( IEEE_1516_2010 )
#   include "RTI/Handle.h"
#   pragma GCC diagnostic pop
#endif

using namespace RTI1516_NAMESPACE;
using namespace std;
using namespace TrickHLA;

/*!
 * @job_class{initialization}
 */
Interaction::Interaction()
   : FOM_name(),
     publish( false ),
     subscribe( false ),
     preferred_order( TRANSPORT_SPECIFIED_IN_FOM ),
     param_count( 0 ),
     parameters( nullptr ),
     handler( nullptr ),
     mutex(),
     changed( false ),
     received_as_TSO( false ),
     time( 0.0 ),
     federate( nullptr ),
     class_handle(),
     user_supplied_tag_size( 0 ),
     user_supplied_tag_capacity( 0 ),
     user_supplied_tag( nullptr )
{
   return;
}

/*!
 * @job_class{shutdown}
 */
Interaction::~Interaction()
{
   // NOTE: Do not do HLA clean up (i.e. call remove()) from within the
   // destructor. Because restoring a Trick checkpoint will result in the
   // destructor being called on the old data. The result would be the
   // Interaction Class will be unsubscribed from the federation, provided
   // the HLA restore completes before the Trick memory manager calls the
   // destructor. Meaning after a checkpoint restore, the federate would no
   // longer get that interaction.

   if ( user_supplied_tag != nullptr ) {
      if ( !MemoryServices::delete_var( user_supplied_tag ) ) {
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      "Failed to delete Trick Memory for 'user_supplied_tag'\n", MSG_WARNING );
      }
      user_supplied_tag      = nullptr;
      user_supplied_tag_size = 0;
   }

   // Make sure we destroy the mutex.
   mutex.destroy();
}

/*!
 * @job_class{initialization}
 */
void Interaction::initialize(
   Federate *fed )
{
   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;

   this->federate = fed;
   if ( federate == nullptr ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr TrickHLA-Federate!\n" );
   }

   // Make sure we have a valid object FOM name.
   if ( FOM_name.empty() ) {
      ostringstream errmsg;
      errmsg << "Missing Interaction FOM Name."
             << " Please check your input or modified-data files to make sure the"
             << " Interaction FOM name is correctly specified.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   // TODO: Get the preferred order by parsing the FOM.
   //
   // Do a quick bounds check on the 'preferred_order' value.
   if ( ( preferred_order < TRANSPORT_FIRST_VALUE ) || ( preferred_order > TRANSPORT_LAST_VALUE ) ) {
      ostringstream errmsg;
      errmsg << "For Interaction '" << get_FOM_name()
             << "', the 'preferred_order' is not valid and must be one"
             << " of TRANSPORT_SPECIFIED_IN_FOM, TRANSPORT_TIMESTAMP_ORDER or"
             << " TRANSPORT_RECEIVE_ORDER. Please check your input or modified-data"
             << " files to make sure the 'preferred_order' is correctly specified.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   // If we have an parameter count but no parameters then let the user know.
   if ( ( param_count > 0 ) && ( parameters == nullptr ) ) {
      ostringstream errmsg;
      errmsg << "For Interaction '" << get_FOM_name()
             << "', the 'param_count' is " << param_count
             << " but no 'parameters' are specified. Please check your input or"
             << " modified-data files to make sure the Interaction Parameters are"
             << " correctly specified.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   // If we have parameters but the parameter-count is invalid then let
   // the user know.
   if ( ( param_count <= 0 ) && ( parameters != nullptr ) ) {
      ostringstream errmsg;
      errmsg << "For Interaction '" << get_FOM_name()
             << "', the 'param_count' is " << param_count
             << " but 'parameters' have been specified. Please check your input"
             << " or modified-data files to make sure the Interaction Parameters"
             << " are correctly specified.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   // Reset the TrickHLA Parameters count if it is negative or if there
   // are no attributes.
   if ( ( param_count < 0 ) || ( parameters == nullptr ) ) {
      param_count = 0;
   }

   // Verify parameter FOM names and also check for duplicate parameter FOM names.
   for ( int i = 0; i < param_count; ++i ) {
      // Validate the FOM-name to make sure we don't have a problem with the
      // list of names as well as get a difficult to debug runtime error for
      // the string constructor if we had a null FOM-name.
      if ( parameters[i].get_FOM_name().empty() ) {
         ostringstream errmsg;
         errmsg << "Interaction '" << get_FOM_name() << "' has a missing Parameter"
                << " FOM Name at array index " << i << ". Please check your input"
                << " or modified-data files to make sure the interaction parameter"
                << " FOM name is correctly specified.\n";
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
      }

      // Since Interaction updates are sent as a ParameterHandleValueMap there can be
      // no duplicate Parameters because the map only allows unique ParameterHandles.
      for ( int k = i + 1; k < param_count; ++k ) {
         if ( !parameters[k].get_FOM_name().empty()
              && ( parameters[i].get_FOM_name() == parameters[k].get_FOM_name() ) ) {
            ostringstream errmsg;
            errmsg << "Interaction '" << get_FOM_name() << "' has Parameters"
                   << " at array indexes " << i << " and " << k
                   << " that have the same FOM Name '" << parameters[i].get_FOM_name()
                   << "'. Please check your input or modified-data files to"
                   << " make sure the interaction parameters do not use"
                   << " duplicate FOM names.\n";
            DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
         }
      }
   }

   // We must have an interaction handler specified, otherwise we can not
   // process the interaction.
   if ( handler == nullptr ) {
      ostringstream errmsg;
      errmsg << "An Interaction-Handler for 'handler' was not specified for the '"
             << get_FOM_name() << "' interaction. Please check your input or"
             << " modified-data files to make sure an Interaction-Handler is"
             << " correctly specified.\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   } else {

      // Initialize the Interaction-Handler.
      handler->initialize_callback( this );
   }

   // Register the interaction time to handle time multiplier changes.
   fed->get_time_management_service()->register_handler( &time );

   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
}

/*! @brief Encode/setup the checkpoint data structures. */
void Interaction::convert_data_before_checkpoint()
{
   if ( handler != nullptr ) {
      handler->convert_data_before_checkpoint();
   }
}

/*! @brief Restore the state of this class from the Trick checkpoint. */
void Interaction::restore_data_after_checkpoint()
{
   if ( handler != nullptr ) {
      handler->initialize_callback( this );
      handler->restore_data_after_checkpoint();
   }
}

/*! @brief Clear/release the memory used for the checkpoint data structures. */
void Interaction::free_converted_data_for_checkpoint()
{
   if ( handler != nullptr ) {
      handler->free_converted_data_for_checkpoint();
   }
}

void Interaction::set_user_supplied_tag(
   unsigned char const *tag,
   size_t               tag_size )
{
   if ( tag_size > user_supplied_tag_capacity ) {
      user_supplied_tag_capacity = tag_size;
      if ( user_supplied_tag == nullptr ) {
         user_supplied_tag = MemoryServices::declare_var( user_supplied_tag,
                                                          (int)user_supplied_tag_capacity );
      } else {
         user_supplied_tag = MemoryServices::resize_array( user_supplied_tag,
                                                           (int)user_supplied_tag_capacity );
      }
   }
   user_supplied_tag_size = tag_size;
   if ( tag != nullptr ) {
      std::memcpy( user_supplied_tag, tag, user_supplied_tag_size ); // flawfinder: ignore
   } else {
      std::memset( user_supplied_tag, 0, user_supplied_tag_size );
   }
}

/*!
 * @details Called from the virtual destructor.
 * @job_class{shutdown}
 */
void Interaction::remove() // RETURN: -- None.
{
   // Only remove the Interaction if the federate has not been shutdown.
   if ( !federate->is_shutdown_called() ) {

      // Get the RTI-Ambassador and check for nullptr.
      RTIambassador *rti_amb = federate->get_RTI_ambassador();
      if ( rti_amb != nullptr ) {
         if ( is_publish() ) {

            // Macro to save the FPU Control Word register value.
            TRICKHLA_SAVE_FPU_CONTROL_WORD;

            // Un-publish the Interaction.
            try {
               if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
                  ostringstream msg;
                  msg << "Unpublish Interaction '" << get_FOM_name() << "'\n";
                  DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
               }

               rti_amb->unpublishInteractionClass( get_class_handle() );
            } catch ( RTI1516_NAMESPACE::Exception const &e ) {
               DebugHandler::print_exception( __PRETTY_FUNCTION__, __LINE__, e );
            }

            // Macro to restore the saved FPU Control Word register value.
            TRICKHLA_RESTORE_FPU_CONTROL_WORD;
            TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
         }

         // Un-subscribe from the Interaction
         unsubscribe_from_interaction();
      }
   }
}

void Interaction::setup_preferred_order_with_RTI()
{
   // Just return if the user wants to use the default preferred order
   // specified in the FOM. Return if the interaction is not published since
   // we can only change the preferred order for publish interactions.
   if ( ( preferred_order == TRANSPORT_SPECIFIED_IN_FOM ) || !is_publish() ) {
      return;
   }

   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return;
   }

   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
      ostringstream msg;
      msg << "Published Interaction '" << get_FOM_name() << "' Preferred-Order:"
          << ( preferred_order == TRANSPORT_TIMESTAMP_ORDER ? "TIMESTAMP" : "RECEIVE" )
          << "\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // Macro to save the FPU Control Word register value.
   TRICKHLA_SAVE_FPU_CONTROL_WORD;

   // Change the preferred order.
   try {
      switch ( preferred_order ) {
         case TRANSPORT_RECEIVE_ORDER: {
            rti_amb->changeInteractionOrderType( this->class_handle,
                                                 RTI1516_NAMESPACE::RECEIVE );
            break;
         }
         case TRANSPORT_TIMESTAMP_ORDER:
         default: {
            rti_amb->changeInteractionOrderType( this->class_handle,
                                                 RTI1516_NAMESPACE::TIMESTAMP );
            break;
         }
      }
   } catch ( RTI1516_NAMESPACE::InteractionClassNotPublished const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::FederateNotExecutionMember const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::InteractionClassNotDefined const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::RestoreInProgress const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::RTIinternalError const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::SaveInProgress const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::NotConnected const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      if ( federate != nullptr ) {
         federate->set_connection_lost();
      }
   } catch ( RTI1516_NAMESPACE::Exception const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   }
   // Macro to restore the saved FPU Control Word register value.
   TRICKHLA_RESTORE_FPU_CONTROL_WORD;
   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
}

void Interaction::publish_interaction()
{
   // The RTI must be ready and the flag must be set to publish.
   if ( !is_publish() ) {
      return;
   }

   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return;
   }

   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
      ostringstream msg;
      msg << "Interaction '" << get_FOM_name() << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // Macro to save the FPU Control Word register value.
   TRICKHLA_SAVE_FPU_CONTROL_WORD;

   // Publish the Interaction
   try {
      rti_amb->publishInteractionClass( this->class_handle );
   } catch ( RTI1516_NAMESPACE::FederateNotExecutionMember const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::InteractionClassNotDefined const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::RestoreInProgress const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::RTIinternalError const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::SaveInProgress const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   } catch ( RTI1516_NAMESPACE::NotConnected const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      if ( federate != nullptr ) {
         federate->set_connection_lost();
      }
   } catch ( RTI1516_NAMESPACE::Exception const &e ) {
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
   }
   // Macro to restore the saved FPU Control Word register value.
   TRICKHLA_RESTORE_FPU_CONTROL_WORD;
   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
}

void Interaction::unpublish_interaction()
{
   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return;
   }

   // Subscribe to the interaction.
   if ( is_publish() ) {

      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
         ostringstream msg;
         msg << "Interaction '" << get_FOM_name() << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      // Macro to save the FPU Control Word register value.
      TRICKHLA_SAVE_FPU_CONTROL_WORD;

      try {
         rti_amb->unpublishInteractionClass( this->class_handle );
      } catch ( RTI1516_NAMESPACE::InteractionClassNotDefined const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::FederateNotExecutionMember const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::SaveInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::RestoreInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::NotConnected const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
         if ( federate != nullptr ) {
            federate->set_connection_lost();
         }
      } catch ( RTI1516_NAMESPACE::RTIinternalError const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::Exception const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      }
      // Macro to restore the saved FPU Control Word register value.
      TRICKHLA_RESTORE_FPU_CONTROL_WORD;
      TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
   }
}

void Interaction::subscribe_to_interaction()
{
   // Get the RTI-Ambassador.
   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return;
   }

   // Subscribe to the interaction.
   if ( is_subscribe() ) {

      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
         ostringstream msg;
         msg << "Interaction '" << get_FOM_name() << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      // Macro to save the FPU Control Word register value.
      TRICKHLA_SAVE_FPU_CONTROL_WORD;

      try {
         rti_amb->subscribeInteractionClass( this->class_handle, true );
      } catch ( RTI1516_NAMESPACE::FederateNotExecutionMember const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::FederateServiceInvocationsAreBeingReportedViaMOM const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::InteractionClassNotDefined const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::RestoreInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::RTIinternalError const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::SaveInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::NotConnected const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
         if ( federate != nullptr ) {
            federate->set_connection_lost();
         }
      } catch ( RTI1516_NAMESPACE::Exception const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      }
      // Macro to restore the saved FPU Control Word register value.
      TRICKHLA_RESTORE_FPU_CONTROL_WORD;
      TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
   }
}

void Interaction::unsubscribe_from_interaction()
{
   // Get the RTI-Ambassador.
   RTIambassador *rti_amb = federate->get_RTI_ambassador();

   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return;
   }

   // Make sure we only unsubscribe an interaction that was subscribed to.
   if ( is_subscribe() ) {

      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
         ostringstream msg;
         msg << "Interaction '" << get_FOM_name() << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      // Macro to save the FPU Control Word register value.
      TRICKHLA_SAVE_FPU_CONTROL_WORD;

      try {
         rti_amb->unsubscribeInteractionClass( this->class_handle );
      } catch ( RTI1516_NAMESPACE::InteractionClassNotDefined const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::FederateNotExecutionMember const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::SaveInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::RestoreInProgress const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::NotConnected const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
         if ( federate != nullptr ) {
            federate->set_connection_lost();
         }
      } catch ( RTI1516_NAMESPACE::RTIinternalError const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      } catch ( RTI1516_NAMESPACE::Exception const &e ) {
         DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, e );
      }
      // Macro to restore the saved FPU Control Word register value.
      TRICKHLA_RESTORE_FPU_CONTROL_WORD;
      TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
   }
}

bool Interaction::send(
   RTI1516_NAMESPACE::VariableLengthData const &the_user_supplied_tag )
{
   // RTI must be ready and the flag must be set to publish.
   if ( !is_publish() ) {
      return ( false );
   }

   // Macro to save the FPU Control Word register value.
   TRICKHLA_SAVE_FPU_CONTROL_WORD;

   // Get the RTI-Ambassador.
   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return ( false );
   }

   ParameterHandleValueMap param_values_map;

   // For thread safety, lock here to avoid corrupting the parameters and use
   // braces to create scope for the mutex-protection to auto unlock the mutex.
   {
      // When auto_unlock_mutex goes out of scope it automatically unlocks the
      // mutex even if there is an exception.
      MutexProtection const auto_unlock_mutex( &mutex );

      // Add all the parameter values to the map.
      for ( int i = 0; i < param_count; ++i ) {
         param_values_map[parameters[i].get_parameter_handle()] = parameters[i].encode();
      }

      // Release mutex lock as auto_unlock_mutex goes out of scope
   }

   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
      ostringstream msg;
      msg << "As Reeive-Order Interaction '" << get_FOM_name() << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   bool successfuly_sent = false;
   try {
      // RECEIVE_ORDER with no timestamp.

      // Do not send any interactions if federate save / restore has begun (see
      // IEEE-1516.1-2010 sections 4.12, 4.20)
      if ( federate->should_publish_data() ) {
         // This call returns an event retraction handle but we
         // don't support event retraction so no need to store it.
         rti_amb->sendInteraction( this->class_handle,
                                   param_values_map,
                                   the_user_supplied_tag );
         successfuly_sent = true;
      }
   } catch ( RTI1516_NAMESPACE::Exception const &e ) {
      DebugHandler::print_exception( __PRETTY_FUNCTION__, __LINE__, e );
   }

   // Macro to restore the saved FPU Control Word register value.
   TRICKHLA_RESTORE_FPU_CONTROL_WORD;
   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;

   // Free the memory used in the parameter values map.
   param_values_map.clear();

   return ( successfuly_sent );
}

bool Interaction::send(
   double                                       send_HLA_time,
   RTI1516_NAMESPACE::VariableLengthData const &the_user_supplied_tag )
{
   // RTI must be ready and the flag must be set to publish.
   if ( !is_publish() ) {
      return ( false );
   }

   // Macro to save the FPU Control Word register value.
   TRICKHLA_SAVE_FPU_CONTROL_WORD;

   RTIambassador *rti_amb = federate->get_RTI_ambassador();
   if ( rti_amb == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr RTIambassador.\n", MSG_WARNING );
      return ( false );
   }

   ParameterHandleValueMap param_values_map;

   // For thread safety, lock here to avoid corrupting the parameters and use
   // braces to create scope for the mutex-protection to auto unlock the mutex.
   {
      // When auto_unlock_mutex goes out of scope it automatically unlocks the
      // mutex even if there is an exception.
      MutexProtection const auto_unlock_mutex( &mutex );

      // Add all the parameter values to the map.
      for ( int i = 0; i < param_count; ++i ) {
         if ( DebugHandler::show( DEBUG_LEVEL_7_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
            ostringstream msg;
            msg << "Adding '" << parameters[i].get_FOM_name() << "' to parameter map.\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
         }
         param_values_map[parameters[i].get_parameter_handle()] = parameters[i].encode();
      }

      // auto_unlock_mutex unlocks the mutex here as it goes out of scope.
   }

   // Update the timestamp.
   time.set( send_HLA_time );

   // Determine if the interaction should be sent with a timestamp.
   // See IEEE 1516.1-2010 Section 6.12.
   bool const send_with_timestamp = federate->time_management_service.in_time_regulating_state()
                                    && ( preferred_order != TRANSPORT_RECEIVE_ORDER );

   bool successfuly_sent = false;
   try {
      // Do not send any interactions if federate save or restore has begun (see
      // IEEE-1516.1-2010 sections 4.12, 4.20)
      if ( federate->should_publish_data() ) {

         // The message will only be sent as TSO if our Federate is in the HLA Time
         // Regulating state and the interaction prefers timestamp order.
         // See IEEE-1516.1-2010, Sections 6.6 and 8.1.1.
         if ( send_with_timestamp ) {

            if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
               ostringstream msg;
               msg << "Sending as Timestamp-Order, Interaction '" << get_FOM_name() << "' sent for time "
                   << setprecision( 18 ) << time.get_time_in_seconds() << " seconds.\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
            }

            // This call returns an event retraction handle but we
            // don't support event retraction so no need to store it.
            // Send in Timestamp Order.
            rti_amb->sendInteraction( this->class_handle,
                                      param_values_map,
                                      the_user_supplied_tag,
                                      time.get() );
            successfuly_sent = true;

         } else {
            if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
               ostringstream msg;
               msg << "Sending as Receive-Order, Interaction '" << get_FOM_name()
                   << "' is time-regulating:" << ( federate->time_management_service.in_time_regulating_state() ? "Yes" : "No" )
                   << " with preferred-order:" << ( ( preferred_order == TRANSPORT_RECEIVE_ORDER ) ? "Receive" : "Timestamp" )
                   << "\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
            }

            // Send in Receive Order (i.e. with no timestamp).
            rti_amb->sendInteraction( this->class_handle,
                                      param_values_map,
                                      the_user_supplied_tag );
            successfuly_sent = true;
         }
      }
   } catch ( RTI1516_NAMESPACE::InvalidLogicalTime const &e ) {
      // Macro to restore the saved FPU Control Word register value.
      TRICKHLA_RESTORE_FPU_CONTROL_WORD;
      TRICKHLA_VALIDATE_FPU_CONTROL_WORD;
      string rti_err_msg;
      StringUtilities::to_string( rti_err_msg, e.what() );
      ostringstream errmsg;
      errmsg << " As " << ( send_with_timestamp ? "Timestamp Order" : "Receive Order" )
             << ", InvalidLogicalTime exception for " << get_FOM_name()
             << "  time:" << setprecision( 18 ) << time.get_time_in_seconds() << " ("
             << time.get_base_time() << " " << Int64BaseTime::get_base_unit()
             << " error message:'" << rti_err_msg << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
   } catch ( RTI1516_NAMESPACE::Exception const &e ) {
      string rti_err_msg;
      StringUtilities::to_string( rti_err_msg, e.what() );
      ostringstream errmsg;
      errmsg << " As " << ( send_with_timestamp ? "Timestamp Order" : "Receive Order" )
             << ", Interaction '" << get_FOM_name() << "' with exception '"
             << rti_err_msg << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
   }

   // Macro to restore the saved FPU Control Word register value.
   TRICKHLA_RESTORE_FPU_CONTROL_WORD;
   TRICKHLA_VALIDATE_FPU_CONTROL_WORD;

   // Free the memory used in the parameter values map.
   param_values_map.clear();

   return ( successfuly_sent );
}

void Interaction::process_interaction()
{
   // The Interaction data must have changed and the RTI must be ready.
   if ( !is_changed() ) {
      return;
   }

   // For thread safety, lock here to avoid corrupting the parameters and use
   // braces to create scope for the mutex-protection to auto unlock the mutex.
   {
      // When auto_unlock_mutex goes out of scope it automatically unlocks the
      // mutex even if there is an exception.
      MutexProtection const auto_unlock_mutex( &mutex );

      // Check the change flag again now that we have the lock on the mutex.
      if ( !is_changed() ) {
         return;
      }

      if ( DebugHandler::show( DEBUG_LEVEL_5_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
         string handle_str;
         StringUtilities::to_string( handle_str, class_handle );
         ostringstream msg;
         msg << "Handle-ID:" << handle_str << ", FOM_name:'" << get_FOM_name();
         if ( received_as_TSO ) {
            msg << "', HLA time:" << setprecision( 18 ) << time.get_time_in_seconds()
                << " seconds, Timestamp-Order\n";
         } else {
            msg << "', Receive-Order\n";
         }
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      // Unlock the mutex as the auto_unlock_mutex goes out of scope.
   }

   // Call the users interaction handler (callback) so that they can
   // continue processing the interaction.
   if ( handler != nullptr ) {
      if ( user_supplied_tag_size > 0 ) {
         handler->receive_interaction( VariableLengthData( user_supplied_tag, user_supplied_tag_size ) );
      } else {
         handler->receive_interaction( TrickHLA::EMPTY_USER_SUPPLIED_TAG );
      }
   }

   mark_unchanged();
}

bool Interaction::decode(
   InteractionItem *interaction_item )
{
   // Must be set to subscribe to the interaction and the interaction item
   // is not null, otherwise just return.
   if ( !is_subscribe() || ( interaction_item == nullptr ) ) {
      return false;
   }

   if ( DebugHandler::show( DEBUG_LEVEL_7_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
      string handle_str;
      StringUtilities::to_string( handle_str, class_handle );
      ostringstream msg;
      msg << "Handle-ID:" << handle_str << ", FOM_name:'" << get_FOM_name() << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // For thread safety, lock here to avoid corrupting the parameters.

   // When auto_unlock_mutex goes out of scope it automatically unlocks the
   // mutex even if there is an exception.
   MutexProtection const auto_unlock_mutex( &mutex );

   if ( interaction_item->is_timestamp_order() ) {
      // Update the timestamp.
      time.set( interaction_item->time );

      // Received in Timestamp Order (TSO).
      received_as_TSO = true;
   } else {
      // Receive Order (RO), not Timestamp Order (TSO).
      received_as_TSO = false;
   }

   // Extract the user supplied tag.
   if ( interaction_item->user_supplied_tag_size > 0 ) {
      set_user_supplied_tag( interaction_item->user_supplied_tag, interaction_item->user_supplied_tag_size );
      mark_changed();
   } else {
      set_user_supplied_tag( nullptr, 0 );
   }

   bool any_param_received = false;

   // Process all the parameter-items in the queue.
   while ( !interaction_item->parameter_queue.empty() ) {

      ParameterItem const *param_item = static_cast< ParameterItem * >( interaction_item->parameter_queue.front() );

      // Determine if we have a valid parameter-item.
      if ( ( param_item != nullptr ) && ( param_item->index < (size_t)param_count ) ) {

         if ( DebugHandler::show( DEBUG_LEVEL_7_TRACE, DEBUG_SOURCE_INTERACTION ) ) {
            ostringstream msg;
            msg << "Decoding '" << parameters[param_item->index].get_FOM_name()
                << "' from parameter map.\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
         }
         if ( parameters[param_item->index].decode( VariableLengthData( param_item->data, param_item->size ) ) ) {
            any_param_received = true;
         }
      }

      // Now that we extracted the data from the parameter-item remove it
      // from the queue.
      interaction_item->parameter_queue.pop();
   }

   if ( any_param_received ) {
      // Mark the interaction as changed.
      mark_changed();
   }
   return any_param_received;
}

Parameter *Interaction::get_parameter(
   string const &inter_FOM_name )
{
   for ( int i = 0; i < param_count; ++i ) {
      if ( !parameters[i].get_FOM_name().empty() ) {
         if ( inter_FOM_name.compare( parameters[i].get_FOM_name() ) == 0 ) {
            return ( &parameters[i] );
         }
      }
   }
   return nullptr;
}

void Interaction::mark_unchanged()
{
   this->changed = false;

   // Clear the change flag for each of the attributes as well.
   for ( int i = 0; i < param_count; ++i ) {
      parameters[i].mark_not_received();
   }
}

Federate *Interaction::get_federate() const
{
   return federate;
}
