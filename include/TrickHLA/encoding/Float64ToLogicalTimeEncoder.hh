/*!
@file TrickHLA/encoding/Float64ToLogicalTimeEncoder.hh
@ingroup TrickHLA
@brief This class represents the Float64 logical time encoder implementation.

@copyright Copyright 2025 United States Government as represented by the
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
@trick_link_dependency{../../../source/TrickHLA/encoding/Float64ToLogicalTimeEncoder.cpp}
@trick_link_dependency{../../../source/TrickHLA/encoding/EncoderBase.cpp}
@trick_link_dependency{../../../source/TrickHLA/encoding/VariableArrayEncoderBase.cpp}
@trick_link_dependency{../../../source/TrickHLA/encoding/BasicDataVariableArrayEncoders.cpp}
@trick_link_dependency{../../../source/TrickHLA/Types.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, June 2025, --, Initial implementation.}
@revs_end

*/

#ifndef TRICKHLA_FLOAT64_TO_LOGICAL_TIME_ENCODER_HH
#define TRICKHLA_FLOAT64_TO_LOGICAL_TIME_ENCODER_HH

// Trick includes.
#include "trick/attributes.h"

// TrickHLA includes.
#include "TrickHLA/HLAStandardSupport.hh"
#include "TrickHLA/encoding/VariableArrayEncoderBase.hh"

// C++11 deprecated dynamic exception specifications for a function so we need
// to silence the warnings coming from the IEEE 1516 declared functions.
// This should work for both GCC and Clang.
#if defined( IEEE_1516_2010 )
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wdeprecated"
#endif

// HLA include files.
#include "RTI/RTI1516.h"
#include "RTI/VariableLengthData.h"
#include "RTI/encoding/BasicDataElements.h"
#include "RTI/encoding/DataElement.h"

#if defined( IEEE_1516_2010 )
#   pragma GCC diagnostic pop
#endif

namespace TrickHLA
{

class Float64ToLogicalTimeEncoder : public VariableArrayEncoderBase
{
   /* Let the Trick input processor access protected and private data. */
   /* InputProcessor is really just a marker class (does not really    */
   /* exists - at least yet). This friend statement just tells Trick   */
   /* to go ahead and process the protected and private data as well   */
   /* as the usual public data.                                        */
   friend class InputProcessor;
   /* IMPORTANT Note: you must have the following line too.            */
   /* Syntax: friend void init_attr<namespace>__<class name>();        */
   friend void init_attrTrickHLA__Float64ToLogicalTimeEncoder();

  public:
   /*! @brief Default constructor. */
   Float64ToLogicalTimeEncoder( void              *addr,
                                ATTRIBUTES        *attr,
                                std::string const &name );

   /*! @brief Destructor for the TrickHLA Float64ToLogicalTimeEncoder class. */
   virtual ~Float64ToLogicalTimeEncoder() override;

   virtual void update_before_encode() override;

   virtual void update_after_decode() override;

   virtual std::size_t get_data_size() override
   {
      return sizeof( time_data );
   }

   virtual std::string to_string() override
   {
      return "Float64ToLogicalTimeEncoder[size:" + std::to_string( var_element_count )
             + ", bytes:" + std::to_string( get_data_size() )
             + ", " + data_name + "]";
   }

  protected:
   long long time_data; ///< @trick_io{--} Time in base time units.

  private:
   /* Do not allow the default, copy constructor or assignment operator. */
   Float64ToLogicalTimeEncoder();
   /*! @brief Copy constructor for Float64ToLogicalTimeEncoder class.
    *  @details This constructor is private to prevent inadvertent copies. */
   Float64ToLogicalTimeEncoder( Float64ToLogicalTimeEncoder const &rhs );
   /*! @brief Assignment operator for Float64ToLogicalTimeEncoder class.
    *  @details Assignment operator is private to prevent inadvertent copies. */
   Float64ToLogicalTimeEncoder &operator=( Float64ToLogicalTimeEncoder const &rhs );
};

} // namespace TrickHLA

#endif // TRICKHLA_FLOAT64_TO_LOGICAL_TIME_ENCODER_HH
