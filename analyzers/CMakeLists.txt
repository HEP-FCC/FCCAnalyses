# FCCAnalyses analyzers library
#
# The source tree mirrors the namespace structure: the analyzers of namespace
# FCCAnalyses::A::B are declared in FCCAnalyses/A/B.h and implemented in
# FCCAnalyses/A/B.cc. Headers are installed with the same relative path.

#--- Core: basics, MC and reconstructed particles ------------------------------
set(core_headers
  FCCAnalyses/Core/Constants.h
  FCCAnalyses/Core/Kinematics.h
  FCCAnalyses/Core/Logger.h
  FCCAnalyses/Core/MCParticle.h
  FCCAnalyses/Core/ReconstructedParticle.h
  FCCAnalyses/Core/ReconstructedParticle2MC.h
  FCCAnalyses/Core/Types.h
  FCCAnalyses/Core/Utils.h
)
set(core_sources
  FCCAnalyses/Core/MCParticle.cc
  FCCAnalyses/Core/ReconstructedParticle.cc
  FCCAnalyses/Core/ReconstructedParticle2MC.cc
  FCCAnalyses/Core/Utils.cc
)

#--- Domains ------------------------------------------------------------------
set(domain_headers
  FCCAnalyses/EventFilter.h
  FCCAnalyses/EventShape.h
  FCCAnalyses/HeavyFlavour.h
  FCCAnalyses/Jets/Clustering.h
  FCCAnalyses/Jets/Constituents.h
  FCCAnalyses/Jets/Tagging.h
  FCCAnalyses/Smearing.h
  FCCAnalyses/Tracks.h
  FCCAnalyses/Vertexing.h
  FCCAnalyses/Vertexing/FinderLCFIPlus.h
  FCCAnalyses/Vertexing/FitterSimple.h
)
set(domain_sources
  FCCAnalyses/EventFilter.cc
  FCCAnalyses/EventShape.cc
  FCCAnalyses/HeavyFlavour.cc
  FCCAnalyses/Jets/Clustering.cc
  FCCAnalyses/Jets/Constituents.cc
  FCCAnalyses/Jets/FastJet/ExternalRecombiner.cc
  FCCAnalyses/Jets/FastJet/ValenciaPlugin.cc
  FCCAnalyses/Jets/Tagging.cc
  FCCAnalyses/ML/TMVAHelper.cc
  FCCAnalyses/Smearing.cc
  FCCAnalyses/Tracks.cc
  FCCAnalyses/Vertexing.cc
  FCCAnalyses/Vertexing/FinderLCFIPlus.cc
  FCCAnalyses/Vertexing/FitterSimple.cc
)
# Installed, but not part of the ROOT dictionary
set(extra_headers
  FCCAnalyses/ML/TMVAHelper.h
)

#--- FCC-hh analyzers (to become a separate library) ----------------------------
set(fcchh_headers FCChh/Analysis_FCChh.h)
set(fcchh_sources FCChh/Analysis_FCChh.cc)

#--- Optional parts -----------------------------------------------------------
if(WITH_DD4HEP)
  list(APPEND domain_headers FCCAnalyses/CaloNtupleizer.h)
  list(APPEND domain_sources FCCAnalyses/CaloNtupleizer.cc)
endif()

if(WITH_ONNX)
  list(APPEND domain_headers FCCAnalyses/Jets/Flavour.h
                             FCCAnalyses/ML/Weaver.h)
  list(APPEND domain_sources FCCAnalyses/Jets/Flavour.cc
                             FCCAnalyses/ML/Weaver.cc
                             FCCAnalyses/ML/ONNXRuntime.cc
                             FCCAnalyses/ML/WeaverInterface.cc)
  list(APPEND extra_headers FCCAnalyses/ML/ONNXRuntime.h
                            FCCAnalyses/ML/WeaverInterface.h)
endif()

if(WITH_ACTS)
  list(APPEND domain_headers FCCAnalyses/Vertexing/FinderActs.h
                             FCCAnalyses/Vertexing/FitterActs.h)
  list(APPEND domain_sources FCCAnalyses/Vertexing/FinderActs.cc
                             FCCAnalyses/Vertexing/FitterActs.cc)
endif()

if(WITH_PODIO_DATASOURCE)
  list(APPEND domain_headers FCCAnalyses/PodioSource/JetClustering.h
                             FCCAnalyses/PodioSource/Link.h
                             FCCAnalyses/PodioSource/ReconstructedParticle.h
                             FCCAnalyses/PodioSource/Track.h)
  list(APPEND domain_sources FCCAnalyses/PodioSource/JetClustering.cc
                             FCCAnalyses/PodioSource/ReconstructedParticle.cc
                             FCCAnalyses/PodioSource/Track.cc)
