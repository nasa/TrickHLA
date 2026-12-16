/*!
@file TrickHLA/FedAmb.cpp
@ingroup TrickHLA
@brief Provides methods called by the Federate Ambassador.

\par<b>Assumptions and Limitations:</b>
- Derived class of abstract FederateAmbassador class to implement methods so
that RTI can call functions in the federate.
- None of the methods in this class are intended to be called from the Trick
S_define level.

@copyright Copyright 2026 United States Government as represented by the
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
@trick_link_dependency{FedAmb.cpp}
@trick_link_dependency{FedAmbBase.cpp}
@trick_link_dependency{Federate.cpp}
@trick_link_dependency{ObjectServices.cpp}
@trick_link_dependency{SaveRestoreServices.cpp}
@trick_link_dependency{Types.cpp}
@trick_link_dependency{utils/MutexLock.cpp}
@trick_link_dependency{utils/MutexProtection.cpp}

@revs_title
@revs_begin
@rev_entry{DMSO Programmer, DMSO, HLA, Mar 1998, --, HelloWorld Federate Ambassador.}
@rev_entry{Edwin Z. Crues, Titan Systems Corp., DIS, Feb 2002, --, HLA Ball Sim.}
@rev_entry{Dan Dexter, NASA ER7, TrickHLA, March 2019, --, Version 2 origin.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, July 2025, --, Add HLA 4 support}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, May 2026, --, Adjustments for SaveRestore support.}
@revs_end

*/

// System includes.
#include <cstdlib>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
// IWYU pragma: no_include <_stdlib.h>

// Trick includes.
#include "trick/message_type.h"

// TrickHLA includes.
#include "TrickHLA/Attribute.hh"
#include "TrickHLA/CompileConfig.hh" // IWYU pragma: keep
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/ExecutionControlBase.hh"
#include "TrickHLA/FedAmbBase.hh"
#include "TrickHLA/Federate.hh"
#include "TrickHLA/HLAStandardSupport.hh"
#include "TrickHLA/InteractionServices.hh"
#include "TrickHLA/Object.hh"
#include "TrickHLA/ObjectServices.hh"
#include "TrickHLA/SaveRestoreServices.hh"
#include "TrickHLA/Types.hh"
#include "TrickHLA/time/Int64Time.hh"
#include "TrickHLA/time/TimeManagementServices.hh"
#include "TrickHLA/utils/MutexProtection.hh"
#include "TrickHLA/utils/StringUtilities.hh"

// Ignore unused parameter warnings.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

#if defined( IEEE_1516_2025 )
#   include "TrickHLA/FedAmbHLA4.hh"
#else
// C++11 deprecated dynamic exception specifications for a function so we need
// to silence the warnings coming from the IEEE 1516 declared functions.
// This should work for both GCC and Clang.
#   pragma GCC diagnostic ignored "-Wdeprecated"

#   include "TrickHLA/FedAmbHLA3.hh"
#endif // IEEE_1516_2025

// HLA include files.
#include "RTI/Enums.h"
#include "RTI/Exception.h"
#include "RTI/Handle.h"
#include "RTI/Typedefs.h"
#include "RTI/VariableLengthData.h"
#include "RTI/time/HLAinteger64Time.h" // NOLINT(misc-include-cleaner)

#if defined( IEEE_1516_2025 )
#   include "RTI/time/LogicalTime.h" // IWYU pragma: keep
#else
#   include "RTI/LogicalTime.h" // IWYU pragma: keep
#endif                          // IEEE_1516_2025

using namespace RTI1516_NAMESPACE;
using namespace std;
using namespace TrickHLA;

/*!
 * @details In most cases, we would allocate and set default names in the
 * constructor. However, since we want this class to be Input
 * Processor friendly, we cannot do that here since the Input
 * Processor may not have been initialized yet. So, we have to
 * set the name information to nullptr and then allocate and set the
 * defaults in the initialization job if not already set in the
 * input stream.
 * @job_class{initialization}
 */
FedAmb::FedAmb(
   Federate &fed )
   : FedAmbBase( fed )
{
   return;
}

/*!
 * @job_class{shutdown}
 */
FedAmb::~FedAmb()
{
   return;
}

////////////////////////////////////
// Federation Management Services //
////////////////////////////////////

void FedAmb::connectionLost(
   wstring const &faultDescription )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( federate != nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string fault_msg;
         StringUtilities::to_string( fault_msg, faultDescription );
         ostringstream errmsg;
         errmsg << "Lost the connection to the RTI. Reason:'" << fault_msg << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }

      federate->set_connection_lost();

   } else {
      string fault_msg;
      StringUtilities::to_string( fault_msg, faultDescription );
      ostringstream errmsg;
      errmsg << "Lost the connection to the RTI. Reason:'"
             << fault_msg << "' Terminating the simulation!\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
      std::exit( -1 );
   }
}

void FedAmb::reportFederationExecutions(
   FederationExecutionInformationVector const &report )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

#if defined( IEEE_1516_2025 )
void FedAmb::reportFederationExecutionMembers(
   wstring const                                    &federationName,
   FederationExecutionMemberInformationVector const &report )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::reportFederationExecutionDoesNotExist(
   wstring const &federationName )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::federateResigned(
   wstring const &reasonForResignDescription )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}
#endif // IEEE_1516_2025

void FedAmb::synchronizationPointRegistrationSucceeded(
   wstring const &label )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string label_str;
      StringUtilities::to_string( label_str, label );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Label:'" ).append( label_str ).append( "'\n" ) );
   }

   federate->sync_point_registration_succeeded( label );
}

void FedAmb::synchronizationPointRegistrationFailed(
   wstring const                    &label,
   SynchronizationPointFailureReason reason )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string label_str;
      StringUtilities::to_string( label_str, label );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Label:'" ).append( label_str ).append( "'\n" ) );
   }
   federate->sync_point_registration_failed( label, reason );
}

void FedAmb::announceSynchronizationPoint(
   wstring const            &label,
   VariableLengthData const &userSuppliedTag )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string label_str;
      StringUtilities::to_string( label_str, label );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Label:'" ).append( label_str ).append( "'\n" ) );
   }
   federate->announce_sync_point( label, userSuppliedTag );
}

