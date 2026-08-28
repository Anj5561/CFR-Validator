#include <gtest/gtest.h>
#include "cfr_validator/types.hpp"

using namespace cfr_validator;

TEST(TypesValidation, PositionValidation_ValidPosition) {
    Position pos{37.7749, -122.4194, 100.0};
    EXPECT_NO_THROW(pos.validate());
}

TEST(TypesValidation, PositionValidation_LatitudeOutOfRange) {
    Position pos{91.0, -122.0, 100.0};
    EXPECT_THROW(pos.validate(), std::invalid_argument);
}

TEST(TypesValidation, PositionValidation_LongitudeOutOfRange) {
    Position pos{37.0, 181.0, 100.0};
    EXPECT_THROW(pos.validate(), std::invalid_argument);
}

TEST(TypesValidation, PositionValidation_NaNLatitude) {
    Position pos{std::nan(""), -122.0, 100.0};
    EXPECT_THROW(pos.validate(), std::invalid_argument);
}

TEST(TypesValidation, VelocityValidation_ValidVelocity) {
    Velocity vel{5.0, 3.0, -1.0};
    EXPECT_NO_THROW(vel.validate());
}

TEST(TypesValidation, VelocityValidation_NaNEast) {
    Velocity vel{std::nan(""), 3.0, -1.0};
    EXPECT_THROW(vel.validate(), std::invalid_argument);
}

TEST(TypesValidation, VelocityGroundSpeed) {
    Velocity vel{3.0, 4.0, -1.0};
    EXPECT_DOUBLE_EQ(vel.ground_speed(), 5.0);
}

TEST(TypesValidation, AircraftStateValidation_ValidState) {
    AircraftState state;
    state.position = {37.0, -122.0, 100.0};
    state.velocity = {5.0, 3.0, -1.0};
    state.heading = 45.0;
    state.pitch = 5.0;
    state.roll = 0.0;
    state.airspeed = 20.0;
    state.altitude_agl = 100.0;
    state.altitude_amsl = 500.0;
    state.vertical_velocity = -1.0;
    state.fuel_remaining_percent = 85.0;
    state.energy_state = 0.9;
    state.is_valid = true;
    state.position_valid = true;
    state.velocity_valid = true;
    state.airspeed_valid = true;
    state.timestamp_ms = 1000000;
    
    EXPECT_NO_THROW(state.validate());
}

TEST(TypesValidation, AircraftStateValidation_InvalidFlag) {
    AircraftState state;
    state.is_valid = false;
    
    EXPECT_THROW(state.validate(), std::invalid_argument);
}

TEST(TypesValidation, CommandFlightRepresentation_ValidCFR) {
    CommandFlightRepresentation cfr;
    cfr.schema_version = "1.0";
    cfr.command_id = "cmd-123";
    cfr.intent = "climb to 5000 feet";
    cfr.mission_phase = MissionPhase::CLIMB;
    cfr.confidence = 0.95;
    cfr.clarification_needed = false;
    cfr.parameters = json::object();
    
    EXPECT_NO_THROW(cfr.validate());
}

TEST(TypesValidation, CommandFlightRepresentation_LowConfidence) {
    CommandFlightRepresentation cfr;
    cfr.schema_version = "1.0";
    cfr.command_id = "cmd-123";
    cfr.intent = "climb to 5000 feet";
    cfr.confidence = 0.5;
    cfr.clarification_needed = false;
    cfr.parameters = json::object();
    
    EXPECT_NO_THROW(cfr.validate());  // Validation doesn't check threshold
}

TEST(TypesValidation, CommandFlightRepresentation_ClarificationNeeded) {
    CommandFlightRepresentation cfr;
    cfr.schema_version = "1.0";
    cfr.command_id = "cmd-123";
    cfr.intent = "climb to 5000 feet";
    cfr.confidence = 0.95;
    cfr.clarification_needed = true;  // Layer 1 needs clarification
    cfr.parameters = json::object();
    
    EXPECT_THROW(cfr.validate(), std::invalid_argument);
}

TEST(TypesValidation, Layer2Config_ValidConfiguration) {
    Layer2Config config;
    config.confidence_threshold = 0.75;
    config.max_state_age_ms = 500;
    config.simulation_horizon_s = 10;
    config.simulation_step_s = 1;
    config.max_refinement_iterations = 5;
    config.vmp_ttl_s = 30;
    config.stall_speed_margin_factor = 1.15;
    config.minimum_safe_altitude_ft_agl = 500.0;
    config.max_positive_load_factor_g = 4.0;
    
    EXPECT_NO_THROW(config.validate());
}

TEST(TypesValidation, Layer2Config_SimulationStepExceedsHorizon) {
    Layer2Config config;
    config.confidence_threshold = 0.75;
    config.max_state_age_ms = 500;
    config.simulation_horizon_s = 5;
    config.simulation_step_s = 10;  // Exceeds horizon
    config.max_refinement_iterations = 5;
    config.vmp_ttl_s = 30;
    config.stall_speed_margin_factor = 1.15;
    config.minimum_safe_altitude_ft_agl = 500.0;
    config.max_positive_load_factor_g = 4.0;
    
    EXPECT_THROW(config.validate(), std::invalid_argument);
}

TEST(TypesValidation, ConstraintResult_PassedConstraint) {
    ConstraintResult result;
    result.constraint_id = "stall_margin";
    result.status = ConstraintStatus::PASS;
    result.actual_value = 25.0;
    result.limit_value = 15.0;
    result.margin = 10.0;
    
    EXPECT_TRUE(result.passed());
}

TEST(TypesValidation, ConstraintResult_FailedConstraint) {
    ConstraintResult result;
    result.constraint_id = "max_airspeed";
    result.status = ConstraintStatus::FAIL;
    result.actual_value = 120.0;
    result.limit_value = 100.0;
    result.margin = 20.0;
    
    EXPECT_FALSE(result.passed());
}
