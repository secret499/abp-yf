# Local developer build

This source variant adds the opt-in CMake flag `YFAD_LOCAL_DEV_MODE`. When enabled:

- `online::rank()` reports `Dev` locally.
- The key dialog accepts any non-empty text and reports local activation.
- No remote key verification, key creation, or server-side account/device claim is performed by the key-entry path.
- The mode is OFF by default. Normal release builds retain the original authentication flow.

Build with `-DYFAD_LOCAL_DEV_MODE=ON`. This is intended only for a developer-owned local build.