void FedAmb::federationSynchronized(
   wstring const           &label,
   FederateHandleSet const &failedToSyncSet )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string label_str;
      StringUtilities::to_string( label_str, label );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Label:'" ).append( label_str ).append( "'\n" ) );
   }

   federate->federation_synchronized( label );

   if ( !failedToSyncSet.empty() ) {
      string label_str;
      StringUtilities::to_string( label_str, label );

      ostringstream errmsg;
      errmsg << "These federate handles failed to synchronize for sync-point '"
             << label_str << "': ";

      for ( auto const &fed_handle : failedToSyncSet ) {
         string fed_handle_str;
         StringUtilities::to_string( fed_handle_str, fed_handle );
         errmsg << "'" << fed_handle_str << "' ";
      }
      errmsg << "\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
   }
}

void FedAmb::initiateFederateSave(
   wstring const &label )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   std::string save_label_str;
   Int64Time   i64time;

   // Get the current granted time.
   i64time = federate->get_granted_time();

   // Set the Save and Restore state.
   save_restore_service->save_set_label( label );
   save_restore_service->save_set_state( THLASaveProcessEnum::SAVE_REQUESTED );
   save_restore_service->save_set_time( i64time );

   // Convert the Save label wstring to a string.
   StringUtilities::to_string( save_label_str, label );

   // Status message.
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Label:'" ).append( save_label_str ).append( "'\n" ) );
   }

   return;
}

void FedAmb::initiateFederateSave(
   std::wstring const                   &label,
   RTI1516_NAMESPACE::LogicalTime const &time )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   std::string save_label_str;
   Int64Time   i64time;

   // Convert the time.
   i64time.set( time );

   // Set the Save and Restore state.
   save_restore_service->save_set_label( label );
   save_restore_service->save_set_state( THLASaveProcessEnum::SAVE_REQUESTED );
   save_restore_service->save_set_time( i64time );

   // Convert the Save label wstring to a string.
   StringUtilities::to_string( save_label_str, label );

   // Status message.
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      ostringstream msg;
      msg << "Label: '" << save_label_str << "', HLA-time:"
          << setprecision( 18 ) << i64time.get_time_in_seconds() << " seconds.\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   return;
}

void FedAmb::federationSaved()
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   // Mark the Save process as completed.
   save_restore_service->save_set_state( THLASaveProcessEnum::SAVE_COMPLETE );

   return;
}

void FedAmb::federationNotSaved(
   SaveFailureReason reason )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   // Check the state of the local Save process.
   THLASaveProcessEnum const save_state = save_restore_service->save_get_state();
   if ( ( save_state != THLASaveProcessEnum::SAVE_UNSUPPORTED )
        && ( save_state != THLASaveProcessEnum::SAVE_NONE ) ) {
      // Mark the Save process as failed.
      save_restore_service->save_set_state( THLASaveProcessEnum::SAVE_FEDERATION_FAILED );
   }

   // Print out the reason for the failed save.
   save_restore_service->print_save_failure_reason( reason );

   return;
}

void FedAmb::federationSaveStatusResponse(
   FederateHandleSaveStatusPairVector const &response )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   return;
}

void FedAmb::requestFederationRestoreSucceeded(
   wstring const &label )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }
   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_REQUEST_SUCCEEDED );

   return;
}

void FedAmb::requestFederationRestoreFailed(
   wstring const &label )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }
   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_REQUEST_FAILED );

   return;
}

void FedAmb::federationRestoreBegun()
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   // Status report.
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      ostringstream msg;
      msg << "Federation Restore begun!\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // Tell ExecutionControl that the Restore has begun.
   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_BEGUN );
   execution_control->restore_begun();

   return;
}

void FedAmb::initiateFederateRestore(
#if defined( IEEE_1516_2025 )
   wstring const        &label,
   wstring const        &federateName,
   FederateHandle const &postRestoreFederateHandle )
#else
   wstring const &label,
   wstring const &federateName,
   FederateHandle postRestoreFederateHandle ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   save_restore_service->restore_label = label;
   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_INITIATED );

   // Convert federate name to string.
   string new_federate_name_str;
   save_restore_service->restore_name = federateName;
   StringUtilities::to_string( new_federate_name_str, federateName );

   // Report status.
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string label_str;
      StringUtilities::to_string( label_str, save_restore_service->restore_get_label() );
      ostringstream msg;
      msg << "Restore initiated for Label '" << label_str << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // Check for federate name change.
   if ( federate->name != new_federate_name_str ) {
      string label_str;
      StringUtilities::to_string( label_str, save_restore_service->restore_get_label() );
      ostringstream msg;
      msg << "Federate name change for Restore Label '" << label_str << "'\n"
          << "\tOld name: " << federate->name << "\n"
          << "\tNew name: " << new_federate_name_str << "\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }

   // Save off the restored federate handle.
   save_restore_service->restore_handle = postRestoreFederateHandle;

   // Tell ExecutionControl that restore has been initiated.
   execution_control->restore_initiated( label, federateName, postRestoreFederateHandle );

   return;
}

void FedAmb::federationRestored()
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_COMPLETE );

   return;
}

void FedAmb::federationNotRestored(
   RestoreFailureReason reason )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }
   save_restore_service->restore_set_state( THLARestoreProcessEnum::RESTORE_FAILED );
   save_restore_service->restore_failed_print_reason( reason );

   return;
}

void FedAmb::federationRestoreStatusResponse(
   FederateRestoreStatusVector const &response )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   // Clear the existing response vector and copy response.
   save_restore_service->restore_status_response.clear();
   for ( auto const &status : response ) {
      save_restore_service->restore_status_response.push_back( status );
   }

   return;
}

/////////////////////////////////////
// Declaration Management Services //
/////////////////////////////////////

void FedAmb::startRegistrationForObjectClass(
#if defined( IEEE_1516_2025 )
   ObjectClassHandle const &objectClass )
#else
   ObjectClassHandle objectClass ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::stopRegistrationForObjectClass(
#if defined( IEEE_1516_2025 )
   ObjectClassHandle const &objectClass )
#else
   ObjectClassHandle objectClass ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::turnInteractionsOn(
#if defined( IEEE_1516_2025 )
   InteractionClassHandle const &interactionClass )
#else
   InteractionClassHandle interactionClass ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::turnInteractionsOff(
#if defined( IEEE_1516_2025 )
   InteractionClassHandle const &interactionClass )
#else
   InteractionClassHandle interactionClass ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

////////////////////////////////
// Object Management Services //
////////////////////////////////

