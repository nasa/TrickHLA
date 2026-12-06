##############################################################################
# PURPOSE:
#    (This is a Python input file for configuring the Space Reference FOM
#     example Root Reference Frame Publisher (RRFP) Federate run.)
#
# REFERENCE:
#    (Trick 17 documentation.)
#
# ASSUMPTIONS AND LIMITATIONS:
#    ((Uses the SpaceFOMFederateConfig Python class.)
#     (Uses the SpaceFOMRefFrameObject Python class.))
#
# PROGRAMMERS:
#    (((Edwin Z. Crues) (NASA/ER7) (Jan 2019) (--) (SpaceFOM support and testing.)))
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

# Load the SpaceFOM specific Federate configuration object.
from TrickHLA_data.SpaceFOM.SpaceFOMFederateConfig import *

# Load the SpaceFOM specific reference frame configuration object.
from TrickHLA_data.SpaceFOM.SpaceFOMRefFrameObject import *


def print_usage_message():

   print(" ")
   print("TrickHLA SpaceFOM Roles Test Simulation Command Line Configuration Options:")
   print("  -h --help             : Print this help message.")
   print("  -f --fed_name [name]  : Name of the Federate, default is PhysicalEntity.")
   print(
      "  -fe --fex_name [name] : Name of the Federation Execution, default is SpaceFOM_Roles_Test."
   )
   print("  -m --master [name]    : Name of the Master Federate, default is Master.")
   print("  --nostop              : Set no stop time on simulation.")
   print("  -p --pacing [name]    : Name of the Pacing Federate, default is Pacing.")
   print("  -s --stop [time]      : Time to stop simulation, default is 10.0 seconds.")
   print("  --verbose             : Show verbose messages.")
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
   global master_name
   global pacing_name
   global rrfp_name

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

      elif (str(argv[index]) == "-m") | (str(argv[index]) == "--master"):
         index = index + 1
         if index < argc:
            master_name = str(argv[index])
         else:
            print("ERROR: Missing --master [name] argument.")
            print_usage = True

      elif (str(argv[index]) == "-p") | (str(argv[index]) == "--pacing"):
         index = index + 1
         if index < argc:
            pacing_name = str(argv[index])
         else:
            print("ERROR: Missing --pacing [name] argument.")
            print_usage = True

      elif str(argv[index]) == "--nostop":
         run_duration = None

      elif (str(argv[index]) == "-r") | (str(argv[index]) == "--root_frame"):
         index = index + 1
         if index < argc:
            root_frame_name = str(argv[index])
         else:
            print("ERROR: Missing --root_frame [name] argument.")
            print_usage = True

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
run_duration = 10.0

# Default is to NOT show verbose messages.
verbose = False

# Set the default Federate name.
federate_name = "RRFP"

# Set the default Federation Execution name.
federation_name = "SpaceFOM_Roles_Test"

# Set the default Master Federate name.
master_name = "Master"

# Set the default Paceing Federate name.
pacing_name = "Pacing"

# Set the default Root Reference Frame name.
root_frame_name = "RootFrame"

parse_command_line()

if print_usage == True:
   print_usage_message()

# ---------------------------------------------
# Set up Trick executive parameters.
# ---------------------------------------------
# instruments.echo_jobs.echo_jobs_on()
# trick.checkpoint_pre_init(1)
# trick.checkpoint_post_init(1)
# trick.add_read(0.0 , '''trick.checkpoint('chkpnt_point')''')
# trick.checkpoint_end(1)

# Import and configure the TrickHLA base Simulation Configuration class.
from TrickHLA_data.TrickHLA.TrickHLASimConfig import *

roles_sim_config = TrickHLASimConfig("Roles")
roles_sim_config.set_software_and_freeze_frame_time(software_frame_time=0.250)
roles_sim_config.start_in_freeze(False)


