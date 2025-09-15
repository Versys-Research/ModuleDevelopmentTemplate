# Advanced

## Logging

`Logger` is a lightweight singleton that uses smart pointers for automatic lifetime management. Call
`Logger::GetInstance().Log()` to record messages from anywhere in the codebase.

## Customizing Threads

The runtime defaults to one thread per module. On constrained devices you can override `VisionRT_Module::_ShouldStop`
or collapse modules into the same thread to reduce overhead.

## Microcontroller Considerations

The framework uses only `std::thread`, `std::shared_ptr`, and fixed‑width integers so it can run on single‑core
microcontrollers. Disable any heavy modules and build with optimizations for best results.