endif()

set(dict_headers dummyLoader.h ${core_headers} ${domain_headers}
                 ${fcchh_headers})

list(JOIN dict_headers "\n   " _headers_str)
message(STATUS "FCCAnalyses headers:\n   ${_headers_str}")

#--- Library ------------------------------------------------------------------
add_library(FCCAnalyses SHARED dummyLoader.cc
                               ${core_sources}
                               ${domain_sources}
                               ${fcchh_sources})

target_include_directories(FCCAnalyses PUBLIC
                           $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
                           $<INSTALL_INTERFACE:${INSTALL_INCLUDE_DIR}>
                           ${FASTJET_INCLUDE_DIRS}
                           ${DELPHES_INCLUDE_DIR}
                           ${DELPHES_EXTERNALS_INCLUDE_DIR}
                           ${DELPHES_EXTERNALS_TKCOV_INCLUDE_DIR}
)

# FastJet is linked before Delphes, which bundles its own copy of FastJet with
# exported symbols, so that the symbols of the real FastJet are found first.
target_link_libraries(FCCAnalyses PUBLIC
                      ROOT::Physics
                      ROOT::MathCore
                      ROOT::ROOTVecOps
                      ROOT::ROOTDataFrame
                      ROOT::TMVA
                      ROOT::TMVAUtils
                      podio::podio
                      podio::podioRootIO
                      podio::podioDataSource
                      EDM4HEP::edm4hep
                      EDM4HEP::edm4hepDict
                      EDM4HEP::utils
                      TBB::tbb
                      ${FASTJET_LIBRARIES}
                      ${DELPHES_LIBRARY}
                      gfortran # todo: why necessary?
)

# Prefer the RPATH over LD_LIBRARY_PATH, so that a different FastJet build
# (e.g. the copy bundled with Delphes) found earlier on the search path is not
# picked up. Bind own functions locally, so that the FastJet templates are not
# resolved into the copy bundled with Delphes.
target_link_options(FCCAnalyses PRIVATE -Wl,--disable-new-dtags -Wl,-Bsymbolic-functions)

if(WITH_DD4HEP)
  target_link_libraries(FCCAnalyses PUBLIC DD4hep::DDCore)
endif()

if(WITH_ONNX)
  target_link_libraries(FCCAnalyses PUBLIC nlohmann_json::nlohmann_json
                                           onnxruntime::onnxruntime)
endif()

if(WITH_ACTS)
  target_link_libraries(FCCAnalyses PUBLIC Acts::Core)
  target_compile_definitions(FCCAnalyses PRIVATE
                             "ACTS_VERSION_MAJOR=${Acts_VERSION_MAJOR}")
endif()

ROOT_GENERATE_DICTIONARY(G__FCCAnalyses
                         ${dict_headers}
                         MODULE FCCAnalyses
                         LINKDEF LinkDef.h
)

#--- Python helpers -----------------------------------------------------------
# Usable as e.g. "from analyzers.Jets.jetClusteringHelper import ..."
set(python_helpers
  FCCAnalyses/Jets/python/jetClusteringHelper.py
  FCCAnalyses/ML/python/TMVAHelper.py
)
if(WITH_ONNX)
  list(APPEND python_helpers FCCAnalyses/Jets/python/jetFlavourHelper.py)
endif()

foreach(_helper ${python_helpers})
  # FCCAnalyses/<Domain>/python/<file>.py -> analyzers/<Domain>/<file>.py
  string(REGEX REPLACE "^FCCAnalyses/(.*)/python/[^/]+$" "\\1" _domain
         ${_helper})
  get_filename_component(_name ${_helper} NAME)
  add_custom_command(TARGET FCCAnalyses POST_BUILD
                     COMMAND ${CMAKE_COMMAND} -E copy_if_different
                             ${CMAKE_CURRENT_SOURCE_DIR}/${_helper}
                             ${CMAKE_CURRENT_BINARY_DIR}/${_domain}/${_name})
  install(FILES ${_helper}
          DESTINATION ${CMAKE_INSTALL_PREFIX}/python/analyzers/${_domain})
endforeach()

#--- Installation -------------------------------------------------------------
install(TARGETS FCCAnalyses
    EXPORT FCCAnalysesTargets
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT bin
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT shlib
)

foreach(_header ${dict_headers} ${extra_headers})
  get_filename_component(_dir ${_header} DIRECTORY)
  install(FILES ${_header} DESTINATION "${INSTALL_INCLUDE_DIR}/${_dir}"
          COMPONENT dev)
endforeach()

install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/libFCCAnalyses.rootmap"
  "${CMAKE_CURRENT_BINARY_DIR}/libFCCAnalyses_rdict.pcm"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT dev)
