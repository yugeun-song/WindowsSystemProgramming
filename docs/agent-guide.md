# WindowsSystemProgramming

Native Win32 console examples organized by topic. Each example has its own
Visual C++ project in `WindowsSystemProgramming.slnx`.

- `HelloWorld/` holds the minimal console example. `Event/`, `Memory/`,
  `Process/` and `Thread/` hold examples for events, virtual memory,
  process creation, and thread creation and synchronization.
- Build the solution on Windows with Visual Studio or MSBuild from a
  Developer PowerShell. The projects use MSVC v145, C++20 and Unicode.
  The solution has Debug and Release configurations for x64 and x86.
  Build through the solution because `Directory.Build.props` resolves
  the shared `Include/` directory through `$(SolutionDir)`.
- Follow `.clang-format` and `.editorconfig`. The Win32 examples use
  C-style code in `.cpp` files, with Allman braces, braces around
  control-flow bodies, four-space indentation and left-aligned pointers.
  Keep `Windows.h` ahead of headers that depend on its types.
  Git checks out text files with CRLF per `.gitattributes`.
- Use the explicit wide Win32 API variants where the example uses
  Unicode strings. `Include/ErrorHelper.h` defines `LOG_INFO` and
  `LOG_ERROR` for diagnostics and `HandleErrorAndFail` for fatal errors.
  Check each API's failure convention and capture `GetLastError()`
  promptly when the API reports an error through it.
- Keep durable conventions specific to this repository in this guide.
  Link any supporting documents from here when a topic needs more detail.
