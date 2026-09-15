# LibreDWG source and runtime boundary

DWG browsing uses the `dwg2dxf` command from GNU LibreDWG in a separate process. PowerCommTools
does not link to LibreDWG. The generated DXF is temporary and is parsed only into the read-only
drawing scene used by the viewer.

- Upstream: <https://www.gnu.org/software/libredwg/>
- Source: <https://github.com/LibreDWG/libredwg/tree/0.13.4>
- Validated version: 0.13.4
- License: GNU GPL v3 or later
- Vendored source: this directory, extracted from the upstream `0.13.4` tag archive
- Tag archive SHA-256: `13129388EFF7A87BF290C7CF78BBA5B1F5FAE5425128C390817B4C237916F141`
- Local changes: generated `.version` and `.tarball-version` markers and the
  `jsmn` submodule contents are added from the official 0.13.4 release archive;
  the upstream root ignore file allows the two version markers; the CMake
  version lookup is anchored to its source directory for subproject builds;
  the Windows fallback `getopt` keeps its argument index between calls and
  exposes the already-supported `-y` option so `dwg2dxf -y -o ...` terminates
  and writes the requested output

PowerCommTools configures the vendored project as a private static build with JSON and DWG write
support disabled. Only `dwg2dxf` is a dependency of the application target. CMake places the tool
beside build-tree applications and installs it under `libexec/libredwg`; PowerCommTools continues to
invoke it as a separate process and does not link LibreDWG into the GUI executable.

The Windows packaging script consumes the installed executable without downloading prebuilt
binaries. It creates a source archive from this vendored tree for the distribution alongside this
notice. `POWERCOMM_LIBREDWG_DWG2DXF` remains available as a developer override.
