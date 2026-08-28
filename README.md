# CFR-Validator: Layer 2 Iterative Refinement & Constraint Validation

According to PRD specification FINAL IMPLEMENTATION SPECIFICATION.

**Status:** Production Implementation  
**Layer:** 2  
**Upstream:** Layer 1 – Semantic Command Interpretation  
**Downstream:** Layer 3 – Guidance & Trajectory Generation

## Purpose

Layer 2 is a deterministic validation gate that receives the structured **Command Flight Representation (CFR)** produced by Layer 1 and determines whether the proposed mission/maneuver is:

- Sufficiently specified
- Feasible under the available aircraft/environment model
- Compliant with all applicable constraints

If validation succeeds, Layer 2 produces a **Validated Mission Plan (VMP)** for Layer 3.  
If validation fails, Layer 2 produces a structured rejection with audit trail.

## Core Invariant

> **Layer 3 shall receive a plan only after Layer 2 has successfully validated it.**
>
> There is no implicit bypass.

## What This Is

- ✓ A deterministic validation gate
- ✓ A short-horizon feasibility checker
- ✓ A constraint evaluation engine
- ✓ A bounded refinement engine
- ✓ A producer of a validated mission-plan contract
- ✓ An audit point between semantic interpretation and trajectory generation

## What This Is NOT

- ✗ An NLP system
- ✗ A replacement for Layer 1
- ✗ A trajectory optimizer
- ✗ A full aircraft flight-dynamics simulator
- ✗ A flight controller
- ✗ An actuator controller
- ✗ A replacement for PX4/ArduPilot
- ✗ A guarantee that the physical aircraft will exactly follow predicted trajectory

## Architecture

```
OPERATOR
   │
   ▼
┌──────────────────────────────────────────────────────────────────────────┐
│ LAYER 1                     │
│ Semantic Interpretation     │
│                             │
│ NL → intent + parameters    │
│       + constraints         │
│       + confidence          │
└──────────────────────────────┬──────────────────────────────┘
               │
               │ CFR
               ▼
┌──────────────────────────────────────────────────────────────────────────┐
│ LAYER 2                     │
│                             │
│ Input validation            │
│ State validation            │
│ Model validation            │
│ Simulation                  │
│ Constraint evaluation       │
│ Iterative refinement        │
│ Final validation            │
└──────────────────────────────┬──────────────────────────────┘
               │
        ┌──────┴──────┐
        │             │
        ▼             ▼
       VMP        Rejection
        │             │
        ▼             ▼
       L3            L1
```

## Design Principles

### Fail Closed

If Layer 2 cannot establish safety/feasibility because required information is missing, invalid, stale, or inconsistent, it must **not approve the candidate**.

### Deterministic

For identical inputs, configuration, aircraft model, and environment, Layer 2 produces the same validation result and refinement sequence within defined numerical tolerances.

### Intent Preserving

Refinement may alter execution parameters but must not silently alter the mission's semantic objective.

### Model-Aware

Layer 2 must never manufacture aircraft-performance information that was not supplied by the aircraft model/configuration.

## Build

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
make test
```

## Project Configuration Defaults

These are **system configuration values**, not universal aviation standards:

```json
{
  "confidence_threshold": 0.75,
  "max_state_age_ms": 500,
  "simulation_horizon_s": 10,
  "simulation_step_s": 1,
  "max_refinement_iterations": 5,
  "vmp_ttl_s": 30,
  "stall_speed_margin_factor": 1.15,
  "minimum_safe_altitude_ft_agl": 500,
  "max_positive_load_factor_g": 4.0
}
```

## Directory Structure

```
include/
  cfr_validator/
    types.hpp              - Core type definitions and schemas
    clock.hpp              - Time interface
    aircraft_model.hpp     - Aircraft capability and limit model
    environment_model.hpp  - Geofence, terrain, airspace model
    aircraft_state.hpp     - Vehicle state representation
    simulator.hpp          - Fast-forward kinematic simulator
    constraint_engine.hpp  - Constraint evaluation
    refinement_engine.hpp  - Candidate refinement logic
    vmp_builder.hpp        - Validated Mission Plan construction
    audit_logger.hpp       - Audit trail and structured logging
    validator.hpp          - Main CFR validator orchestrator
    config.hpp             - Configuration schema

src/
  CMakeLists.txt
  [Implementation files matching headers]

tests/
  CMakeLists.txt
  test_input_validation.cpp
  test_state_validation.cpp
  test_simulation.cpp
  test_constraints.cpp
  test_refinement.cpp
  test_geofence.cpp
  test_numerical_safety.cpp
  test_concurrency.cpp
  test_determinism.cpp
  test_performance.cpp
  test_integration.cpp
  fixtures/
    cfr_fixtures.hpp
    aircraft_model_fixtures.hpp
    state_fixtures.hpp
    environment_fixtures.hpp

examples/
  CMakeLists.txt
  basic_validation.cpp
  refinement_walkthrough.cpp

docs/
  SCHEMAS.md             - CFR, VMP, rejection schemas
  INTERFACES.md          - Public API documentation
  CONFIGURATION.md       - Configuration guide
  AIRCRAFT_MODEL.md      - Aircraft model requirements
  REFINEMENT_RULES.md    - Refinement rule specification
  ASSUMPTIONS.md         - Implementation assumptions
  LIMITATIONS.md         - Known limitations
```

## Implementation Status

See `IMPLEMENTATION.md` for detailed progress tracking.

## License

See LICENSE file.
