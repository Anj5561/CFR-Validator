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

## License

See LICENSE file.
