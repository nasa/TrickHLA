##############################################################################
# PURPOSE:
#    (This is a Python input file for configuring the Analytic Federate for
#     the HLA time overhead example that uses the Space Reference FOM
#     configured to be the Master, Pacing, and Root Reference Frame Publisher
#     (RRFP) roles.)
#
# REFERENCE:
#    (Trick 19 documentation.)
#
# ASSUMPTIONS AND LIMITATIONS:
#    ((Uses the SpaceFOMFederateConfig Python class.)
#     (Uses the SpaceFOMRefFrameObject Python class.))
#
# PROGRAMMERS:
#    (((Edwin Z. Crues) (NASA/ER7) (Jan 2019) (--) (SpaceFOM support and testing.))
#     ((Dan Dexter) (NASA/ER6) (Sept 2026) (--) (SpaceFOM HLA time overhead example.)))
##############################################################################
import os
import sys

# Find the TrickHLA home location and append the path.
trickhla_home = os.environ.get("TRICKHLA_HOME")
if trickhla_home is None:
   sys.exit(
      "\033[91m" + "Environment variable TRICKHLA_HOME is not defined!" + "\033[0m\n"
   )
else:
   if os.path.isdir(trickhla_home) is False:
      sys.exit("\033[91m" + "TRICKHLA_HOME not found: " + trickhla_home + "\033[0m\n")

# Append the path to the top level of the top level TrickHLA directory.
# We need this to locate the TrickHLA_data Python data directory.
if trickhla_home not in sys.path:
   sys.path.append(trickhla_home)

# Import the Basic Root Reverence Frame Tree configuration object.
from TrickHLA_data.SpaceFOM.BasicRefFrameTree import *

# Load the SpaceFOM specific Federate configuration object.
from TrickHLA_data.SpaceFOM.SpaceFOMFederateConfig2 import *

# Load the SpaceFOM specific reference frame configuration object.
from TrickHLA_data.SpaceFOM.SpaceFOMRefFrameObject import *


def print_usage_message():

   print(" ")
   print("TrickHLA Sine Wave SpaceFOM Simulation Command Line Configuration Options:")
   print("  -h --help              : Print this help message.")
   print("  -f --fed_name [name]   : Name of the Federate, default is Fed1.")
   print(
      "  -fe --fex_name [name]  : Name of the Federation Execution, default is SpaceFOM_hla_time_overhead."
   )
   print(
      "  --freeze [on|off]      : on: Start in freeze, off: Run and no sim-control (Default)."
   )
   print("  --log-time-stats       : Log TrickHLA time statistics.")
   print("  --nostop               : Set no stop time on simulation.")
   print(
      "  --realtime [on|off]    : on: Enable realtime, off: disable realtime (Default)."
   )
   print(
      "  -r --root_frame [name] : Name of the root reference frame, default is RootFrame."
   )
   print("  -s --stop [time]       : Time to stop simulation, default is 10.0 seconds.")
   print("  --verbose              : Show verbose messages.")
   print(" ")

   trick.exec_terminate_with_return(
      -1,
      sys._getframe(0).f_code.co_filename,
      sys._getframe(0).f_lineno,
      "Print usage message.",
   )
   return