// 6.3
void FedAmb::objectInstanceNameReservationSucceeded(
   wstring const &objectInstanceName )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( object_service != nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string instance_name;
         StringUtilities::to_string( instance_name, objectInstanceName );
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      string( "'" ).append( instance_name ).append( "'\n" ) );
      }

      object_service->object_instance_name_reservation_succeeded( objectInstanceName );
   }
}

// 6.3
void FedAmb::objectInstanceNameReservationFailed(
   wstring const &objectInstanceName )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( object_service != nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string instance_name;
         StringUtilities::to_string( instance_name, objectInstanceName );
         ostringstream msg;
         msg << "FAILED '" << instance_name << "'\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
      }

      object_service->object_instance_name_reservation_failed( objectInstanceName );
   }
}

// 6.6
void FedAmb::multipleObjectInstanceNameReservationSucceeded(
   set< wstring > const &objectInstanceNames )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( object_service != nullptr ) {
      for ( auto const &obj_instance_name : objectInstanceNames ) {
         if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            string instance_name_str;
            StringUtilities::to_string( instance_name_str, obj_instance_name );
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                         string( "'" ).append( instance_name_str ).append( "'" ) );
         }

         object_service->object_instance_name_reservation_succeeded( obj_instance_name );
      }
   }
}

void FedAmb::multipleObjectInstanceNameReservationFailed(
   set< wstring > const &objectInstanceNames )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( object_service != nullptr ) {
      for ( auto const &obj_instance_name : objectInstanceNames ) {
         if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            string instance_name_str;
            StringUtilities::to_string( instance_name_str, obj_instance_name );

            ostringstream msg;
            msg << "FAILED '" << instance_name_str << "'\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
         }

         object_service->object_instance_name_reservation_failed( obj_instance_name );
      }
   }
}

#if defined( IEEE_1516_2010 )
void FedAmb::discoverObjectInstance(
   ObjectInstanceHandle objectInstance,
   ObjectClassHandle    objectClass,
   wstring const       &objectInstanceName ) throw( FederateInternalError )
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );
      string name_str;
      StringUtilities::to_string( name_str, objectInstanceName );

      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "DISCOVERED '" )
                                      .append( name_str )
                                      .append( "' Instance-ID:" )
                                      .append( id_str )
                                      .append( "\n" ) );
   }

   if ( object_service == nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );
         string name_str;
         StringUtilities::to_string( name_str, objectInstanceName );
         ostringstream errmsg;
         errmsg << "Unexpected nullptr ObjectServices! Can't do anything with discovered object '"
                << name_str << "' Instance-ID:" << id_str << "\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }
   } else if ( !object_service->discover_object_instance( objectInstance, objectClass, objectInstanceName ) ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );
         string name_str;
         StringUtilities::to_string( name_str, objectInstanceName );
         ostringstream errmsg;
         errmsg << "Object '" << name_str
                << "' with Instance-ID:" << id_str << " is UNKNOWN to me!\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }
   }
}
#endif // IEEE_1516_2010

void FedAmb::discoverObjectInstance(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   ObjectClassHandle const    &objectClass,
   wstring const              &objectInstanceName,
   FederateHandle const       &producingFederate )
#else
   ObjectInstanceHandle objectInstance,
   ObjectClassHandle    objectClass,
   wstring const       &objectInstanceName,
   FederateHandle       producingFederate ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string fed_id;
      StringUtilities::to_string( fed_id, producingFederate );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Producing Federate '" )
                                      .append( fed_id )
                                      .append( "' calling 'discoverObjectInstance' to finish the discovery.\n" ) );
   }

   if ( object_service == nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );
         string name_str;
         StringUtilities::to_string( name_str, objectInstanceName );
         ostringstream errmsg;
         errmsg << "Unexpected nullptr ObjectServices! Can't do anything with discovered object '"
                << name_str << "' Instance-ID:" << id_str << "\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }
   } else if ( !object_service->discover_object_instance( objectInstance, objectClass, objectInstanceName ) ) {
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );
         string name_str;
         StringUtilities::to_string( name_str, objectInstanceName );

         ostringstream errmsg;
         errmsg << "Object '" << name_str << "' with Instance-ID:" << id_str
                << " is UNKNOWN to me!\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      }
   }
}

void FedAmb::reflectAttributeValues(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const     &objectInstance,
   RTI1516_NAMESPACE::AttributeHandleValueMap const  &attributeValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate,
   RTI1516_NAMESPACE::RegionHandleSet const          *optionalSentRegions )
#else
   ObjectInstanceHandle           objectInstance,
   AttributeHandleValueMap const &attributeValues,
   VariableLengthData const      &userSuppliedTag,
   OrderType                      sentOrderType,
   TransportationType             transportationType,
   SupplementalReflectInfo        reflectInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   // Get the TrickHLA object for the given Object Instance Handle.
   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   // If the HLA Object Instance is found in the list of TrickHLA Object
   // Instances then this is to be processed as a federate recognized/defined
   // object instance.  Queue the data and return.
   if ( trickhla_obj != nullptr ) {
      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      string( "'" ).append( trickhla_obj->get_name() ).append( "'\n" ) );
      }

      trickhla_obj->enqueue_data( const_cast< AttributeHandleValueMap & >( attributeValues ) );

#ifdef TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS
      ++trickhla_obj->receive_count;
#endif // TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS

      return;
   }

   // If we get here, then this isn't a federate recognized/defined object
   // instance.  Now we check to see if it is a joined federate MOM object
   // instance.  We use these to process joined federate data.
   if ( ( federate != nullptr ) && federate->is_joined_federate_by_object_handle( objectInstance ) ) {

      if ( save_restore_service->restore_state == THLARestoreProcessEnum::RESTORE_CHECKPOINT
           || save_restore_service->restore_state == THLARestoreProcessEnum::RESTORE_WAITING_COMPLETION ) {
         if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            string id_str;
            StringUtilities::to_string( id_str, objectInstance );
            ostringstream msg;
            msg << "Rebuilding federate handle for Federate ID:" << id_str << "\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
         }
         federate->rebuild_federate_handles( objectInstance, attributeValues );
      } else {
         if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            string id_str;
            StringUtilities::to_string( id_str, objectInstance );
            ostringstream msg;
            msg << "Setting name for Federate ID:" << id_str << "\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
         }
         federate->set_MOM_HLAfederate_instance_attributes( objectInstance, attributeValues );
      }

      return;
   }

   // If we get here, then check to see if this is the MOM federation
   // object instance.
   if ( ( federate != nullptr ) && federate->is_MOM_HLAfederation_instance_handle( objectInstance ) ) {

      // This was an instance-ID for the MOM interface.
      if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );
         ostringstream msg;
         msg << "Setting MOM Federation Attributes for ID:" << id_str << "\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }
      federate->set_MOM_HLAfederation_instance_attributes( objectInstance, attributeValues );

      return;
   }

   // If we get here, we don't know what this is.
   if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {

      string handle_str;
      StringUtilities::to_string( handle_str, objectInstance );

      ostringstream summary;
      summary << "Received update to Unknown Object Instance:"
              << handle_str << "\n";

      for ( auto const &attr_handle_value : attributeValues ) {
         StringUtilities::to_string( handle_str, attr_handle_value.first );
         summary << "   + Attribute-Handle:" << handle_str << "\n";
      }

      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, summary.str() );
   }

   return;
}

