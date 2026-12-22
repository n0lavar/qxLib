# qxLib
[![codecov](https://codecov.io/gh/n0lavar/qxLib/branch/master/graph/badge.svg)](https://codecov.io/gh/n0lavar/qxLib)
![lines](https://sloc.xyz/github/n0lavar/qxLib?category=code)
![lines](https://sloc.xyz/github/n0lavar/qxLib?category=comments)
![lines](https://sloc.xyz/github/n0lavar/qxLib?category=effort)
[![licence](https://img.shields.io/badge/License-MIT-blue.svg)](https://github.com/n0lavar/qxLib/blob/master/LICENSE)

[![Patreon](https://img.shields.io/badge/Patreon-F96854?logo=patreon&logoColor=white)](https://www.patreon.com/cw/n0lavar)
[![BuyMeACoffee](https://raw.githubusercontent.com/pachadotdev/buymeacoffee-badges/main/bmc-donate-yellow.svg)](https://buymeacoffee.com/n0lavar)

The library contains various classes, functions and macros that can be useful when developing games and game engines.  
The code is designed to be as performant, extensible and generic as possible. It follows the style of the standard library in terms of code style, use of iterators, traits, etc. The library is intended to extend the functionality of the standard library and not copy it.

Some examples:
* Implementations of observer, delegate, singleton, generic iterator, double dispatch and other patterns;
* A string that fully follows the std::string interface and supports compile-time configuration of a large number of parameters (SSO size, alignment, hashing algorithms, comparison, formatting, etc.) and contains additional methods (`format(), to_lower()/to_upper(), to<T>(), from<T>(), trim()/trim_right()/trim_left(), remove_prefix()/remove_suffix(), split()` etc.);
* Extension of standard library algorithms;
* Macro based RTTI system;
* Additional containers, e.g. cache friendly 2d vector, pool of unique objects, symmetric matrix container , etc.;
* Easing algorithms for working with animation;
* Streams based logging system;

...and much more. See [doxygen documentation](https://n0lavar.github.io/qxLib/files.html) for more info.

Feel free to suggest any improvements.

## Status

| Compiler<br />(uses the last machine,<br />see logs for a compiler version) | Debug | Release |
| :---: | :---: | :---: |
| Clang | ![ubuntu_clang_debug](https://github.com/n0lavar/qxLib/workflows/ubuntu_clang_debug/badge.svg)  | ![ubuntu_clang_release](https://github.com/n0lavar/qxLib/workflows/ubuntu_clang_release/badge.svg)  |
| GCC | ![ubuntu_gcc_debug](https://github.com/n0lavar/qxLib/workflows/ubuntu_gcc_debug/badge.svg)  | ![ubuntu_gcc_release](https://github.com/n0lavar/qxLib/workflows/ubuntu_gcc_release/badge.svg)  |
| MSVC | ![windows_msvc_debug](https://github.com/n0lavar/qxLib/workflows/windows_msvc_debug/badge.svg) | ![windows_msvc_release](https://github.com/n0lavar/qxLib/workflows/windows_msvc_release/badge.svg) |

## Dependencies

The library doesn't install these dependencies, only tries to find existing ones.

Required:
+ C++23
+ [glm](https://github.com/g-truc/glm.git)

Optional:

+ [googletest](https://github.com/google/googletest.git) (if you want to run tests)
+ [google benchmark](https://github.com/google/benchmark.git) (if you want to run benchmarks)
+ [fmt](https://github.com/fmtlib/fmt.git) (`qx::string` formatting. by default it uses `std::format`, but `fmt` is way faster)
+ [boost](https://github.com/boostorg/boost.git) (`qx::unique_objects_pool` only)

## Usage

The library is header only: add `include` to the include directories of your project, or add the library by `add_subdirectory()` and link the CMake target `qxLib`.

### Sharing between DLLs

By default each executable and DLL has its own copy of the singletons, e.g. of the logger and the asserts manager. If a process consists of several binaries using qxLib, they can share one copy. This is optional and needs one DLL that exports it:

```cpp
// qx_shared.cpp
#include <qx/exports.h>
```

```cmake
add_library(qxShared SHARED qx_shared.cpp)
target_link_libraries(qxShared PUBLIC qxLib)
target_compile_definitions(qxShared PRIVATE "QX_API=__declspec(dllexport)" INTERFACE "QX_API=__declspec(dllimport)")
```

All the binaries of the process must link this DLL.

## License

`qxLib` is available under the MIT License. See LICENSE.txt.


## Authors

`qxLib` was mainly written and is maintained by Nick Khrapov  
(nick.khrapov@gmail.com). See the git commit log for other authors.

## SAST Tools

[PVS-Studio](https://pvs-studio.com/en/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source) - static analyzer for C, C++, C#, and Java code.
