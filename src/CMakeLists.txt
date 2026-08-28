add_library(cfr_validator_impl
    types.cpp
    clock.cpp
    validator.cpp
    simulator.cpp
    constraint_engine.cpp
    refinement_engine.cpp
    aircraft_state_validator.cpp
    vmp_builder.cpp
    audit_logger.cpp
)

target_include_directories(cfr_validator_impl PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(cfr_validator_impl PUBLIC
    cfr_validator
)

target_compile_features(cfr_validator_impl PRIVATE cxx_std_20)