#if defined( IEEE_1516_2010 )
void FedAmb::reflectAttributeValues(
   ObjectInstanceHandle           objectInstance,
   AttributeHandleValueMap const &attributeValues,
   VariableLengthData const      &userSuppliedTag,
   OrderType                      sentOrderType,
   TransportationType             transportationType,
   LogicalTime const             &time,
   OrderType                      receivedOrderType,
   SupplementalReflectInfo        reflectInfo ) throw( FederateInternalError )
{
   // Get the TrickHLA object for the given Object Instance Handle.
   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj != nullptr ) {

      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         Int64Time i64time;
         i64time.set( time );

         ostringstream msg;
         msg << "'" << trickhla_obj->get_name() << "' HLA-time:"
             << setprecision( 18 ) << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      trickhla_obj->enqueue_data( const_cast< AttributeHandleValueMap & >( attributeValues ) );

#   ifdef TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS
      ++trickhla_obj->receive_count;
#   endif // TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS
   } else {
      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );

         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      string( "Received update to Unknown Object Instance, ID:" )
                                         .append( id_str )
                                         .append( "\n" ),
                                      MSG_WARNING );
      }
   }
}
#endif // IEEE_1516_2010

void FedAmb::reflectAttributeValues(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const     &objectInstance,
   RTI1516_NAMESPACE::AttributeHandleValueMap const  &attributeValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate,
   RTI1516_NAMESPACE::RegionHandleSet const          *optionalSentRegions,
   RTI1516_NAMESPACE::LogicalTime const              &time,
   RTI1516_NAMESPACE::OrderType                       sentOrderType,
   RTI1516_NAMESPACE::OrderType                       receivedOrderType,
   RTI1516_NAMESPACE::MessageRetractionHandle const  *optionalRetraction )
#else
   RTI1516_NAMESPACE::ObjectInstanceHandle           objectInstance,
   RTI1516_NAMESPACE::AttributeHandleValueMap const &attributeValues,
   RTI1516_NAMESPACE::VariableLengthData const      &userSuppliedTag,
   RTI1516_NAMESPACE::OrderType                      sentOrderType,
   RTI1516_NAMESPACE::TransportationType             transportationType,
   RTI1516_NAMESPACE::LogicalTime const             &time,
   RTI1516_NAMESPACE::OrderType                      receivedOrderType,
   RTI1516_NAMESPACE::MessageRetractionHandle        optionalRetraction,
   RTI1516_NAMESPACE::SupplementalReflectInfo        reflectInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   // Get the TrickHLA object for the given Object Instance Handle.
   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj != nullptr ) {

      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         Int64Time i64time;
         i64time.set( time );

         ostringstream msg;
         msg << "'" << trickhla_obj->get_name() << "' HLA-time:"
             << setprecision( 18 ) << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      trickhla_obj->enqueue_data( const_cast< AttributeHandleValueMap & >( attributeValues ) );

#ifdef TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS
      ++trickhla_obj->receive_count;
#endif // TRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS
   } else {
      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         string id_str;
         StringUtilities::to_string( id_str, objectInstance );

         ostringstream msg;
         msg << "Received update to Unknown Object Instance, ID:" << id_str << "\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
      }
   }
}

void FedAmb::receiveInteraction(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::InteractionClassHandle const   &interactionClass,
   RTI1516_NAMESPACE::ParameterHandleValueMap const  &parameterValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate,
   RTI1516_NAMESPACE::RegionHandleSet const          *optionalSentRegions )
#else
   RTI1516_NAMESPACE::InteractionClassHandle         interactionClass,
   RTI1516_NAMESPACE::ParameterHandleValueMap const &parameterValues,
   RTI1516_NAMESPACE::VariableLengthData const      &userSuppliedTag,
   RTI1516_NAMESPACE::OrderType                      sentOrderType,
   RTI1516_NAMESPACE::TransportationType             transportationType,
   RTI1516_NAMESPACE::SupplementalReceiveInfo        receiveInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( object_service == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr ObjectServices!\n", MSG_WARNING );
   } else {
      Int64Time const dummyTime;

      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
      }

      // Process the interaction.
      interaction_service->receive_interaction( interactionClass,
                                                const_cast< ParameterHandleValueMap & >( parameterValues ),
                                                userSuppliedTag,
                                                dummyTime.get(),
                                                false );
   }
}

#if defined( IEEE_1516_2010 )
void FedAmb::receiveInteraction(
   InteractionClassHandle         interactionClass,
   ParameterHandleValueMap const &parameterValues,
   VariableLengthData const      &userSuppliedTag,
   OrderType                      sentOrderType,
   TransportationType             transportationType,
   LogicalTime const             &time,
   OrderType                      receivedOrderType,
   SupplementalReceiveInfo        receiveInfo ) throw( FederateInternalError )
{
   if ( object_service == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpetected nullptr ObjectServices!\n" );
   } else {
      // Process the interaction.
      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         Int64Time i64time;
         i64time.set( time );

         ostringstream msg;
         msg << " HLA-time:" << setprecision( 18 )
             << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      interaction_service->receive_interaction( interactionClass,
                                                const_cast< ParameterHandleValueMap & >( parameterValues ),
                                                userSuppliedTag,
                                                time,
                                                ( receivedOrderType == RTI1516_NAMESPACE::TIMESTAMP ) );
   }
}
#endif // IEEE_1516_2010

