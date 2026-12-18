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

TRICK_CFLAGS   += -I. -I../../models
TRICK_CXXFLAGS += -I. -I../../models

all: build_FOM_links

spotless: clean_FOMs

build_FOM_links:
	ln -s -fn  ${TRICKHLA_HOME}/models/sine/FOMs/${HLA_FOM_VERSION}/Sine_FOM.xml FOMs/Sine_FOM.xml
	ln -s -fn  ${TRICKHLA_HOME}/models/sine/FOMs/${HLA_FOM_VERSION}/SineSimConfig.xml FOMs/SineSimConfig.xml
	ln -s -fn  ${TRICKHLA_HOME}/models/FixedRecord/FOMs/${HLA_FOM_VERSION}/FixedRecordTest.xml FOMs/FixedRecordTest.xml

clean_FOMs:
	@echo "Cleaning up the FOM module links."
	@cd FOMs; rm -f Sine_FOM.xml SineSimConfig.xml FixedRecordTest.xml

