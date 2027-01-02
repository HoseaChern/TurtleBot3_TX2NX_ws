# TurtleBot3 TX2 NX Development Environment

[中文](README.md)

Development baseline for TurtleBot3 and Jetson TX2 NX. The PC handles coding and training; the NX handles native build and inference. Milestones M1 to M3 cover the runtime and TensorRT toolchain, D435 and RPLIDAR data streams, and the YOLOv8n semantic detection node.

The current scope stops at the perception layer. Chassis motion control, localization and mapping, semantic mapping, autonomous exploration, inspection planning and navigation, and dynamic obstacle handling in the final goal are not implemented. See Section 1.2 of `docs/design.md` for the gap.

## Status

| Milestone | Status | Evidence |
| --- | --- | --- |
| M1 environment and toolchain baseline | Complete | `docs/M1/experiments.md` |
| M2 sensor hardware interfaces | Complete | `docs/M2/experiments.md` |
| M3 semantic detection node | Complete | `docs/M3/experiments.md` |

## Platform

| Device | Role | Key versions |
| --- | --- | --- |
| PC | Coding and training | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | Build and inference | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

Point-to-point gigabit link `192.168.60.0/24`; source and models are synced with `rsync` over SSH.

## Repository map

```text
TurtleBot3_TX2NX_ws/
├── docs/           design, per-milestone reproduction, experiments, troubleshooting, references
├── docker/         image definitions (jazzy_minimal, cuda_test)
├── experiments/    temporary run/ outputs and archived logs/
├── models/         ONNX model; TensorRT engine is generated locally on the NX
├── scripts/        export, sample capture and self-check scripts
└── src/            ROS 2 packages (minimal_test, semantic_detector)
```

## Documentation

See `docs/index.md` for reading order. Entry points:

- `docs/design.md`: goals, scope, models and criteria.
- `docs/M<number>/reproduction.md`: per-milestone reproduction steps; M1 also has `revalidation.md`.
- `docs/M<number>/experiments.md`: measured results, deviations and log index.
- `docs/M4/reproduction.md`: M4 simulation foundation reproduction.
- `docs/M5/reproduction.md` to `docs/M9/reproduction.md`: later-stage reproductions; see Section 5 of `docs/design.md` for the complete plan.
- `docs/troubleshooting.md`, `docs/references.md`: faults and references.

## Shortest reproduction path

On an environment with M1 to M3 already deployed, run in dependency order:

1. Follow `docs/M1/revalidation.md` to validate the M1 environment, then run the temporary image cleanup in Section 5.2.
2. Follow Section M2.5 of `docs/M2/reproduction.md` to validate sensor streams and capture samples, then run the cleanup in Section M2.6.
3. Follow Sections M3.3 and M3.4 of `docs/M3/reproduction.md` to build the detector and run the joint experiment; run the cleanup in Section M3.6 if the image was rebuilt.

For first-time deployment, start with `docs/M1/reproduction.md`, then follow the M2 and M3 reproduction steps in order.

## License

This project is licensed under the Apache License 2.0, see `LICENSE`.