void FedAmb::receiveInteraction(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::InteractionClassHandle const   &interactionClass,
   RTI1516_NAMESPACE::ParameterHandleValueMap const  &parameterValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate,
   RTI1516_NAMESPACE::RegionHandleSet const          *optionalSentRegions,
   RTI1516_NAMESPACE::LogicalTime const              &time,
   RTI1516_NAMESPACE::OrderType                       sentOrderType,
   RTI1516_NAMESPACE::OrderType                       receivedOrderType,
   RTI1516_NAMESPACE::MessageRetractionHandle const  *optionalRetraction )
#else
   InteractionClassHandle         interactionClass,
   ParameterHandleValueMap const &parameterValues,
   VariableLengthData const      &userSuppliedTag,
   OrderType                      sentOrderType,
   TransportationType             transportationType,
   LogicalTime const             &time,
   OrderType                      receivedOrderType,
   MessageRetractionHandle        optionalRetraction,
   SupplementalReceiveInfo        receiveInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( object_service == nullptr ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "Unexpected nullptr ObjectServices!\n", MSG_WARNING );
   } else {
      if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
         Int64Time i64time;
         i64time.set( time );

         ostringstream msg;
         msg << " HLA-time:" << setprecision( 18 )
             << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }

      // Process the interaction.
      interaction_service->receive_interaction( interactionClass,
                                                const_cast< ParameterHandleValueMap & >( parameterValues ),
                                                userSuppliedTag,
                                                time,
                                                ( receivedOrderType == RTI1516_NAMESPACE::TIMESTAMP ) );
   }
}

#if defined( IEEE_1516_2025 )
void FedAmb::receiveDirectedInteraction(
   RTI1516_NAMESPACE::InteractionClassHandle const   &interactionClass,
   RTI1516_NAMESPACE::ObjectInstanceHandle const     &objectInstance,
   RTI1516_NAMESPACE::ParameterHandleValueMap const  &parameterValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::receiveDirectedInteraction(
   RTI1516_NAMESPACE::InteractionClassHandle const   &interactionClass,
   RTI1516_NAMESPACE::ObjectInstanceHandle const     &objectInstance,
   RTI1516_NAMESPACE::ParameterHandleValueMap const  &parameterValues,
   RTI1516_NAMESPACE::VariableLengthData const       &userSuppliedTag,
   RTI1516_NAMESPACE::TransportationTypeHandle const &transportationType,
   RTI1516_NAMESPACE::FederateHandle const           &producingFederate,
   RTI1516_NAMESPACE::LogicalTime const              &time,
   RTI1516_NAMESPACE::OrderType                       sentOrderType,
   RTI1516_NAMESPACE::OrderType                       receivedOrderType,
   RTI1516_NAMESPACE::MessageRetractionHandle const  *optionalRetraction )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}
#endif // IEEE_1516_2025

void FedAmb::removeObjectInstance(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const &objectInstance,
   RTI1516_NAMESPACE::VariableLengthData const   &userSuppliedTag,
   RTI1516_NAMESPACE::FederateHandle const       &producingFederate )
#else
   ObjectInstanceHandle      objectInstance,
   VariableLengthData const &userSuppliedTag,
   OrderType                 sentOrderType,
   SupplementalRemoveInfo    removeInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );

      if ( userSuppliedTag.size() > 0 ) {
         string tag;
         StringUtilities::to_printable_string( tag, userSuppliedTag );
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      string( "User-supplied-tag:'" )
                                         .append( tag )
                                         .append( "' Instance-ID:" )
                                         .append( id_str )
                                         .append( "\n" ) );
      } else {
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                      string( "Instance-ID:" ).append( id_str ).append( "\n" ) );
      }
   }

   // Remove the instance ID for a federate, which this function will test for.
   federate->remove_joined_federate( objectInstance );

   // Mark this object as deleted from the RTI.
   object_service->mark_object_as_deleted_from_federation( objectInstance );
}

#if defined( IEEE_1516_2010 )
void FedAmb::removeObjectInstance(
   ObjectInstanceHandle      objectInstance,
   VariableLengthData const &userSuppliedTag,
   OrderType                 sentOrderType,
   LogicalTime const        &time,
   OrderType                 receivedOrderType,
   SupplementalRemoveInfo    removeInfo ) throw( FederateInternalError )
{
   // Remove the instance ID for a federate, which this function will test for.
   federate->remove_joined_federate( objectInstance );

   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );
      Int64Time i64time;
      i64time.set( time );

      if ( userSuppliedTag.size() > 0 ) {
         string tag;
         StringUtilities::to_printable_string( tag, userSuppliedTag );
         ostringstream msg;
         msg << "User-supplied-tag:'" << tag << "' Instance-ID:" << id_str << " HLA-time:"
             << setprecision( 18 ) << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      } else {
         ostringstream msg;
         msg << "Instance-ID:" << id_str << " HLA-time:" << setprecision( 18 )
             << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }
   }

   // Mark this object as deleted from the RTI.
   object_service->mark_object_as_deleted_from_federation( objectInstance );
}
#endif // IEEE_1516_2010

void FedAmb::removeObjectInstance(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const    &objectInstance,
   RTI1516_NAMESPACE::VariableLengthData const      &userSuppliedTag,
   RTI1516_NAMESPACE::FederateHandle const          &producingFederate,
   RTI1516_NAMESPACE::LogicalTime const             &time,
   RTI1516_NAMESPACE::OrderType                      sentOrderType,
   RTI1516_NAMESPACE::OrderType                      receivedOrderType,
   RTI1516_NAMESPACE::MessageRetractionHandle const *optionalRetraction )
#else
   ObjectInstanceHandle      objectInstance,
   VariableLengthData const &userSuppliedTag,
   OrderType                 sentOrderType,
   LogicalTime const        &time,
   OrderType                 receivedOrderType,
   MessageRetractionHandle   optionalRetraction,
   SupplementalRemoveInfo    removeInfo ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   // Remove the instance ID for a federate, which this function will test for.
   federate->remove_joined_federate( objectInstance );

   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );

      Int64Time i64time;
      i64time.set( time );

      if ( userSuppliedTag.size() > 0 ) {
         string tag;
         StringUtilities::to_printable_string( tag, userSuppliedTag );
         ostringstream msg;
         msg << "User-supplied-tag:'" << tag << "' Instance-ID:" << id_str << " HLA-time:"
             << setprecision( 18 ) << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      } else {
         ostringstream msg;
         msg << "Instance-ID:" << id_str << " HLA-time:" << setprecision( 18 )
             << i64time.get_time_in_seconds() << " seconds.\n";
         DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
      }
   }

   // Mark this object as deleted from the RTI.
   object_service->mark_object_as_deleted_from_federation( objectInstance );
}

