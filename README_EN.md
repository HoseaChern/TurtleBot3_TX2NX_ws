# TurtleBot3 TX2 NX Development Environment

[中文](README.md)

Development and validation baseline for TurtleBot3 + Jetson TX2 NX: environment and toolchain, sensor hardware interfaces and the semantic detection node. The PC handles coding and training; the NX handles native build and inference.

## Status

Milestone M1 (environment and toolchain baseline) is complete with validation logs archived under the new log convention: the Jazzy container, GPU passthrough, TensorRT 8.2 compilation and linking, ONNX-to-engine conversion and inference all passed. See `docs/M1/experiments.md`. M2 image build and D435/RPLIDAR stream and visualization validations are complete; the M3 semantic detection node is built and validated for node startup, detection topic, field parsing, detection rate and annotated image.

## Platform

| Device | Role | Key versions |
| --- | --- | --- |
| PC | Coding and training | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | Build and inference | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

Point-to-point gigabit link `192.168.60.0/24`; source and models are synced with `rsync` over SSH.

## Repository map

```text
TurtleBot3_TX2NX_ws/
├── docs/           design, per-milestone reproduction and experiments, troubleshooting, references
├── docker/         image definitions (jazzy_minimal, cuda_test)
├── experiments/    temporary run/ outputs and archived logs/
├── models/         ONNX and TensorRT engines
├── scripts/        export and self-check scripts
└── src/            ROS 2 packages
```

## Documentation

- `docs/index.md`: reading path and document conventions.
- `docs/design.md`: research positioning, architecture and design rationale.
- `docs/M1/reproduction.md`: M1 material preparation, first-time deployment and build commands, including overwriting operations.
- `docs/M1/revalidation.md`: M1 repeated validation, prerequisite recovery and validation commands.
- `docs/M2/reproduction.md`: M2 host and sensor hardware external interface plan and reproduction steps.
- `docs/M2/experiments.md`: M2 measured results and log index.
- `docs/M3/reproduction.md`: M3 semantic detection node interface, build and experiment plan.
- `docs/M3/experiments.md`: M3 detection node measured results and log index.
- `docs/M1/experiments.md`: M1 measured values and log index.
- `docs/troubleshooting.md`: faults and diagnosis.
- `docs/references.md`: hardware reference material.

## Quick check

After completing the first-time deployment in `docs/M1/reproduction.md`, run the validations in `docs/M1/revalidation.md` to confirm the image and TensorRT are available. Full steps are in both documents.

## License

This project is licensed under the Apache License 2.0, see `LICENSE`.
