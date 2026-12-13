/*!
@file TrickHLA/Conditional.cpp
@ingroup TrickHLA
@brief This class provides a user API for the handling of a Conditional
attribute.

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
@trick_link_dependency{Conditional.cpp}
@trick_link_dependency{Attribute.cpp}
@trick_link_dependency{ObjectCallbackBase.cpp}

@revs_title
@revs_begin
@rev_entry{Tony Varesic, L3, DSES, Oct 2009, --, Initial version.}
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, March 2019, --, Version 3 rewrite.}
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, November 2023, --, Added initialize_callback().}
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, September 2025, --, Extends ObjectCallbackBase.}
@revs_end

*/

// System includes.
#include <string>

// TrickHLA includes.
#include "TrickHLA/Conditional.hh"
#include "TrickHLA/ObjectCallbackBase.hh"

namespace TrickHLA
{
class Attribute;
}

using namespace std;
using namespace TrickHLA;

/*!
 * @job_class{initialization}
 */
Conditional::Conditional() // RETURN: -- None.
   : TrickHLA::ObjectCallbackBase()
{
   return;
}

/*!
 * @job_class{initialization}
 */
Conditional::Conditional(
   string name )                          // cppcheck-suppress [passedByValue]
   : TrickHLA::ObjectCallbackBase( name ) // NOLINT(performance-unnecessary-value-param)
{
   return;
}

/*!
 * @job_class{shutdown}
 */
Conditional::~Conditional() // RETURN: -- None.
{
   return;
}

/*!
 * @job_class{scheduled}
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
bool Conditional::should_send( // RETURN: -- True to send the attribute by default.
   Attribute *attr )           // IN: ** Attribute data to send
{
   return true;
}
#pragma GCC diagnostic pop
