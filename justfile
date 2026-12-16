set shell := ["cmd.exe", "/c"]

MSVC := "E:\\visualstudio\\Community\\VC\\Auxiliary\\Build\\vcvarsall.bat"

_setup:
  if not exist build mkdir build
  mkdir "out\\red4ext\\plugins\\MenuSensitivity" 2>nul || ver >nul
  mkdir "out\\r6\\scripts\\MenuSensitivity" 2>nul || ver >nul
  mkdir "out\\bin\\x64\\plugins\\cyber_engine_tweaks\\mods\\MenuSensitivity" 2>nul || ver >nul

_cleanup:
  del /Q build\MenuSensitivity.obj
  del /Q build\MenuSensitivity.exp
  del /Q build\MenuSensitivity.lib
  copy /Y build\MenuSensitivity.dll out\red4ext\plugins\MenuSensitivity
  copy /Y MenuSensitivity.reds out\r6\scripts\MenuSensitivity
  copy /Y init.lua out\bin\x64\plugins\cyber_engine_tweaks\mods\MenuSensitivity
  if exist out\MenuSensitivity.zip del /Q out\MenuSensitivity.zip
  powershell -Command "Compress-Archive -Path 'out\\*' -DestinationPath 'out\\MenuSensitivity.zip' -CompressionLevel NoCompression"

build: _setup
  call {{ MSVC }} x64 && \
    cl /std:c++20 /nologo /O2 /MT /LD /W3 /EHsc /Fo"build\\" /Fe"build\MenuSensitivity.dll" \
      /I include MenuSensitivity.cc \
      /link /DYNAMICBASE /NXCOMPAT
  just _cleanup