void FedAmb::attributesInScope(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::attributesOutOfScope(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::provideAttributeValueUpdate(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes,
   VariableLengthData const &userSuppliedTag ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( object_service != nullptr ) {
      object_service->provide_attribute_update( objectInstance,
                                                const_cast< AttributeHandleSet & >( attributes ) );
   }
}

void FedAmb::turnUpdatesOnForObjectInstance(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const &objectInstance,
   RTI1516_NAMESPACE::AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::turnUpdatesOnForObjectInstance(
#if defined( IEEE_1516_2025 )
   RTI1516_NAMESPACE::ObjectInstanceHandle const &objectInstance,
   RTI1516_NAMESPACE::AttributeHandleSet const   &attributes,
   std::wstring const                            &updateRateDesignator )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes,
   wstring const            &updateRateDesignator ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::turnUpdatesOffForObjectInstance(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &attributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::confirmAttributeTransportationTypeChange(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const     &objectInstance,
   AttributeHandleSet const       &attributes,
   TransportationTypeHandle const &transportationType )
#else
   ObjectInstanceHandle objectInstance,
   AttributeHandleSet   attributes,
   TransportationType   transportationType ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::reportAttributeTransportationType(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const     &objectInstance,
   AttributeHandle const          &attribute,
   TransportationTypeHandle const &transportationType )
#else
   ObjectInstanceHandle objectInstance,
   AttributeHandle      attribute,
   TransportationType   transportationType ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::confirmInteractionTransportationTypeChange(
#if defined( IEEE_1516_2025 )
   InteractionClassHandle const   &interactionClass,
   TransportationTypeHandle const &transportationType )
#else
   InteractionClassHandle interactionClass,
   TransportationType     transportationType ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::reportInteractionTransportationType(
#if defined( IEEE_1516_2025 )
   FederateHandle const           &federateHandle,
   InteractionClassHandle const   &interactionClass,
   TransportationTypeHandle const &transportationType )
#else
   FederateHandle         federateHandle,
   InteractionClassHandle interactionClass,
   TransportationType     transportationType ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

///////////////////////////////////
// Ownership Management Services //
///////////////////////////////////

void FedAmb::requestAttributeOwnershipAssumption(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &offeredAttributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &offeredAttributes,
   VariableLengthData const &userSuppliedTag ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string tag;
      StringUtilities::to_printable_string( tag, userSuppliedTag );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Push request received, User-supplied-tag:'" )
                                      .append( tag )
                                      .append( "'\n" ) );
   }

   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj != nullptr ) {

      bool any_attribute_not_recognized = false;
      bool any_attribute_already_owned  = false;
      bool any_attribute_not_published  = false;

      // To make the state of the attribute push_requested flag thread safe lock
      // the mutex now. This allows us to handle multiple simultaneous requests
      // to push attributes to our federate.
      {
         // When auto_unlock_mutex goes out of scope it automatically unlocks the
         // mutex even if there is an exception.
         MutexProtection const auto_unlock_mutex( &trickhla_obj->push_mutex );

         for ( auto const &attr_handle : offeredAttributes ) {

            // Get the attribute object for the given attribute handle.
            Attribute *trick_hla_attr = trickhla_obj->get_attribute( attr_handle );

            // We can accept ownership of the attribute if our object contains it
            // as an attribute, is remotely owned, and we are setup to publish it.
            if ( ( trick_hla_attr != nullptr )
                 && trick_hla_attr->is_remotely_owned()
                 && trick_hla_attr->is_publish() ) {

               trick_hla_attr->set_push_requested( true );

               if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
                  DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                               string( "\n   Attribute '" )
                                                  .append( trickhla_obj->get_FOM_name() )
                                                  .append( "'->'" )
                                                  .append( trick_hla_attr->get_FOM_name() )
                                                  .append( "' of object '" )
                                                  .append( trickhla_obj->get_name() )
                                                  .append( "'\n" ) );
               }
            } else if ( trick_hla_attr == nullptr ) {

               // Handle the case where the attribute is not recognized.
               any_attribute_not_recognized = true;

               if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
                  ostringstream msg;
                  msg << "Attribute Not Recognized for Object '" << trickhla_obj->get_name()
                      << "' with FOM name '" << trickhla_obj->get_FOM_name() << "'\n";
                  DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
               }
            } else if ( trick_hla_attr->is_locally_owned() ) {

               // Handle the case where the attribute is already owned.
               any_attribute_already_owned = true;

               if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
                  ostringstream msg;
                  msg << "Attribute Already Owned for Object '" << trickhla_obj->get_name()
                      << "' with attribute '" << trickhla_obj->get_FOM_name()
                      << "'->'" << trick_hla_attr->get_FOM_name() << "'\n";
                  DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
               }
            } else if ( !trick_hla_attr->is_publish() ) {

               // Handle the case where the attribute is not published.
               any_attribute_not_published = true;

               if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
                  ostringstream msg;
                  msg << "Attribute Not Published for Object '" << trickhla_obj->get_name()
                      << "' with attribute '" << trickhla_obj->get_FOM_name()
                      << "'->'" << trick_hla_attr->get_FOM_name() << "'\n";
                  DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
               }
            }
         }

         // Unlock the mutex when auto_unlock_mutex goes out of scope.
      }

      // Start the thread to service the grant of the push request.
      trickhla_obj->grant_push_request_pthread();

      // Now throw an exceptions for any detected error conditions.
      if ( any_attribute_not_recognized ) {
         throw FederateInternalError( L"FedAmb::requestAttributeOwnershipAssumption() \
Unknown Attribute for Object." );
      }
      if ( any_attribute_already_owned ) {
         throw FederateInternalError( L"FedAmb::requestAttributeOwnershipAssumption() \
Attribute for Object already owned." );
      }
      if ( any_attribute_not_published ) {
         throw FederateInternalError( L"FedAmb::requestAttributeOwnershipAssumption() \
Attribute for Object is not published." );
      }

   } else {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );
      string tag;
      StringUtilities::to_printable_string( tag, userSuppliedTag );
      ostringstream msg;
      msg << "Unknown object instance (ID:" << id_str
          << "), Push request rejected, User-supplied-tag:'" << tag << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );

      throw FederateInternalError( L"FedAmb::requestAttributeOwnershipAssumption() Unknown object instance" );
   }
}

