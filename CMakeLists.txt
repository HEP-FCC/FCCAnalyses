cmake_minimum_required(VERSION 3.16.9)


project(FCCAnalyses VERSION 0.14.0
                    LANGUAGES CXX
)

#--- RPATH settings -----------------------------------------------------------

set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE CACHE BOOL "RPATH USE LINK PATH")

#--- enable unit testing capabilities -----------------------------------------
include(CTest)


#--- options ------------------------------------------------------------------


set(WITH_ACTS OFF CACHE STRING "Build analyzers that need Acts")
set_property(CACHE WITH_ACTS PROPERTY STRINGS AUTO ON OFF)

set(WITH_DD4HEP AUTO CACHE STRING "Build analyzers that need DD4hep")
set_property(CACHE WITH_DD4HEP PROPERTY STRINGS AUTO ON OFF)

set(WITH_ONNX AUTO CACHE STRING "Build analyzers that need ONNXRuntime")
set_property(CACHE WITH_ONNX PROPERTY STRINGS AUTO ON OFF)

option(USE_EXTERNAL_CATCH2 "Link against an external Catch2 v3 static library, otherwise build it locally" ON)

option(FCCANALYSES_DOCUMENTATION "Whether or not to create doxygen doc target." ON)

set(WITH_PODIO_DATASOURCE ON CACHE STRING "Enable PODIO DataSource")
set_property(CACHE WITH_PODIO_DATASOURCE PROPERTY STRINGS ON OFF)

#--- Export compile commands --------------------------------------------------
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#--- Set a better default for installation directory---------------------------
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/install" CACHE PATH "default install path" FORCE)
endif()

# Use GNU-style hierarchy for installing build products
include(GNUInstallDirs)

# Offer the user the choice of overriding the installation directories
set(INSTALL_INCLUDE_DIR include CACHE PATH
    "Installation directory for header files")
set(INSTALL_SHARE_DIR "${CMAKE_INSTALL_PREFIX}/share" CACHE PATH
    "Installation directory for shared resources")

#--- Dependencies -------------------------------------------------------------

find_package(ROOT REQUIRED COMPONENTS ROOTVecOps ROOTDataFrame TMVA TMVAUtils)
find_package(EDM4HEP REQUIRED)  # will find also podio
# EDM4HEP's package version file accepts only the same major version, hence
# the explicit check
if(EDM4HEP_VERSION VERSION_LESS 0.99.2)
  message(FATAL_ERROR "EDM4hep >= 0.99.2 is required, found ${EDM4HEP_VERSION}!")
endif()
find_package(TBB REQUIRED COMPONENTS tbb)

# need to use our own FindFastJet.cmake
set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake ${CMAKE_MODULE_PATH})
find_package(FastJet REQUIRED)

find_package( Delphes REQUIRED )

include(cmake/Key4hepConfig.cmake)

if(WITH_ACTS)
  find_package( Acts COMPONENTS Core )
  if(Acts_FOUND)

  elseif(WITH_ACTS STREQUAL AUTO)
    message(WARNING "Acts not found. Skipping Acts-dependent analyzers.")
    set(WITH_ACTS OFF)
  else()
    message(FATAL_ERROR "Failed to locate Acts!")
  endif()
endif()


if(WITH_DD4HEP)
  find_package(DD4hep)
  if(DD4hep_FOUND)

  elseif(WITH_DD4HEP STREQUAL AUTO)
    message(WARNING "DD4hep not found. Skipping DD4hep-dependent analyzers.")
    set(WITH_DD4HEP OFF)
  else()
    message(FATAL_ERROR "Failed to locate DD4hep!")
  endif()
endif()

if(WITH_ONNX)
  # New onnxruntime (at least 1.17.1 and above) provide a onnxruntimeConfig.cmake
  # and use the name onnxruntime
  find_package(onnxruntime)
  if (NOT onnxruntime_FOUND)
    message(STATUS "Could not find onnxruntime (> 1.17.1). Looking for an older version")
    find_package(ONNXRuntime)
  endif()

  if(onnxruntime_FOUND OR ONNXRuntime_FOUND)
  elseif(WITH_ONNX STREQUAL AUTO)
    message(WARNING "ONNXRuntime not found. Skipping ONNX-dependent analyzers.")
    set(WITH_ONNX OFF)
  else()
    message(FATAL_ERROR "Failed to locate ONNXRuntime!")
  endif()
endif()

if(WITH_ONNX)
  find_package(nlohmann_json QUIET)
  if(nlohmann_json_FOUND)
  elseif(WITH_ONNX STREQUAL AUTO)
    message(WARNING "nlohmann's JSON library not found. Skipping ONNX-dependent analyzers.")
    set(WITH_ONNX OFF)
  else()
    message(FATAL_ERROR "Failed to locate nlohmann's JSON library!")
  endif()
endif()

if(WITH_ONNX AND BUILD_TESTING) # currently these files are only needed by ONNX-parts
# Grab the test files into a cached directory
  if(NOT DEFINED CACHE{TEST_INPUT_DATA_DIR})
    message(STATUS "Getting test input files")
    execute_process(COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/tests/get_test_inputs.sh
                    OUTPUT_VARIABLE test_input_data_dir
                    RESULT_VARIABLE test_inputs_available)
    if(NOT "${test_inputs_available}" STREQUAL "0")
      message(WARNING "Failed to retrieve input test files. Some tests will need to be skipped.")
      unset(TEST_INPUT_DATA_DIR CACHE)
    else()
      message(STATUS "Test input files stored in ${test_input_data_dir}")
      set(TEST_INPUT_DATA_DIR ${test_input_data_dir} CACHE INTERNAL "directory for input test files")
      mark_as_advanced(TEST_INPUT_DATA_DIR)
    endif()
  endif()
endif()

#--- add CMake infrastructure -------------------------------------------------
include(cmake/FCCAnalysesFunctions.cmake)

file(COPY bin/fccanalysis
  DESTINATION ${CMAKE_BINARY_DIR}
  FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ
  GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
install(PROGRAMS bin/fccanalysis DESTINATION "${CMAKE_INSTALL_BINDIR}")


file(GLOB _run_python_files python/*.py)
install(FILES ${_run_python_files} DESTINATION ${CMAKE_INSTALL_PREFIX}/python)
install(FILES doc/migration/v0.15.0.yaml DESTINATION ${CMAKE_INSTALL_PREFIX}/share/migration)
install(PROGRAMS
  scripts/dirac/run_dirac_submission.sh
  scripts/dirac/run_fccanalysis.sh
  DESTINATION ${CMAKE_INSTALL_PREFIX}/scripts/dirac)


file(GLOB _man_files_1 man/man1/*.1)
install(FILES ${_man_files_1} DESTINATION ${CMAKE_INSTALL_PREFIX}/share/man/man1)
file(GLOB _man_files_7 man/man7/*.7)
install(FILES ${_man_files_7} DESTINATION ${CMAKE_INSTALL_PREFIX}/share/man/man7)

install(DIRECTORY examples DESTINATION ${CMAKE_INSTALL_PREFIX}/share/examples)
install(DIRECTORY tutorials/ DESTINATION "${CMAKE_INSTALL_PREFIX}/share/tutorials")

#--- Descend into subdirectories ----------------------------------------------

add_subdirectory(analyzers)

if(FCCANALYSES_DOCUMENTATION)
  include(cmake/FCCAnalysesDoxygen.cmake)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