def parse_command_line():

   global print_usage
   global run_duration
   global verbose
   global federate_name
   global federation_name
   global root_frame_name
   global realtime_enabled
   global freeze_enabled
   global log_time_stats

   # Get the Trick command line arguments.
   argc = trick.command_line_args_get_argc()
   argv = trick.command_line_args_get_argv()

   # Process the command line arguments.
   # argv[0]=S_main*.exe, argv[1]=RUN/input.py file
   index = 2
   while index < argc:
      if (str(argv[index]) == "-h") | (str(argv[index]) == "--help"):
         print_usage = True

      elif (str(argv[index]) == "-f") | (str(argv[index]) == "--fed_name"):
         index = index + 1
         if index < argc:
            federate_name = str(argv[index])
         else:
            print("ERROR: Missing --fed_name [name] argument.")
            print_usage = True

      elif (str(argv[index]) == "-fe") | (str(argv[index]) == "--fex_name"):
         index = index + 1
         if index < argc:
            federation_name = str(argv[index])
         else:
            print("ERROR: Missing --fex_name [name] argument.")
            print_usage = True

      elif str(argv[index]) == "--freeze":
         index = index + 1
         if index < argc:
            if str(argv[index]) == "on":
               freeze_enabled = True
            elif str(argv[index]) == "off":
               freeze_enabled = False
            else:
               print("ERROR: Unknown --freeze argument: " + str(argv[index]))
               print_usage = True
         else:
            print("ERROR: Missing --freeze [on|off] argument.")
            print_usage = True

      elif str(argv[index]) == "--log-time-stats":
         log_time_stats = True

      elif (str(argv[index]) == "-r") | (str(argv[index]) == "--root_frame"):
         index = index + 1
         if index < argc:
            root_frame_name = str(argv[index])
         else:
            print("ERROR: Missing --root_frame [name] argument.")
            print_usage = True

      elif str(argv[index]) == "--realtime":
         index = index + 1
         if index < argc:
            if str(argv[index]) == "on":
               realtime_enabled = True
            elif str(argv[index]) == "off":
               realtime_enabled = False
            else:
               print("ERROR: Unknown --realtime argument: " + str(argv[index]))
               print_usage = True
         else:
            print("ERROR: Missing --realtime [on|off] argument.")
            print_usage = True

      elif str(argv[index]) == "--nostop":
         run_duration = None

      elif (str(argv[index]) == "-s") | (str(argv[index]) == "--stop"):
         index = index + 1
         if index < argc:
            run_duration = float(str(argv[index]))
         else:
            print("ERROR: Missing -stop [time] argument.")
            print_usage = True

      elif str(argv[index]) == "--verbose":
         verbose = True

      elif str(argv[index]) == "-d":
         # Pass this on to Trick.
         break

      else:
         print("ERROR: Unknown command line argument " + str(argv[index]))
         print_usage = True

      index = index + 1
   return


# Default: Don't show usage.
print_usage = False

# Set the default run duration.
run_duration = 10000.0

# Set the default to enable realtime.
realtime_enabled = False

# Start in freeze mode and a simulation control panel.
freeze_enabled = False

# Default is to NOT show verbose messages.
verbose = False

# Default is to NOT log TrickHLA time statistics.
log_time_stats = False

# Set the default Federate name.
federate_name = "Fed1"

# Set the default Federation Execution name.
federation_name = "SpaceFOM_hla_time_overhead"

# Set the default Root Reference Frame name.
root_frame_name = "RootFrame"

parse_command_line()

if print_usage == True:
   print_usage_message()

# ---------------------------------------------
# Set up the core simulation parameters.
# ---------------------------------------------
core_frame_time = 1.000


# ---------------------------------------------
# Set up Trick executive parameters.
# ---------------------------------------------
# instruments.echo_jobs.echo_jobs_on()
# trick.checkpoint_pre_init( 1 )
# trick.checkpoint_post_init( 1 )
# trick.add_read( 0.0 , '''trick.checkpoint('chkpnt_point')''' )
# trick.checkpoint_end( 1 )

# Import and configure the TrickHLA base Simulation Configuration class.
# Setup for Trick real time execution. This is the "Pacing" function.
from TrickHLA_data.TrickHLA.TrickHLASimConfig import *

sim_config = TrickHLASimConfig("HLA-time-overhead")
sim_config.realtime(software_frame_time=core_frame_time)
sim_config.sim_control_panel()
sim_config.start_in_freeze(freeze_enabled)

if realtime_enabled:
   trick.real_time_enable()
else:
   trick.real_time_disable()


# =========================================================================
# Set up the HLA interfaces.
# =========================================================================
# Instantiate the Python SpaceFOM configuration object.
fed_config = SpaceFOMFederateConfig2(
   thla_federate=THLA.federate,
   thla_control=THLA.execution_control,
   thla_config=THLA.ExCO,
   thla_federation_name=federation_name,
   thla_federate_name=federate_name,
   thla_enabled=True,
)

