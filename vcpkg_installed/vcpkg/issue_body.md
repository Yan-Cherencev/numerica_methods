Package: imgui-sfml:x86-windows@2.6#1

**Host Environment**

- Host: x64-windows
- Compiler: MSVC 19.44.35229.0
- CMake Version: 4.4.3
-    vcpkg-tool version: 2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b
    vcpkg-scripts version: e456309491 2026-10-10 (4 days ago)

**To Reproduce**

`vcpkg install `

**Failure logs**

```
-- Note: imgui-sfml only supports static library linkage. Building static library.
Downloading https://github.com/eliasdaler/imgui-sfml/archive/v2.6.tar.gz -> eliasdaler-imgui-sfml-v2.6.tar.gz
Successfully downloaded eliasdaler-imgui-sfml-v2.6.tar.gz
-- Extracting source D:/CODE/dev/vcpkg/downloads/eliasdaler-imgui-sfml-v2.6.tar.gz
-- Applying patch 0001-fix_find_package.patch
-- Applying patch 0002-clean-deprecated-api.patch
-- Applying patch 0003-use-explicit-id.patch
-- Using source at D:/CODE/dev/vcpkg/buildtrees/imgui-sfml/src/v2.6-4ede8f01df.clean
-- Configuring x86-windows
-- Building x86-windows-dbg
CMake Error at scripts/cmake/vcpkg_execute_build_process.cmake:134 (message):
    Command failed: D:/CODE/dev/vcpkg/downloads/tools/cmake-4.4.3-windows/cmake-4.4.3-windows-x86_64/bin/cmake.exe --build . --config Debug --target install -- -v -j17
    Working Directory: D:/CODE/dev/vcpkg/buildtrees/imgui-sfml/x86-windows-dbg
    See logs for more information:
      D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\install-x86-windows-dbg-out.log

Call Stack (most recent call first):
  D:/CODE/dev/NumericalLab/vcpkg_installed/x64-windows/share/vcpkg-cmake/vcpkg_cmake_build.cmake:74 (vcpkg_execute_build_process)
  D:/CODE/dev/NumericalLab/vcpkg_installed/x64-windows/share/vcpkg-cmake/vcpkg_cmake_install.cmake:16 (vcpkg_cmake_build)
  buildtrees/versioning_/versions/imgui-sfml/68bb56897b198937d6aade36289e5f74167bb99d/portfile.cmake:20 (vcpkg_cmake_install)
  scripts/ports.cmake:209 (include)



```

<details><summary>D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\install-x86-windows-dbg-out.log</summary>

```
Change Dir: 'D:/CODE/dev/vcpkg/buildtrees/imgui-sfml/x86-windows-dbg'

Run Build Command(s): D:\CODE\dev\vcpkg\downloads\tools\ninja-1.13.2-windows\ninja.exe -v -v -j17 install
[1/3] "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x86\cl.exe"   /TP -DIMGUI_USER_CONFIG=\"imconfig-SFML.h\" -ID:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean -external:ID:\CODE\dev\NumericalLab\vcpkg_installed\x86-windows\include -external:W0 /nologo /DWIN32 /D_WINDOWS /utf-8 /GR /EHsc /MP  /MDd /Z7 /Ob0 /Od /RTC1 /showIncludes /FoCMakeFiles\ImGui-SFML.dir\imgui-SFML.cpp.obj /FdCMakeFiles\ImGui-SFML.dir\ImGui-SFML.pdb /FS -c D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp
FAILED: [code=2] CMakeFiles/ImGui-SFML.dir/imgui-SFML.cpp.obj 
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x86\cl.exe"   /TP -DIMGUI_USER_CONFIG=\"imconfig-SFML.h\" -ID:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean -external:ID:\CODE\dev\NumericalLab\vcpkg_installed\x86-windows\include -external:W0 /nologo /DWIN32 /D_WINDOWS /utf-8 /GR /EHsc /MP  /MDd /Z7 /Ob0 /Od /RTC1 /showIncludes /FoCMakeFiles\ImGui-SFML.dir\imgui-SFML.cpp.obj /FdCMakeFiles\ImGui-SFML.dir\ImGui-SFML.pdb /FS -c D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(552): error C2065: ImGuiKey_ModCtrl: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(555): error C2065: ImGuiKey_ModShift: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(558): error C2065: ImGuiKey_ModAlt: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(561): error C2065: ImGuiKey_ModSuper: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(621): error C2065: ImGuiKey_ModCtrl: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(622): error C2065: ImGuiKey_ModShift: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(623): error C2065: ImGuiKey_ModAlt: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(624): error C2065: ImGuiKey_ModSuper: необъявленный идентификатор
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1138): error C2678: бинарный "!=": не найден оператор, принимающий левый операнд типа "ImTextureRef" (или приемлемое преобразование отсутствует)
C:\Program Files (x86)\Windows Kits\10\include\10.0.26100.0\shared\guiddef.h(197): note: может быть "bool operator !=(const GUID &,const GUID &)"
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1138): note: "bool operator !=(const GUID &,const GUID &)": невозможно преобразовать аргумент 1 из "ImTextureRef" в "const GUID &"
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1138): note: Причина: невозможно преобразовать "ImTextureRef" в "const GUID"
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1138): note: Для выполнения данного преобразования нет доступного оператора преобразования, определенного пользователем, или вызов оператора невозможен
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1138): note: при попытке сопоставить список аргументов "(ImTextureRef, ImTextureID)"
D:\CODE\dev\vcpkg\buildtrees\imgui-sfml\src\v2.6-4ede8f01df.clean\imgui-SFML.cpp(1217): error C2039: "TextureId": не является членом "ImDrawCmd".
D:\CODE\dev\NumericalLab\vcpkg_installed\x86-windows\include\imgui.h(3212): note:  см. объявление "ImDrawCmd"
ninja: build stopped: subcommand failed.
```
</details>

**Additional context**

<details><summary>vcpkg.json</summary>

```
{
  "name": "numerical-methods-lab",
  "version-string": "1.0.0",
  "builtin-baseline": "e456309491fd875487bf02b8a0dca76c1b1b00cc",
  "dependencies": [
    "eigen3",
    "imgui",
    "imgui-sfml",
    "implot",
    {
      "name": "sfml",
      "features": [
        "graphics",
        "window"
      ]
    }
  ],
  "overrides": [
    {
      "name": "sfml",
      "version": "2.6.2"
    },
    {
      "name": "imgui",
      "version": "1.92.9"
    },
    {
      "name": "imgui-sfml",
      "version": "2.6",
      "port-version": 1
    },
    {
      "name": "implot",
      "version": "1.0"
    },
    {
      "name": "eigen3",
      "version": "5.0.1"
    }
  ]
}

```
</details>
