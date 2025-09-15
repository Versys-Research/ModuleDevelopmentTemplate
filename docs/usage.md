# Usage

## Creating the Runtime

```cpp
auto rt = std::make_unique<VisionRT>();
```

## Registering Modules

Modules derive from `VisionRT_Module` and are registered through the templated factory:

```cpp
auto mod = rt->CreateModule<MyModule>("MyModule", "v1.0");
```

The runtime starts each module on its own thread when `Start()` is invoked.

## Sharing Resources

Resources are named `std::shared_ptr` instances stored in the registry:

```cpp
auto camera = rt->CreateResource<CameraConfig>("camera");
rt->WaitForResource<CameraConfig>("camera");
```

`VisionRT_Module` exposes helpers like `GetResource<T>` and `PublishToWorkspace` to simplify access from inside a module.

## Workspace Data

Modules may publish arbitrary values to the workspace and other modules can subscribe:

```cpp
SubscribeToWorkspace<int>("counter", [](int value) {
    // react to update
});
```

