find_catch_instance()

# The unittests are a bit better and they are labeled so we can put together a
# list of labels that we want to ignore
set(filter_tests "")

list(APPEND unittest_src unittest.cpp
                         HeavyFlavour.cpp
                         MCParticle.cpp
                         Tracks.cpp
                         Vertexing.cpp
                         algorithms.cpp
                         ReconstructedParticle.cpp
)

if(WITH_PODIO_DATASOURCE)
  list(APPEND unittest_src JetClusteringUtilsSource.cpp
                           ReconstructedParticleSource.cpp
  )
endif()

add_executable(unittest ${unittest_src})
add_dependencies(unittest FCCAnalyses)
target_link_libraries(unittest PRIVATE Catch2::Catch2WithMain
                               PUBLIC FCCAnalyses)
target_compile_definitions(unittest PUBLIC "-DTEST_INPUT_DATA_DIR=${TEST_INPUT_DATA_DIR}")
include(Catch)
catch_discover_tests(unittest
    WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
    TEST_PREFIX "UT_" # make it possible to filter easily with -R ^UT
    TEST_SPEC ${filter_tests} # discover only tests that are known to not fail
    TEST_DL_PATHS $<TARGET_FILE_DIR:FCCAnalyses> # Path to the current FCCAnalyses shared library
)

if(WITH_ONNX)
  add_executable(onnxruntime-unittest onnxtest.cpp)
  target_link_libraries(onnxruntime-unittest PRIVATE Catch2::Catch2WithMain
                                             PUBLIC FCCAnalyses)
  target_compile_definitions(onnxruntime-unittest PUBLIC
                             "-DTEST_INPUT_DATA_DIR=${TEST_INPUT_DATA_DIR}")
  catch_discover_tests(onnxruntime-unittest
      WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
      TEST_PREFIX "UT_"
      TEST_SPEC ${filter_tests}
      TEST_DL_PATHS $<TARGET_FILE_DIR:FCCAnalyses>
  )
endif()
