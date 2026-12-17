cmake_minimum_required(VERSION 3.15)
project(GeoRoute LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(GEOROUTE_HEADERS
  headers/CSVLoader.h
  headers/DynamicArray.h
  headers/GeoRoute.h
  headers/GeoRouteTypes.h
  headers/Graph.h
  headers/HashTable.h
  headers/MinHeap.h
  headers/RoadLinkedList.h
  headers/RouteStack.h
  headers/RoutingAlgorithms.h
  headers/TraversalQueue.h
)

add_executable(georoute main.cpp ${GEOROUTE_HEADERS})
add_executable(georoute_server server/GeoRouteServer.cpp ${GEOROUTE_HEADERS})
add_executable(algorithm_tests AlgorithmTests.cpp ${GEOROUTE_HEADERS})
add_executable(scenario_tests ScenarioTests.cpp ${GEOROUTE_HEADERS})
add_executable(structure_tests tests/StructureTests.cpp ${GEOROUTE_HEADERS})
add_executable(validation_tests tests/ValidationTests.cpp ${GEOROUTE_HEADERS})

if(WIN32)
  target_link_libraries(georoute_server PRIVATE ws2_32)
endif()

enable_testing()
add_test(NAME algorithm_tests COMMAND algorithm_tests)
add_test(NAME scenario_tests COMMAND scenario_tests)
add_test(NAME structure_tests COMMAND structure_tests)
add_test(NAME validation_tests COMMAND validation_tests)

set(GEOROUTE_TESTS
  algorithm_tests
  scenario_tests
  structure_tests
  validation_tests
)
set_tests_properties(${GEOROUTE_TESTS}
  PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
