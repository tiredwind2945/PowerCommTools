# LibreDWG runtime boundary

DWG browsing uses the `dwg2dxf` command from GNU LibreDWG in a separate process. PowerCommTools
does not link to LibreDWG. The generated DXF is temporary and is parsed only into the read-only
drawing scene used by the viewer.

- Upstream: <https://www.gnu.org/software/libredwg/>
- Source: <https://github.com/LibreDWG/libredwg>
- Validated version: 0.13.4
- License: GNU GPL v3 or later
- Local changes: none

For local development, install `dwg2dxf` on `PATH` or set
`POWERCOMM_LIBREDWG_DWG2DXF` to its full executable path. For packaged builds, configure
`POWERCOMM_LIBREDWG_RUNTIME_DIR` with the official runtime directory. CMake installs that directory
under `libexec/libredwg`. The Windows packaging script can also download the pinned official binary
and source archives after verifying their SHA-256 hashes. The distribution retains the runtime's
notices and includes the corresponding source archive as required by the GPL.
