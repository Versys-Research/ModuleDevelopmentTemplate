# VisionRT Module Development Template

VisionRT is a lightweight C++ framework for orchestrating modular run‑time "workers" and sharing data between them.  It is designed with type safety and small memory footprints in mind so it can scale from desktop applications down to single‑core microcontrollers.

Full framework documentation lives in the [`docs`](docs/README.md) folder and covers setup, architecture, and advanced usage.

## Architecture

VisionRT groups functionality into the following concepts:

| Concept   | Description |
|-----------|-------------|
| **Module** | A worker object deriving from `VisionRT_Module` that implements `Setup`, `Loop`, and `Exit`.  Modules are executed in their own threads and managed by the `VisionRT` runtime. |
| **Resource registry** | Named objects shared between modules.  Resources are stored as typed `std::shared_ptr`s. |
| **Workspace** | A key/value store for transient data produced by modules.  Subscribers can listen for updates. |

The runtime also exposes an event system for waiting on or subscribing to resource and workspace updates.

## Getting Started

```bash
cmake -S . -B build
cmake --build build
```

Run the sample application produced in the `build` directory to see VisionRT in action.

## Registering Modules and Resources

The `VisionRT` manager provides factory helpers that construct and register components in one call:

```cpp
auto rt = std::make_unique<VisionRT>();

// Create modules
auto modA = rt->CreateModule<ModuleA>("ModuleA", "v1.0");
auto modB = rt->CreateModule<ModuleB>("ModuleB", "v1.0");

// Register a resource in-place
auto input = rt->CreateResource<SimpleResource>("input");
input->loadFromHardware();
```

Modules can request these resources or publish data to the workspace using the typed helper methods defined on `VisionRT_Module`.

## Module Lifecycle

Derived modules implement three methods:

```cpp
class MyModule : public VisionRT_Module {
  bool Setup() override;   // Called once before the loop
  bool Loop() override;    // Repeated until _ShouldStop() is true
  void Exit() override;    // Cleanup
};
```

The runtime controls the threads and exposes APIs for invoking, pausing, resuming, and terminating modules.

## License

This template is provided for demonstration purposes without any specific license terms.

