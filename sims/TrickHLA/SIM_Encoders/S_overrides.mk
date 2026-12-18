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

FOM_HOME?=${TRICKHLA_HOME}

ifdef FOM_HOME
   TRICK_SFLAGS += -I${FOM_HOME}/S_modules -I${FOM_HOME}
else
   $(error S_overrides.mk:ERROR: You must set the FOM_HOME environment variable.)
endif

#=============================================================================
# Construct Build Environment
#=============================================================================

TRICK_CFLAGS   += -I. -I${TRICKHLA_HOME}/include -I${FOM_HOME}/include -I${FOM_HOME}
TRICK_CXXFLAGS += -I. -I${TRICKHLA_HOME}/include -I${FOM_HOME}/include -I${FOM_HOME}

all: build_FOM_links

spotless: clean_FOMs

build_FOM_links:
	ln -s -fn  ${TRICKHLA_HOME}/FOMs/TrickHLA/${HLA_FOM_VERSION} FOMs/TrickHLA
	ln -s -fn  ${TRICKHLA_HOME}/FOMs/SpaceFOM/${HLA_FOM_VERSION} FOMs/SpaceFOM
	ln -s -fn  ${HLA_FOM_VERSION}/Encoders_Test_FOM.xml FOMs/Encoders_Test_FOM.xml

clean_FOMs:
	@echo "Cleaning up the FOM module links."
	@cd FOMs; rm -f TrickHLA SpaceFOM Encoders_Test_FOM.xml

