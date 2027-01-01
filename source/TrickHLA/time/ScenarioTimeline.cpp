/*!
@file TrickHLA/time/ScenarioTimeline.cpp
@ingroup TrickHLA
@brief This class represents the scenario timeline.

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
@trick_link_dependency{Int64BaseTime.cpp}
@trick_link_dependency{Int64Time.cpp}
@trick_link_dependency{ScenarioTimeline.cpp}
@trick_link_dependency{SimTimeline.cpp}
@trick_link_dependency{Timeline.cpp}
@trick_link_dependency{../util/StringUtilities.cpp}

@revs_title
@revs_begin
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, January 2019, --, Initial implementation.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@revs_end

*/

// System includes.
#include <cstdint>
#include <string>

// TrickHLA includes.
#include "TrickHLA/time/Int64BaseTime.hh"
#include "TrickHLA/time/Int64Time.hh"
#include "TrickHLA/time/ScenarioTimeline.hh"
#include "TrickHLA/time/SimTimeline.hh"
#include "TrickHLA/time/Timeline.hh"
#include "TrickHLA/utils/StringUtilities.hh"

using namespace std;
using namespace TrickHLA;

/*!
 * @job_class{initialization}
 */
ScenarioTimeline::ScenarioTimeline(
   SimTimeline &sim_timeline,
   double const tt0,
   double const st0 )
   : Timeline( tt0 ),
     sim_timeline( sim_timeline ),
     sim_offset( st0 ),
     hlt_offset( (int64_t)0 )
{
   return;
}

/*!
 * @job_class{shutdown}
 */
ScenarioTimeline::~ScenarioTimeline()
{
   return;
}

/*! @brief Compute a simulation time from a given scenario time.
 *  @return Simulation time in seconds.
 *  @param scenario_time Desired scenario time in seconds. */
double ScenarioTimeline::compute_simulation_time(
   double const scenario_time )
{
   return ( scenario_time - ( epoch + sim_offset ) );
}

double ScenarioTimeline::time_from_simulation_time(
   double const sim_time )
{
   return ( sim_time + epoch + sim_offset );
}

Int64Time const ScenarioTimeline::compute_HLT(
   double const scenario_time )
{
   Int64Time const elapsed_time( scenario_time - epoch );
   return ( elapsed_time - hlt_offset );
}

double ScenarioTimeline::time_from_HLT(
   Int64Time const &hlt )
{
   return ( hlt.get_time_in_seconds() + epoch + hlt_offset.get_time_in_seconds() );
}

/*!
 * @details Get the current scenario time.
 */
double ScenarioTimeline::get_time() const
{
   return ( sim_timeline.get_time() + epoch + sim_offset );
}

/*!
 * @details Get the minimum time resolution, which is the smallest time
 * representation for this timeline.
 */
double ScenarioTimeline::get_min_resolution() const
{
   return ( 1.0 / (double)Int64BaseTime::get_base_time_multiplier() );
}

/*!
 * @brief Returns a string representing the time.
 * @return String representing the time.
 */
std::string ScenarioTimeline::to_string() const
{
   return ( std::string( "ScenarioTimeline<" )
               .append( StringUtilities::format_time( get_time() ) )
               .append( ">" ) );
}
