# Architecture

VisionRT is composed of a small set of building blocks:

- **VisionRT** – central manager responsible for module lifetime and data exchange.
- **Module** – user defined worker deriving from `VisionRT_Module` and implementing `Setup`, `Loop`, and `Exit`.
- **Resource Registry** – typed store of shared `std::shared_ptr` objects that modules can wait on or observe.
- **Workspace** – key/value channel for transient data notifications.
- **Event System** – modules may subscribe to resource or workspace updates using callbacks.

Each module runs on its own thread managed by the runtime. The design favors explicit ownership through smart
pointers and avoids global state so that it can scale down to single‑core microcontrollers.