void FedAmb::requestDivestitureConfirmation(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &releasedAttributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &releasedAttributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj == nullptr ) {
      string id_str;
      StringUtilities::to_string( id_str, objectInstance );
      ostringstream msg;
      msg << "Unknown object instance (ID:" << id_str << "), push request rejected.\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );

      throw FederateInternalError( L"FedAmb::requestDivestitureConfirmation() Unknown object instance." );
   }

   bool any_devist_requested         = false;
   bool any_attribute_not_recognized = false;
   bool any_attribute_not_owned      = false;

   // Mark which attributes we need mark for divestiture of ownership.
   for ( auto const &attr_handle : releasedAttributes ) {

      // Get the attribute object for the given attribute handle.
      Attribute *trick_hla_attr = trickhla_obj->get_attribute( attr_handle );

      // We want to divest ownership of the attribute if our object
      // contains it and it is locally owned.
      if ( ( trick_hla_attr != nullptr ) && trick_hla_attr->is_locally_owned() ) {

         // Divest ownership of this attribute.
         trick_hla_attr->set_divest_requested( true );

         any_devist_requested = true;

         if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            ostringstream msg;
            msg << "\n   Attribute '" << trickhla_obj->get_FOM_name()
                << "'->'" << trick_hla_attr->get_FOM_name()
                << "' for object '" << trickhla_obj->get_name() << "'\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
         }
      } else if ( trick_hla_attr == nullptr ) {

         // Handle the case where the attribute is not recognized.
         any_attribute_not_recognized = true;

         if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            ostringstream msg;
            msg << "Attribute Not Recognized for Object '" << trickhla_obj->get_name()
                << "' with FOM name '" << trickhla_obj->get_FOM_name() << "'\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
         }
      } else if ( trick_hla_attr->is_remotely_owned() ) {

         // Handle the case where the attribute is not owned.
         any_attribute_not_owned = true;

         if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
            ostringstream msg;
            msg << "Attribute Not Owned for Object '" << trickhla_obj->get_name()
                << "' with attribute '" << trickhla_obj->get_FOM_name()
                << "'->'" << trick_hla_attr->get_FOM_name() << "'\n";
            DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
         }
      }
   }

   // Mark the divest request for the object last, since the trick thread is
   // keying off this value and we don't want a race condition for the
   // state of the attribute flags.
   if ( any_devist_requested ) {
      // Also indicate a divest request at the object level.
      trickhla_obj->set_divest_requested( true );
   }

   // Now throw an exceptions for any detected error conditions.
   if ( any_attribute_not_recognized ) {
      throw FederateInternalError( L"FedAmb::requestDivestitureConfirmation() \
Unknown Attribute for Object." );
   }
   if ( any_attribute_not_owned ) {
      throw FederateInternalError( L"FedAmb::requestDivestitureConfirmation() \
Attribute for Object Not Owned." );
   }
}

void FedAmb::attributeOwnershipAcquisitionNotification(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &securedAttributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &securedAttributes,
   VariableLengthData const &userSuppliedTag ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, "\n" );
   }

   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj != nullptr ) {

      bool any_attribute_acquired       = false;
      bool any_attribute_not_recognized = false;
      bool any_attribute_already_owned  = false;
      bool any_attribute_not_published  = false;

      // Mark which attributes we now locally own.
      for ( auto const &attr_handle : securedAttributes ) {

         // Get the attribute for the given attribute handle.
         Attribute *trick_hla_attr = trickhla_obj->get_attribute( attr_handle );

         // Mark the attribute as locally owned if the object has it as an
         // attribute and is remotely owned, and we are setup to publish it.
         if ( ( trick_hla_attr != nullptr )
              && trick_hla_attr->is_remotely_owned()
              && trick_hla_attr->is_publish() ) {

            trick_hla_attr->mark_locally_owned();
            any_attribute_acquired = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream msg;
               msg << "\n   ACQUIRED ownership of attribute '" << trickhla_obj->get_FOM_name()
                   << "'->'" << trick_hla_attr->get_FOM_name()
                   << "' of object '" << trickhla_obj->get_name() << "'\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
            }
         } else if ( trick_hla_attr == nullptr ) {

            // Handle the case where the attribute is not recognized.
            any_attribute_not_recognized = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream msg;
               msg << "Attribute Not Recognized for Object '" << trickhla_obj->get_name()
                   << "' with FOM name '" << trickhla_obj->get_FOM_name() << "'\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
            }
         } else if ( trick_hla_attr->is_locally_owned() ) {

            // Handle the case where the attribute is already owned.
            any_attribute_already_owned = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream msg;
               msg << "Attribute Already Owned for Object '" << trickhla_obj->get_name()
                   << "' with attribute '" << trickhla_obj->get_FOM_name()
                   << "'->'" << trick_hla_attr->get_FOM_name() << "'\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
            }
         } else if ( !trick_hla_attr->is_publish() ) {

            // Handle the case where the attribute is not published.
            any_attribute_not_published = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream msg;
               msg << "Attribute Not Published for Object '" << trickhla_obj->get_name()
                   << "' with attribute '" << trickhla_obj->get_FOM_name()
                   << "'->'" << trick_hla_attr->get_FOM_name() << "'\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str(), MSG_WARNING );
            }
         }
      }

      // If we are doing blocking I/O we need to let the object know that it
      // now owns at least one attribute.
      if ( any_attribute_acquired ) {
         trickhla_obj->set_attribute_ownership_acquired();
      }

      // Now throw an exceptions for any detected error conditions.
      if ( any_attribute_not_recognized ) {
         throw FederateInternalError( L"FedAmb::attributeOwnershipAcquisitionNotification() \
Unknown Attribute for Object." );
      }
      if ( any_attribute_already_owned ) {
         throw FederateInternalError( L"FedAmb::attributeOwnershipAcquisitionNotification() \
Attribute for Object already owned." );
      }
      if ( any_attribute_not_published ) {
         throw FederateInternalError( L"FedAmb::attributeOwnershipAcquisitionNotification() \
Attribute for Object is not published." );
      }

   } else {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   "Ownership acquisition rejected (object not found)\n", MSG_WARNING );

      throw FederateInternalError( L"FedAmb::attributeOwnershipAcquisitionNotification() Unknown object instance" );
   }
}

