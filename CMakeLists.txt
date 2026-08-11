cmake_minimum_required(VERSION 3.20)

project(
  regime_stat_arb
  VERSION 0.1.0
  DESCRIPTION "Regime-aware statistical arbitrage research pipeline"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(
  rsa_core
  src/backtest/backtester.cpp
  src/data/csv_reader.cpp
  src/data/price_matrix.cpp
  src/diagnostics/residual_diagnostics.cpp
  src/math/ols.cpp
  src/math/statistics.cpp
  src/regime/rule_based_regime_model.cpp
  src/signals/zscore_pair_signal.cpp
)

target_include_directories(rsa_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
  target_compile_options(rsa_core PRIVATE /W4 /permissive-)
else()
  target_compile_options(rsa_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(regime_stat_arb src/main.cpp)
target_link_libraries(regime_stat_arb PRIVATE rsa_core)

include(CTest)

if(BUILD_TESTING)
  add_executable(rsa_tests tests/test_core.cpp)
  target_link_libraries(rsa_tests PRIVATE rsa_core)
  target_compile_definitions(
    rsa_tests
    PRIVATE RSA_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  )
  add_test(NAME core COMMAND rsa_tests)
endif()
