/**
 * @file validator.hpp
 * @brief Main CFR validation orchestrator
 * 
 * This is the primary public interface to Layer 2.
 * It orchestrates the complete validation pipeline:
 * 1. CFR ingestion and schema validation
 * 2. Confidence and completeness checks
 * 3. State and model validation
 * 4. Fast-forward simulation
 * 5. Constraint evaluation
 * 6. Iterative refinement (if needed)
 * 7. Final decision (VMP or rejection)
 * 8. Audit logging
 */

#pragma once

#include "types.hpp"
#include "clock.hpp"

#include <memory>
#include <vector>
#include <optional>
#include <variant>

namespace cfr_validator {

// Forward declarations
class AircraftStateValidator;
class Simulator;
class ConstraintEngine;
class RefinementEngine;
class VMPBuilder;
class AuditLogger;
struct EnvironmentModel;

/**
 * @brief Main CFR Validator
 * 
 * Coordinates all validation stages and produces either a VMP or rejection.
 * 
 * Invariant: No VMP is emitted unless the candidate has successfully passed
 *            every applicable mandatory validation stage.
 * 
 * Thread-safe: Each validation request is independently executable.
 *              No request-specific mutable state leaks between concurrent requests.
 */
class CFRValidator {
public:
    /**
     * @brief Constructor
     * @param config Layer 2 configuration
     * @param aircraft_model Aircraft capability model
     * @param env_model Environment model (geofences, terrain, etc.)
     * @param clock Time interface (defaults to SystemClock)
     * @param logger Audit logger (optional)
     * 
     * @throws std::invalid_argument if config or models are invalid
     */
    CFRValidator(
        const Layer2Config& config,
        std::shared_ptr<const AircraftModel> aircraft_model,
        std::shared_ptr<const EnvironmentModel> env_model,
        std::shared_ptr<Clock> clock = nullptr,
        std::shared_ptr<AuditLogger> logger = nullptr
    );
    
    ~CFRValidator();
    
    /**
     * @brief Validate a Command Flight Representation
     * 
     * This is the main entry point. It orchestrates the full validation pipeline:
     * 1. Schema validation of CFR
     * 2. Confidence gate
     * 3. Semantic completeness validation
     * 4. Aircraft state validation and freshness check
     * 5. Aircraft model validation
     * 6. Environment validation
     * 7. Candidate construction from CFR
     * 8. Fast-forward simulation
     * 9. Constraint evaluation
     * 10. Iterative refinement if needed
     * 11. Final validation
     * 12. VMP or rejection production
     * 
     * @param cfr Command Flight Representation from Layer 1
     * @param state Current aircraft state
     * @return Variant containing either ValidatedMissionPlan or ValidationRejection
     * 
     * @throws std::invalid_argument if CFR or state is fundamentally malformed
     * 
     * Note: Some validation failures produce rejections, not exceptions.
     *       Only parse errors or missing critical dependencies throw.
     * 
     * CRITICAL INVARIANT:
     * If ValidatedMissionPlan is returned, it has passed EVERY mandatory check.
     * If ValidationRejection is returned, validation failed at some stage.
     * Both outcomes are valid; never return nullptr or undefined state.
     */
    std::variant<ValidatedMissionPlan, ValidationRejection> validate(
        const CommandFlightRepresentation& cfr,
        const AircraftState& state
    );
    
private:
    // Configuration
    Layer2Config config_;
    
    // Dependencies
    std::shared_ptr<const AircraftModel> aircraft_model_;
    std::shared_ptr<const EnvironmentModel> env_model_;
    std::shared_ptr<Clock> clock_;
    std::shared_ptr<AuditLogger> logger_;
    
    // Working components
    std::unique_ptr<AircraftStateValidator> state_validator_;
    std::unique_ptr<Simulator> simulator_;
    std::unique_ptr<ConstraintEngine> constraint_engine_;
    std::unique_ptr<RefinementEngine> refinement_engine_;
    std::unique_ptr<VMPBuilder> vmp_builder_;
    
    // Internal context for a single validation request
    struct ValidationContext {
        CommandFlightRepresentation cfr;
        CommandFlightRepresentation refined_cfr;  // May differ after refinement
        AircraftState state;
        std::vector<ConstraintResult> constraint_results;
        std::vector<RefinementIteration> refinement_history;
        std::vector<TrajectoryPoint> predicted_trajectory;
        std::uint64_t validation_start_time_ms;
    };
    
    // ========================================================================
    // VALIDATION PIPELINE STAGES
    // ========================================================================
    
    /**
     * @brief FR-01: Validate CFR schema and structure
     * @return Rejection if invalid, nullopt if valid
     */
    std::optional<ValidationRejection> validate_cfr_schema(
        const CommandFlightRepresentation& cfr
    );
    
    /**
     * @brief FR-02: Validate Layer 1 confidence
     * @return Rejection if below threshold or clarification needed, nullopt if valid
     */
    std::optional<ValidationRejection> validate_confidence_gate(
        const CommandFlightRepresentation& cfr
    );
    
    /**
     * @brief FR-03: Validate semantic completeness
     * @return Rejection if required parameters missing, nullopt if valid
     */
    std::optional<ValidationRejection> validate_semantic_completeness(
        const CommandFlightRepresentation& cfr
    );
    
    /**
     * @brief FR-05: Validate aircraft state values
     * @return Rejection if state invalid, nullopt if valid
     */
    std::optional<ValidationRejection> validate_aircraft_state(
        const AircraftState& state
    );
    
    /**
     * @brief FR-06: Validate state freshness
     * @return Rejection if state too old, nullopt if fresh enough
     */
    std::optional<ValidationRejection> validate_state_freshness(
        const AircraftState& state
    );
    
    /**
     * @brief FR-07: Validate aircraft model contains required data
     * @return Rejection if model incomplete, nullopt if valid
     */
    std::optional<ValidationRejection> validate_aircraft_model(
        const CommandFlightRepresentation& cfr
    );
    
    /**
     * @brief FR-08: Validate environment model contains required data
     * @return Rejection if environment invalid, nullopt if valid
     */
    std::optional<ValidationRejection> validate_environment(
        const CommandFlightRepresentation& cfr
    );
    
    // ========================================================================
    // CORE VALIDATION LOGIC
    // ========================================================================
    
    /**
     * @brief FR-09..FR-24: Run simulation and constraint evaluation
     * @return Rejection only if unrecoverable simulation failure
     */
    std::optional<ValidationRejection> run_simulation_and_constraints(
        ValidationContext& context
    );
    
    /**
     * @brief FR-25..FR-30: Run iterative refinement loop
     * @return Rejection if refinement exhausted or cycle detected, nullopt if success
     */
    std::optional<ValidationRejection> run_refinement_loop(
        ValidationContext& context
    );
    
    // ========================================================================
    // AUDIT AND LOGGING
    // ========================================================================
    
    /**
     * @brief Log validation start
     * @param cfr The CFR being validated
     */
    void log_validation_start(const CommandFlightRepresentation& cfr);
    
    /**
     * @brief Log validation decision
     * @param context Validation context
     * @param vmp VMP if approved (nullptr if rejected)
     * @param rejection Rejection if rejected (nullptr if approved)
     */
    void log_validation_decision(
        const ValidationContext& context,
        const ValidatedMissionPlan* vmp,
        const ValidationRejection* rejection
    );
};

} // namespace cfr_validator