# Set the name of the ExCO S_define instance.
# We do not need to do this since we're using the ExCO default_data job
# to configure the ExCO. This is only needed for input file configuration.
# fed_config.set_config_S_define_name( 'THLA_INIT.ExCO' )

# Set the debug output level.
if verbose == True:
   fed_config.set_debug_level(trick.TrickHLA.DEBUG_LEVEL_4_TRACE)
else:
   fed_config.set_debug_level(trick.TrickHLA.DEBUG_LEVEL_0_TRACE)

# --------------------------------------------------------------------------
# Configure this Federate SpaceFOM roles for this Federate.
# --------------------------------------------------------------------------
fed_config.set_master_role(True)  # This is the Master Federate.
fed_config.set_pacing_role(True)  # This is the Pacing Federate.
fed_config.set_RRFP_role(True)  # This is the Root Reference Frame Publisher.

# --------------------------------------------------------------------------
# Add in known required federates.
# --------------------------------------------------------------------------
fed_config.add_known_federate(True, str(fed_config.federate.name))
fed_config.add_known_federate(True, "Fed2")

# --------------------------------------------------------------------------
# Configure the CRC.
# --------------------------------------------------------------------------
# Pitch specific local settings designator:
THLA.federate.local_settings = "crcHost = localhost:8989"

# --------------------------------------------------------------------------
# Set up Federate time related parameters.
# --------------------------------------------------------------------------
# Set the simulation timeline to be used for time computations.
THLA.execution_control.sim_timeline = THLA_INIT.sim_timeline

# Set the scenario timeline to be used for configuring federation freeze times.
THLA.execution_control.scenario_timeline = THLA_INIT.scenario_timeline

# Specify the HLA base time unit (default: trick.HLA_BASE_TIME_MICROSECONDS)
# and scale the Trick time tics value.
fed_config.set_HLA_base_time_unit_and_scale_trick_tics(trick.HLA_BASE_TIME_MICROSECONDS)

# Must specify a Federate HLA lookahead value in seconds.
fed_config.set_lookahead_time(core_frame_time)

# Must specify the Least Common Time Step for all federates in the
# federation execution.
fed_config.set_least_common_time_step(core_frame_time)

# Setup Time Management parameters.
fed_config.set_time_regulating(True)
fed_config.set_time_constrained(True)


# ---------------------------------------------
# Set up data to record.
# ---------------------------------------------
# Enable the collection of TrickHLA time statistics.
THLA.federate.enable_time_statistics(True)

if log_time_stats:
   # Import the TrickHLA Time Statistics Data Recording Group class.
   from TrickHLA_data.TrickHLA.TrickHLATimeStatsDRG import (
      TrickDataRecordingGroup,
      TrickHLATimeStatsDRG,
   )

   # Create the TrickHLA Time Statistics Data Recording Group.
   thla_time_drg = TrickHLATimeStatsDRG(core_frame_time)

   # Initialize all the Data Recording Groups.
   TrickDataRecordingGroup.initialize_groups()


# ---------------------------------------------------------------------------
# Set up the Basic Root Reference Frame object for discovery.
# If it is the RRFP, it will publish the frame.
# If it is NOT the RRFP, it will subscribe to the frame.
# ---------------------------------------------------------------------------
root_frame_tree = BasicRefFrameTree(
   federate_config=fed_config,
   ref_tree_sim_obj=ref_frame_tree,
   root_frame_sim_obj=root_ref_frame,
   tree_debug=False,
)

# ---------------------------------------------------------------------------
# Add the HLA SimObjects associated with this Federate.
# This is really only useful for turning on and off HLA objects.
# This doesn't really apply to these example simulations which are only HLA.
# ---------------------------------------------------------------------------
fed_config.add_sim_object(THLA)
fed_config.add_sim_object(THLA_INIT)
fed_config.add_sim_object(root_ref_frame)

# ---------------------------------------------------------------------------
# Make sure that the Python Federate configuration object is initialized.
# ---------------------------------------------------------------------------
# fed_config.disable()
fed_config.initialize()

# ---------------------------------------------------------------------------
# Set up simulation termination time.
# ---------------------------------------------------------------------------
if run_duration:
   trick.sim_services.exec_set_terminate_time(run_duration)