# =========================================================================
# Set up the HLA interfaces.
# =========================================================================
# Instantiate the Python SpaceFOM configuration object.
fed_config = SpaceFOMFederateConfig(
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
fed_config.set_master_role(False)  # This is NOT the Master Federate.
fed_config.set_pacing_role(False)  # This is NOT the Pacing Federate.
fed_config.set_RRFP_role(True)  # This is the Root Reference Frame Publisher.

# --------------------------------------------------------------------------
# Add in known required federates.
# --------------------------------------------------------------------------
# This is the RRFP Federate.
# It doesn't really need to know about any other federates.
# fed_config.add_known_federate( True, str(fed_config.federate.name) )
# fed_config.add_known_federate( True, master_name )
# fed_config.add_known_federate( True, pacing_name )

# --------------------------------------------------------------------------
# Configure the CRC.
# --------------------------------------------------------------------------
# Pitch specific local settings designator:
THLA.federate.local_settings = "crcHost = localhost:8989"

# --------------------------------------------------------------------------
# Set up Federate related time related parameters.
# --------------------------------------------------------------------------
# Specify the HLA base time unit (default: trick.HLA_BASE_TIME_MICROSECONDS)
# and scale the Trick time tics value.
fed_config.set_HLA_base_time_unit_and_scale_trick_tics(trick.HLA_BASE_TIME_MICROSECONDS)

# Must specify a Federate HLA lookahead value in seconds.
fed_config.set_lookahead_time(0.250)

# Must specify a Trick software frame that meets the time constraints
# for the Least Common Time Step (LCTS) value set in the ExCO by the
# Master Federate. (LCTS >= RT) && (LCTS % RT = 0)
trick.exec_set_software_frame(0.250)
trick.exec_set_freeze_frame(0.250)

# Setup Time Management parameters.
fed_config.set_time_regulating(True)
fed_config.set_time_constrained(True)

# --------------------------------------------------------------------------
# Set up CTE time line.
# --------------------------------------------------------------------------
# By setting this we are specifying the use of Common Timing Equipment (CTE)
# for controlling the Mode Transitions for all federates using CTE.
# Don't really need CTE for RRFP.
# THLA.execution_control.cte_timeline = trick.sim_services.alloc_type( 1, 'TrickHLA::TimeOfDayCTETimeline' )

# ---------------------------------------------------------------------------
# Set up for Root Reference Frame data.
# ---------------------------------------------------------------------------
ref_frame_tree.root_frame_data.name = root_frame_name
ref_frame_tree.root_frame_data.parent_name = ""

ref_frame_tree.root_frame_data.state.pos[0] = 0.0
ref_frame_tree.root_frame_data.state.pos[1] = 0.0
ref_frame_tree.root_frame_data.state.pos[2] = 0.0
ref_frame_tree.root_frame_data.state.vel[0] = 0.0
ref_frame_tree.root_frame_data.state.vel[1] = 0.0
ref_frame_tree.root_frame_data.state.vel[2] = 0.0
ref_frame_tree.root_frame_data.state.att.scalar = 1.0
ref_frame_tree.root_frame_data.state.att.vector[0] = 0.0
ref_frame_tree.root_frame_data.state.att.vector[1] = 0.0
ref_frame_tree.root_frame_data.state.att.vector[2] = 0.0
ref_frame_tree.root_frame_data.state.ang_vel[0] = 0.0
ref_frame_tree.root_frame_data.state.ang_vel[1] = 0.0
ref_frame_tree.root_frame_data.state.ang_vel[2] = 0.0
ref_frame_tree.root_frame_data.state.time = 0.0

ref_frame_tree.leaf_frame_data.name = "FrameA"
ref_frame_tree.leaf_frame_data.parent_name = root_frame_name

ref_frame_tree.leaf_frame_data.state.pos[0] = 10.0
ref_frame_tree.leaf_frame_data.state.pos[1] = 10.0
ref_frame_tree.leaf_frame_data.state.pos[2] = 10.0
ref_frame_tree.leaf_frame_data.state.vel[0] = 0.0
ref_frame_tree.leaf_frame_data.state.vel[1] = 0.1
ref_frame_tree.leaf_frame_data.state.vel[2] = 0.0
ref_frame_tree.leaf_frame_data.state.att.scalar = 1.0
ref_frame_tree.leaf_frame_data.state.att.vector[0] = 0.0
ref_frame_tree.leaf_frame_data.state.att.vector[1] = 0.0
ref_frame_tree.leaf_frame_data.state.att.vector[2] = 0.0
ref_frame_tree.leaf_frame_data.state.ang_vel[0] = 0.0
ref_frame_tree.leaf_frame_data.state.ang_vel[1] = 0.1
ref_frame_tree.leaf_frame_data.state.ang_vel[2] = 0.0
ref_frame_tree.leaf_frame_data.state.time = 0.0

# ---------------------------------------------------------------------------
# Set up the Root Reference Frame object for discovery.
# If it is the RRFP, it will publish the frame.
# If it is NOT the RRFP, it will subscribe to the frame.
# ---------------------------------------------------------------------------
root_frame = SpaceFOMRefFrameObject(
   create_frame_object=fed_config.is_RRFP,
   frame_instance_name="RootFrame",
   frame_S_define_instance=root_ref_frame.frame_packing,
   frame_S_define_instance_name="root_ref_frame.frame_packing",
)

# Set the debug flag for the root reference frame.
root_ref_frame.frame_packing.debug = verbose

# Set the root frame for the Federate.
# This also adds it to the list of managed objects.
fed_config.set_root_frame(root_frame)

# ---------------------------------------------------------------------------
# Set up an alternate vehicle reference frame object for discovery.
# ---------------------------------------------------------------------------
frame_A = SpaceFOMRefFrameObject(
   create_frame_object=True,
   frame_instance_name="FrameA",
   frame_S_define_instance=leaf_ref_frame.frame_packing,
   frame_S_define_instance_name="leaf_ref_frame.frame_packing",
   parent_S_define_instance=root_ref_frame.frame_packing,
   parent_name=root_frame_name,
   frame_conditional=leaf_ref_frame.conditional,
   frame_lag_comp=leaf_ref_frame.lag_compensation,
   frame_ownership=leaf_ref_frame.ownership_handler,
   frame_deleted=leaf_ref_frame.deleted_callback,
)

# Set the debug flag for the root reference frame.
leaf_ref_frame.frame_packing.debug = verbose

# Add this reference frame to the list of managed object.
fed_config.add_fed_object(frame_A)

# Set the lag compensation parameters.
leaf_ref_frame.lag_compensation.debug = False
leaf_ref_frame.lag_compensation.set_integ_tolerance(1.0e-6)
leaf_ref_frame.lag_compensation.set_integ_dt(0.025)

# frame_A.set_lag_comp_type( trick.TrickHLA.LAG_COMPENSATION_NONE )
frame_A.set_lag_comp_type(trick.TrickHLA.LAG_COMPENSATION_RECEIVE_SIDE)

# ---------------------------------------------------------------------------
# Add the HLA SimObjects associated with this Federate.
# This is really only useful for turning on and off HLA objects.
# This doesn't really apply to these example simulations which are only HLA.
# ---------------------------------------------------------------------------
fed_config.add_sim_object(THLA)
fed_config.add_sim_object(THLA_INIT)
fed_config.add_sim_object(root_ref_frame)
fed_config.add_sim_object(leaf_ref_frame)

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
