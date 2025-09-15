# Setup

The VisionRT repository uses CMake and requires a C++17 compiler.

## Build

```bash
cmake -S . -B build
cmake --build build
```

The resulting executable in `build` demonstrates module registration and data sharing.

## Run

From the `build` directory, execute the sample application:

```bash
./VisionRT
```

The sample spawns two modules that exchange an integer resource and publish values to the workspace.

