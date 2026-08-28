#include "cfr_validator/validator.hpp"
#include <uuid/uuid.h>

namespace cfr_validator {

CFRValidator::CFRValidator(
    const Layer2Config& config,
    std::shared_ptr<const AircraftModel> aircraft_model,
    std::shared_ptr<const EnvironmentModel> env_model,
    std::shared_ptr<Clock> clock,
    std::shared_ptr<AuditLogger> logger
) : config_(config),
    aircraft_model_(aircraft_model),
    env_model_(env_model),
    clock_(clock ? clock : make_system_clock()),
    logger_(logger) {
    
    config_.validate();
    if (!aircraft_model_) {
        throw std::invalid_argument("aircraft_model cannot be null");
    }
    if (!env_model_) {
        throw std::invalid_argument("env_model cannot be null");
    }
}

CFRValidator::~CFRValidator() = default;

std::variant<ValidatedMissionPlan, ValidationRejection> CFRValidator::validate(
    const CommandFlightRepresentation& cfr,
    const AircraftState& state
) {
    ValidationContext context;
    context.cfr = cfr;
    context.refined_cfr = cfr;
    context.state = state;
    context.validation_start_time_ms = clock_->now_ms();
    
    log_validation_start(cfr);
    
    // FR-01: CFR Schema Validation
    if (auto rejection = validate_cfr_schema(cfr)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-02: Confidence Gate
    if (auto rejection = validate_confidence_gate(cfr)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-03: Semantic Completeness
    if (auto rejection = validate_semantic_completeness(cfr)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-05: Aircraft State Validation
    if (auto rejection = validate_aircraft_state(state)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-06: State Freshness
    if (auto rejection = validate_state_freshness(state)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-07: Aircraft Model Validation
    if (auto rejection = validate_aircraft_model(cfr)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-08: Environment Validation
    if (auto rejection = validate_environment(cfr)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-09..FR-24: Simulation and Constraint Evaluation
    if (auto rejection = run_simulation_and_constraints(context)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // FR-25..FR-30: Iterative Refinement (if violations exist)
    if (auto rejection = run_refinement_loop(context)) {
        log_validation_decision(context, nullptr, &rejection.value());
        return rejection.value();
    }
    
    // All checks passed - produce VMP
    ValidatedMissionPlan vmp;
    vmp.vmp_id = "vmp-" + std::to_string(clock_->now_ms());
    vmp.command_id = cfr.command_id;
    vmp.schema_version = "2.0.0";
    vmp.aircraft_model_version = aircraft_model_->model_version;
    vmp.original_cfr = cfr;
    vmp.validated_cfr = context.refined_cfr;
    vmp.predicted_trajectory = context.predicted_trajectory;
    vmp.constraint_results = context.constraint_results;
    vmp.refinement_history = context.refinement_history;
    vmp.aircraft_state_timestamp_ms = state.timestamp_ms;
    vmp.vmp_created_at_ms = clock_->now_ms();
    vmp.vmp_expires_at_ms = vmp.vmp_created_at_ms + (config_.vmp_ttl_s * 1000);
    
    log_validation_decision(context, &vmp, nullptr);
    return vmp;
}

std::optional<ValidationRejection> CFRValidator::validate_cfr_schema(const CommandFlightRepresentation& cfr) {
    try {
        cfr.validate();
        return std::nullopt;
    } catch (const std::exception& e) {
        ValidationRejection rejection;
        rejection.command_id = cfr.command_id;
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "CFR_SCHEMA_INVALID";
        rejection.reason_text = e.what();
        rejection.failed_stage = "schema_validation";
        return rejection;
    }
}

std::optional<ValidationRejection> CFRValidator::validate_confidence_gate(const CommandFlightRepresentation& cfr) {
    if (cfr.confidence < config_.confidence_threshold) {
        ValidationRejection rejection;
        rejection.command_id = cfr.command_id;
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "CONFIDENCE_BELOW_THRESHOLD";
        rejection.reason_text = "Confidence " + std::to_string(cfr.confidence) + " < threshold " + std::to_string(config_.confidence_threshold);
        rejection.failed_stage = "confidence_gate";
        return rejection;
    }
    return std::nullopt;
}

std::optional<ValidationRejection> CFRValidator::validate_semantic_completeness(const CommandFlightRepresentation& cfr) {
    // Check for required parameters based on mission intent
    if (cfr.parameters.empty()) {
        ValidationRejection rejection;
        rejection.command_id = cfr.command_id;
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "MISSING_MISSION_PARAMETERS";
        rejection.reason_text = "Mission parameters are required but empty";
        rejection.failed_stage = "semantic_completeness";
        return rejection;
    }
    return std::nullopt;
}

std::optional<ValidationRejection> CFRValidator::validate_aircraft_state(const AircraftState& state) {
    try {
        state.validate();
        return std::nullopt;
    } catch (const std::exception& e) {
        ValidationRejection rejection;
        rejection.command_id = "unknown";
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "INVALID_AIRCRAFT_STATE";
        rejection.reason_text = e.what();
        rejection.failed_stage = "state_validation";
        return rejection;
    }
}

std::optional<ValidationRejection> CFRValidator::validate_state_freshness(const AircraftState& state) {
    std::uint64_t state_age_ms = clock_->now_ms() - state.timestamp_ms;
    if (state_age_ms > config_.max_state_age_ms) {
        ValidationRejection rejection;
        rejection.command_id = "unknown";
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "STATE_TOO_OLD";
        rejection.reason_text = "State age " + std::to_string(state_age_ms) + "ms exceeds max " + std::to_string(config_.max_state_age_ms) + "ms";
        rejection.failed_stage = "state_freshness";
        return rejection;
    }
    return std::nullopt;
}

std::optional<ValidationRejection> CFRValidator::validate_aircraft_model(const CommandFlightRepresentation& cfr) {
    try {
        aircraft_model_->validate_for_constraints(cfr.constraints);
        return std::nullopt;
    } catch (const std::exception& e) {
        ValidationRejection rejection;
        rejection.command_id = cfr.command_id;
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "AIRCRAFT_MODEL_INCOMPLETE";
        rejection.reason_text = e.what();
        rejection.failed_stage = "aircraft_model_validation";
        return rejection;
    }
}

std::optional<ValidationRejection> CFRValidator::validate_environment(const CommandFlightRepresentation& cfr) {
    if (!env_model_) {
        ValidationRejection rejection;
        rejection.command_id = cfr.command_id;
        rejection.rejected_at_ms = clock_->now_ms();
        rejection.reason_code = "ENVIRONMENT_MODEL_MISSING";
        rejection.reason_text = "Environment model not provided";
        rejection.failed_stage = "environment_validation";
        return rejection;
    }
    return std::nullopt;
}

std::optional<ValidationRejection> CFRValidator::run_simulation_and_constraints(ValidationContext& context) {
    // Placeholder: simulation and constraint evaluation would occur here
    return std::nullopt;
}

std::optional<ValidationRejection> CFRValidator::run_refinement_loop(ValidationContext& context) {
    // Placeholder: refinement logic would occur here
    return std::nullopt;
}

void CFRValidator::log_validation_start(const CommandFlightRepresentation& cfr) {
    if (logger_) {
        // Log validation start
    }
}

void CFRValidator::log_validation_decision(
    const ValidationContext& context,
    const ValidatedMissionPlan* vmp,
    const ValidationRejection* rejection
) {
    if (logger_) {
        // Log validation decision
    }
}

std::shared_ptr<Clock> make_system_clock();

} // namespace cfr_validator
