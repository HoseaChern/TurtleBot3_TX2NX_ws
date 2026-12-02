# TurtleBot3 TX2 NX Development Environment

[中文](README.md)

A semantic-driven autonomous exploration and event-driven adaptive inspection system for resource-constrained platforms, running on TurtleBot3 + Jetson TX2 NX. The PC handles coding and training; the NX handles native build and inference.

## Status

Milestone M1 (environment and toolchain) is complete. Verified: Jazzy container on NX kernel 4.9.337, GPU passthrough (SM 6.2), in-container compilation and linking against TensorRT 8.2, ONNX-to-engine conversion and inference.

## Platform

| Device | Role | Key versions |
| --- | --- | --- |
| PC | Coding and training | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | Build and inference | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

Point-to-point gigabit link `192.168.60.0/24`; source and models are synced with `rsync` over SSH.

## Repository map

```text
TurtleBot3_TX2NX_ws/
├── docs/           design, reproduction, experiments, troubleshooting, references
├── docker/         image definitions (jazzy_minimal, cuda_test)
├── experiments/    archived experiment logs
├── models/         ONNX and TensorRT engines
├── scripts/        export, self-check and sync scripts
└── src/            ROS 2 packages
```

## Documentation

- `docs/index.md`: reading path and document conventions.
- `docs/design.md`: research positioning, architecture and rationale.
- `docs/reproduction.md`: environment setup, build and experiment commands.
- `docs/experiments.md`: measured values and deviations.
- `docs/troubleshooting.md`: faults and diagnosis.
- `docs/references.md`: references.
- `docs/literature.md`: per-paper methods and reusable metrics.

## Quick check

Build the image on the NX and confirm TensorRT is visible:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker build -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile .
docker run --rm jazzy_minimal:arm64 ldconfig -p | grep nvinfer
```

Full steps are in `docs/reproduction.md`.

## License

This project is licensed under the Apache License 2.0, see `LICENSE`.
