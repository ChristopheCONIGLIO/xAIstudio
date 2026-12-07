# Build xAI Studio for Xbox

The maintained distribution path is the Windows UWP Unified build on GitHub Actions. The Linux crossbuild is not a supported release path for this fork.

## Build from GitHub

Open [build-uwp](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml). Pushes to `main` trigger a build; maintainers may also use Run workflow.

The pipeline checks the llama.cpp submodule and patches, runs Developer Lab tests, restores NuGet dependencies, builds the signed Unified MSIX and inventories the package. A successful build uploads `xAI-Studio-Xbox.zip` (artifact name `xAI-Studio-Xbox`).

The archive contains the MSIX, available framework dependency, test certificate and package SBOM. Internal engine filenames can retain the original xllama name.

## Source build

The maintained CI configuration is [.github/workflows/build-uwp.yml](../.github/workflows/build-uwp.yml) and the shared [build action](../.github/actions/build-uwp-package/action.yml). The Windows build uses `scripts/build-uwp.ps1`, Visual Studio 2022 UWP tools, NuGet and pinned runtime dependencies. Reproduce the CI inputs rather than relying on upstream release commands.

Install with the [installation guide](install-release.md). A successful build is not a console validation.

For historical Linux crossbuild research see [upstream documentation](https://github.com/gianlucamazza/xllama/blob/main/docs/crossbuild-console.md).
