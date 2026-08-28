# Layer 2 Validator - Unit Tests
#
# Test coverage matrix:
# - Input validation (CFR schema, types, ranges)
# - State validation (freshness, completeness, numerical safety)
# - Simulation (straight flight, climb, descent, turn, energy)
# - Constraints (stall, airspeed, altitude, load factor, geofence)
# - Refinement (single iteration, multiple iterations, cycles, limits)
# - Numerical safety (NaN, Infinity, divergence)
# - Concurrency (independent requests)
# - Determinism (identical inputs → identical outputs)
# - Performance (latency benchmarks)

add_executable(cfr_validator_tests
    test_types_validation.cpp
    test_state_validation.cpp
    test_clock.cpp
)

target_link_libraries(cfr_validator_tests
    cfr_validator_impl
    GTest::gtest
    GTest::gtest_main
)

target_compile_features(cfr_validator_tests PRIVATE cxx_std_20)

add_test(NAME CFRValidatorUnitTests COMMAND cfr_validator_tests)
