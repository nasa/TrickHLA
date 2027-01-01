/*!
@file TrickHLA/time/Timeline.cpp
@ingroup TrickHLA
@brief This class is the abstract base class for representing timelines.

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
@trick_link_dependency{Timeline.cpp}
@trick_link_dependency{Timeline.cpp}
@trick_link_dependency{../utils/StringUtilities.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA ER7, TrickHLA, April 2016, --, Initial version.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@revs_end
*/

// String includes.
#include <string>

// TrickHLA includes.
#include "TrickHLA/time/Timeline.hh"
#include "TrickHLA/utils/StringUtilities.hh"

using namespace std;
using namespace TrickHLA;

/*!
 * @job_class{initialization}
 */
Timeline::Timeline(
   double const t0 )
   : epoch( t0 )
{
   return;
}

/*!
 * @job_class{shutdown}
 */
Timeline::~Timeline()
{
   return;
}

/*!
 * @brief Returns a string representing the time.
 * @return String representing the time.
 */
string Timeline::to_string() const
{
   return ( std::string( "Timeline<" )
               .append( StringUtilities::format_time( get_time() ) )
               .append( ">" ) );
}
