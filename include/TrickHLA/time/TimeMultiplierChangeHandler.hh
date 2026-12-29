/*!
@file TrickHLA/time/TimeMultiplierChangeHandler.hh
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

@trick_parse{everything}

@python_module{TrickHLA}

@tldh
@trick_link_dependency{../../../source/TrickHLA/time/TimeMultiplierChangeHandler.cpp}
@trick_link_dependency{../../../source/TrickHLA/time/TimeManagementServices.cpp}

@revs_title
@revs_begin
@rev_entry{Dan Dexter, NASA ER6, TrickHLA, December 2026, --, Initial implementation.}
@revs_end

*/

#ifndef TRICKHLA_TIME_MULTIPLIER_CHANGE_HANDLER_HH
#define TRICKHLA_TIME_MULTIPLIER_CHANGE_HANDLER_HH

#include <cstdint>

namespace TrickHLA
{

class TimeMultiplierChangeHandler
{
   // Let the Trick input processor access protected and private data.
   // InputProcessor is really just a marker class (does not really
   // exists - at least yet). This friend statement just tells Trick
   // to go ahead and process the protected and private data as well
   // as the usual public data.
   friend class InputProcessor;
   // IMPORTANT Note: you must have the following line too.
   // Syntax: friend void init_attr<namespace>__<class name>();
   friend void init_attrTrickHLA__TimeMultiplierChangeHandler();

  public:
   //-----------------------------------------------------------------
   // Constructors / destructors
   //-----------------------------------------------------------------
   /*! @brief Default constructor for the TimeMultiplierChangeHandler class. */
   TimeMultiplierChangeHandler();

   /*! @brief Pure virtual destructor for the TimeMultiplierChangeHandler class. */
   virtual ~TimeMultiplierChangeHandler() = 0;

   //-----------------------------------------------------------------
   // This is a pure virtual function and must be defined by a full class.
   //-----------------------------------------------------------------
   /*! @brief Callback from TimeManagementServices to indicate the time multipler changed.
    *  @param prev_time_multiplier Previous time multiplier value.
    *  @param time_multiplier Current time multiplier value. */
   virtual void time_multiplier_changed(
      int64_t const prev_time_multiplier,
      int64_t const time_multiplier ) = 0;

   /*! @brief Is the time multipler changed handler enabled.
    *  @return True if enabled, false otherwise. */
   bool is_time_multiplier_changed_handler_enabled()
   {
      return enable_handler;
   }

   /*! @brief Enable the time multipler changed handler. */
   void enable_time_multiplier_changed_handler()
   {
      enable_handler = true;
   }

   /*! @brief Disable the time multipler changed handler. */
   void disable_time_multiplier_changed_handler()
   {
      enable_handler = false;
   }

  protected:
   /*! @brief Calculate the base time given the new time multiplier.
    *  @param base_time The base time for the given time multiplier.
    *  @param time_multiplier The time multiplier used for the given time.
    *  @param new_time_multiplier New time multiplier value.
    *  @return The updated base time for the given time multiplier. */
   static int64_t calculate_base_time(
      int64_t const base_time,
      int64_t const time_multiplier,
      int64_t const new_time_multiplier );

   bool enable_handler; /**<  @trick_units{--} Flag to enable or disable this handler. */

  private:
   // Do not allow the copy constructor or assignment operator.
   /*! @brief Copy constructor for TimeMultiplierChangeHandler class.
    *  @details This constructor is private to prevent inadvertent copies. */
   TimeMultiplierChangeHandler( TimeMultiplierChangeHandler const &rhs );

   /*! @brief Assignment operator for TimeMultiplierChangeHandler class.
    *  @details This assignment operator is private to prevent inadvertent copies. */
   TimeMultiplierChangeHandler &operator=( TimeMultiplierChangeHandler const &rhs );
};

} // namespace TrickHLA

#endif // TRICKHLA_TIME_MULTIPLIER_CHANGE_HANDLER_HH: Do NOT put anything after this line!
