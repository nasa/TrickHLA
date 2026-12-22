/*!
@file TrickHLA/ReportFormatText.hh
@ingroup TrickHLA
@brief A concrete report generation class for text formated reports.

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
@trick_link_dependency{../../source/TrickHLA/ReportFormatBase.cpp}
@trick_link_dependency{../../source/TrickHLA/ReportFormatText.cpp}

@revs_title
@revs_begin
@rev_entry{Edwin Z. Crues, NASA ER7, TrickHLA, December 2026, --, Initial implementation.}
@revs_end

*/

#ifndef TRICKHLA_REPORT_FORMAT_TEXT_HH
#define TRICKHLA_REPORT_FORMAT_TEXT_HH

// System includes.
#include <fstream>
#include <string>

// TrickHLA includes.
#include "TrickHLA/ReportFormatBase.hh"

namespace TrickHLA
{

class ReportFormatText : public ReportFormatBase
{
   // Let the Trick input processor access protected and private data.
   // InputProcessor is really just a marker class (does not really
   // exists - at least yet). This friend statement just tells Trick
   // to go ahead and process the protected and private data as well
   // as the usual public data.
   friend class InputProcessor;
   // IMPORTANT Note: you must have the following line too.
   // Syntax: friend void init_attr<namespace>__<class name>();
   friend void init_attrTrickHLA__ReportFormatText();

  public:
   /*! @brief Constructor for the TrickHLA ReportFormatBase class.
    *  @param service Reference to the reporting services. */
   explicit ReportFormatText( ReportingServices &service );

   /*! @brief Destructor for the TrickHLA ReportFormatText class. */
   virtual ~ReportFormatText() override;

   /*! @brief Function called to generate requested reports. */
   virtual void generate_report() override;

  protected:
   std::string   text_file_name; ///< @trick_units{--} Reporting file full path name.
   std::ofstream text_file;      ///< @trick_io{**}    Reporting file.

   /*! @brief Open the report files. */
   virtual void open_report_files();

   /*! @brief Close the report files. */
   virtual void close_report_files();

  private:
   // Do not allow the copy constructor or assignment operator.
   /*! @brief Copy constructor for ReportFormatText class.
    *  @details This constructor is private to prevent inadvertent copies. */
   ReportFormatText( ReportFormatText const &rhs );

   /*! @brief Assignment operator for ReportFormatText class.
    *  @details This assignment operator is private to prevent inadvertent copies. */
   ReportFormatText &operator=( ReportFormatText const &rhs );
};

} // namespace TrickHLA

#endif // TRICKHLA_REPORT_FORMAT_TEXT_HH
