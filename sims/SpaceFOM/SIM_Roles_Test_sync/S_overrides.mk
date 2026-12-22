#=============================================================================
# Allow user to specify their own package locations.
#   - File is skipped if not present
#=============================================================================
-include ${HOME}/.trickhla/S_user_env.mk

ifdef TRICKHLA_HOME
   TRICK_SFLAGS += -I${TRICKHLA_HOME}/S_modules
   include ${TRICKHLA_HOME}/makefiles/S_hla.mk
else
   $(error S_overrides.mk:ERROR: You must set the TRICKHLA_HOME environment variable.)
endif

#=============================================================================
# Construct Build Environment
#=============================================================================

TRICK_CFLAGS   += -I. -O3 -DTRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS -DTRICKHLA_CYCLIC_READ_TIME_STATS
TRICK_CXXFLAGS += -I. -O3 -DTRICKHLA_CHECK_SEND_AND_RECEIVE_COUNTS -DTRICKHLA_CYCLIC_READ_TIME_STATS

all: build_FOM_links
build_FOM_links:
	ln -s -fn  ${TRICKHLA_HOME}/FOMs/SpaceFOM/${HLA_FOM_VERSION} FOMs/SpaceFOM

spotless: clean_FOMs

clean_FOMs:
	@echo "Cleaning up the FOM module links."
	@cd FOMs; rm -f SpaceFOM

