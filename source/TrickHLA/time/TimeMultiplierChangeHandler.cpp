/*!
@file TrickHLA/time/TimeMultiplierChangeHandler.cpp
@ingroup TrickHLA
@brief This class is called from the TimeManagementServices class when the
time multiplier has changed.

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
@trick_link_dependency{TimeMultiplierChangeHandler.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, December 2026, --, Initial version.}
@revs_end
*/

// System includes.
#include <climits>
#include <cstdint>
#include <cstdlib>

// TrickHLA includes.
#include "TrickHLA/time/TimeMultiplierChangeHandler.hh"

using namespace TrickHLA;

/*!
 * @job_class{initialization}
 */
TimeMultiplierChangeHandler::TimeMultiplierChangeHandler()
{
   return;
}

/*!
 * @job_class{shutdown}
 */
TimeMultiplierChangeHandler::~TimeMultiplierChangeHandler()
{
   return;
}

/*!
 * @brief Calculate the base time given the new time multiplier.
 * @param base_time The base time for the given time multiplier.
 * @param time_multiplier The time multiplier used for the given time.
 * @param new_time_multiplier New time multiplier value.
 * @return The updated base time for the given time multiplier.
 */
int64_t TimeMultiplierChangeHandler::calculate_base_time(
   int64_t const base_time,
   int64_t const time_multiplier,
   int64_t const new_time_multiplier )
{
   int64_t updated_base_time;
   if ( new_time_multiplier == time_multiplier ) {
      updated_base_time = base_time;

   } else if ( std::abs( base_time ) <= ( LLONG_MAX / new_time_multiplier ) ) {
      // No overflow so do the conversion.
      updated_base_time = ( base_time * new_time_multiplier ) / time_multiplier;

   } else if ( ( new_time_multiplier > time_multiplier )
               && ( ( new_time_multiplier % time_multiplier ) == 0 ) ) {
      // Time multipler is an integer multiple of the previous multiplier
      // so we can multiply by the ratio to avoid overflow.
      updated_base_time = base_time * ( new_time_multiplier / time_multiplier );

   } else if ( ( new_time_multiplier < time_multiplier )
               && ( ( time_multiplier % new_time_multiplier ) == 0 ) ) {
      // Previous time multipler is an integer multiple of the current
      // multipler so we can divide by the ratio to avoid overflow.
      updated_base_time = base_time / ( time_multiplier / new_time_multiplier );

   } else {
      // Would have overflowed the 64-bit integer. Calculate the multipler
      // ratio as a floating-point number instead to scale the time, which
      // is not exact.
      updated_base_time = base_time * ( (double)new_time_multiplier / (double)time_multiplier );
   }

   /*
   std::cout << "***** TEMP TimeMultiplierChangeHandler::calculate_base_time()"
             << " updated_base_time:" << updated_base_time
             << ", base_time:" << base_time
             << ", time_multiplier:" << time_multiplier
             << ", new_time_multiplier:" << new_time_multiplier << std::endl;
   */

   return updated_base_time;
}
