/*!
@file SpaceFOM/DynamicalEntityLagCompInteg.cpp
@ingroup SpaceFOM
@brief This class provides the implementation for a TrickHLA SpaceFOM
physical entity latency/lag compensation class that uses integration to
compensate the state.

@copyright Copyright 2023 United States Government as represented by the
Administrator of the National Aeronautics and Space Administration.
No copyright is claimed in the United States under Title 17, U.S. Code.
All Other Rights Reserved.

\par<b>Responsible Organization</b>
Simulation and Graphics Branch, Mail Code ER7\n
Software, Robotics & Simulation Division\n
NASA, Johnson Space Center\n
2101 NASA Parkway, Houston, TX  77058

@tldh
@trick_link_dependency{../TrickHLA/Attribute.cpp}
@trick_link_dependency{../TrickHLA/DebugHandler.cpp}
@trick_link_dependency{../TrickHLA/LagCompensationInteg.cpp}
@trick_link_dependency{DynamicalEntityLagCompInteg.cpp}


@revs_title
@revs_begin
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, November 2023, --, Initial version.}
@revs_end

*/

// System includes.
#include <sstream>
#include <string>

// SpaceFOM includes.
#include "SpaceFOM/DynamicalEntityLagCompBase.hh"
#include "SpaceFOM/DynamicalEntityLagCompInteg.hh"

namespace SpaceFOM
{
class DynamicalEntityBase;
}

// TrickHLA includes.
#include "TrickHLA/DebugHandler.hh"
#include "TrickHLA/LagCompensationInteg.hh"

using namespace std;
using namespace TrickHLA;
using namespace SpaceFOM;

/*!
 * @job_class{initialization}
 */
DynamicalEntityLagCompInteg::DynamicalEntityLagCompInteg( // RETURN: -- None.
   DynamicalEntityBase &entity_ref )
   : DynamicalEntityLagCompBase( entity_ref ),
     TrickHLA::LagCompensationInteg()
{
   return;
}

/*!
 * @job_class{shutdown}
 */
DynamicalEntityLagCompInteg::~DynamicalEntityLagCompInteg() // RETURN: -- None.
{
   return;
}

/*!
 * @job_class{initialization}
 */
void DynamicalEntityLagCompInteg::initialize()
{
   if ( this->integ_dt < this->integ_tol ) {
      ostringstream errmsg;
      errmsg << "Tolerance must be less that the dt!: dt = "
             << this->integ_dt << "; tolerance = " << this->integ_tol << "\n";
      DebugHandler::terminate( __PRETTY_FUNCTION__, __LINE__, errmsg.str() );
   }

   // Call the base class initialize routine.
   DynamicalEntityLagCompBase::initialize();

   // Return to calling routine.
   return;
}