void FedAmb::attributeOwnershipUnavailable(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &releasedAttributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::requestAttributeOwnershipRelease(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &candidateAttributes,
   VariableLengthData const   &userSuppliedTag )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &candidateAttributes,
   VariableLengthData const &userSuppliedTag ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   if ( DebugHandler::show( DEBUG_LEVEL_8_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      string tag;
      StringUtilities::to_printable_string( tag, userSuppliedTag );
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Pull request received, User-supplied-tag:'" )
                                      .append( tag )
                                      .append( "'\n" ) );
   }
   Object *trickhla_obj = ( object_service != nullptr )
                             ? object_service->get_trickhla_object( objectInstance )
                             : nullptr;

   if ( trickhla_obj != nullptr ) {

      bool any_pull_requested           = false;
      bool any_attribute_not_recognized = false;
      bool any_attribute_not_owned      = false;

      // Mark which attributes we now locally own.
      for ( auto const &attr_handle : candidateAttributes ) {

         // Get the attribute for the given attribute handle.
         Attribute *trick_hla_attr = trickhla_obj->get_attribute( attr_handle );

         // Set the attribute for a pull request if the object contains the
         // specified attribute and is locally owned.
         if ( ( trick_hla_attr != nullptr ) && trick_hla_attr->is_locally_owned() ) {

            // Mark the attribute for the pull request.
            trick_hla_attr->set_pull_requested( true );

            any_pull_requested = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream msg;
               msg << "\n   Attribute '" << trickhla_obj->get_FOM_name()
                   << "'->''" << trick_hla_attr->get_FOM_name()
                   << "' of object '" << trickhla_obj->get_name() << "'\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
            }
         } else if ( trick_hla_attr == nullptr ) {

            // Handle the case where the attribute is not recognized.
            any_attribute_not_recognized = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream errmsg;
               errmsg << "Attribute Not Recognized for Object '" << trickhla_obj->get_name()
                      << "' with FOM name '" << trickhla_obj->get_FOM_name() << "'!\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
            }
         } else if ( trick_hla_attr->is_remotely_owned() ) {

            // Handle the case where the attribute is not owned.
            any_attribute_not_owned = true;

            if ( DebugHandler::show( DEBUG_LEVEL_3_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
               ostringstream errmsg;
               errmsg << "Attribute Not Owned for Object '" << trickhla_obj->get_name()
                      << "' with attribute '" << trickhla_obj->get_FOM_name()
                      << "'->'" << trick_hla_attr->get_FOM_name() << "'!\n";
               DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
            }
         }
      }

      // Mark the pull request for the object last since the trick thread is
      // keying off this value and we don't want a race condition for the
      // state of the attribute flags.
      if ( any_pull_requested ) {
         trickhla_obj->set_pull_requested( true );
      }

      // Now throw an exceptions for any detected error conditions.
      if ( any_attribute_not_recognized ) {
         throw FederateInternalError( L"FedAmb::requestAttributeOwnershipRelease() \
Unknown Attribute for Object." );
      }
      if ( any_attribute_not_owned ) {
         throw FederateInternalError( L"FedAmb::requestAttributeOwnershipRelease() \
Attribute for Object Not Owned." );
      }

   } else {
      string tag;
      StringUtilities::to_printable_string( tag, userSuppliedTag );
      ostringstream errmsg;
      errmsg << "Pull rejected (not found), User-supplide-tag:'" << tag << "'\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
      throw FederateInternalError( L"FedAmb::requestAttributeOwnershipRelease() Unknown object instance." );
   }
}

void FedAmb::confirmAttributeOwnershipAcquisitionCancellation(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle      objectInstance,
   AttributeHandleSet const &releasedAttributes ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::informAttributeOwnership(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes,
   FederateHandle const       &owner )
#else
   ObjectInstanceHandle objectInstance,
   AttributeHandle      attribute,
   FederateHandle       owner ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::attributeIsNotOwned(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle objectInstance,
   AttributeHandle      attribute ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

void FedAmb::attributeIsOwnedByRTI(
#if defined( IEEE_1516_2025 )
   ObjectInstanceHandle const &objectInstance,
   AttributeHandleSet const   &attributes )
#else
   ObjectInstanceHandle objectInstance,
   AttributeHandle      attribute ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

//////////////////////////////
// Time Management Services //
//////////////////////////////

void FedAmb::timeRegulationEnabled(
   LogicalTime const &time )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__,
                                   string( "Federate '" )
                                      .append( federate->get_federate_name() )
                                      .append( "'\n" ) );
   }
   federate->time_management_service.set_time_regulation_enabled( time );
}

void FedAmb::timeConstrainedEnabled(
   LogicalTime const &time )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   if ( DebugHandler::show( DEBUG_LEVEL_2_TRACE, DEBUG_SOURCE_FED_AMB ) ) {
      ostringstream msg;
      msg << "Federate '" << federate->get_federate_name()
          << "' time granted to " << setprecision( 18 )
          << federate->time_management_service.get_granted_time().get_time_in_seconds()
          << " seconds.\n";
      DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, msg.str() );
   }
   federate->time_management_service.set_time_constrained_enabled( time );
}

#if defined( IEEE_1516_2025 )
void FedAmb::flushQueueGrant(
   LogicalTime const &time,
   LogicalTime const &optimisticTime )
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}
#endif // IEEE_1516_2025

void FedAmb::timeAdvanceGrant(
   LogicalTime const &time )
#if defined( IEEE_1516_2010 )
   throw( FederateInternalError )
#endif // IEEE_1516_2010
{
   federate->time_management_service.set_time_advance_granted( time );
}

void FedAmb::requestRetraction(
#if defined( IEEE_1516_2025 )
   MessageRetractionHandle const &retraction )
#else
   MessageRetractionHandle retraction ) throw( FederateInternalError )
#endif // IEEE_1516_2025
{
   ostringstream errmsg;
   errmsg << "This federate '" << federate->get_federate_name()
          << "' does not support this function!\n";
   DebugHandler::print_message( __PRETTY_FUNCTION__, __LINE__, errmsg.str(), MSG_WARNING );
}

// Pop off the stack the GCC arguments specific to this file.
#pragma GCC diagnostic pop
