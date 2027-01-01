# EFI64-DOS QuakeGeneric fork

This is an EFI64-DOS fork of [erysdren/quakegeneric](https://github.com/erysdren/quakegeneric), based on upstream commit `13052102577c629650cf07a46151a4b6e1b19c3c`. The engine sources are included in this repository under `source/`, alongside the EFI64-DOS platform adapter. Upstream's original README is preserved in [README.upstream.md](README.upstream.md). This fork can be cloned and built without fetching QuakeGeneric separately.

The [platform adapter](src/quakegeneric_efi64dos.c) handles indexed-color framebuffer conversion, timing and keyboard events. Supply your own compatible game files in the guest’s `id1/` directory.

## Build with the EFI64-DOS SDK

With the [EFI64-DOS SDK](https://github.com/EFI64-DOS/system#install-the-userland-sdk) installed on Apple Silicon macOS, you can build this repository independently. Run these commands from `quake/`.

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=/usr/local/efi64dos-sdk/lib/cmake/efi64dos/efi64dos-toolchain.cmake
cmake --build build -j4
```

## Workspace build

This repository is part of the [EFI64-DOS organization](https://github.com/EFI64-DOS). Follow the [workspace clone instructions](https://github.com/EFI64-DOS/system#clone-the-workspace) and [build prerequisites](https://github.com/EFI64-DOS/system#build). Keep `quake/` alongside `system/` and run the following commands from their parent directory.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake"
cmake --build cmake-build-debug --target QUAKE.EXE -j4
```

The build uses the vendored `source/` tree.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE).

[erysdren/quakegeneric at 1305210](https://github.com/erysdren/quakegeneric/tree/13052102577c629650cf07a46151a4b6e1b19c3c) · GPL version 2

`QUAKE.EXE` uses the EFI64-DOS adapter. Game data is separate.
