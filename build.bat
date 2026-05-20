@echo off

setlocal enabledelayedexpansion

cd %~dp0


:: --- Unpack Arguments -----------------------------------------
for %%a in (%*) do set "%%~a=1"
if not "%release%"=="1" set debug=1
if "%debug%"=="1"   set release=0 && echo [debug mode]
if "%release%"=="1" set debug=0 && echo [release mode]
if "%pack%"=="1"    echo [asset packer]


:: --- Setup Build folder ---------------------------------------
if not exist build mkdir build
pushd build


:: --- Compile/Link Definitions ---------------------------------
set "cl_common=-nologo -W3 -FC -MT -Z7"
set "cl_debug=cl -Od -Ob1 -DBUILD_DEBUG=1 %cl_common%"
set "cl_release=cl -O2 -DBUILD_DEBUG=0 %cl_common%"
set "cl_linker=-link -incremental:no -noexp -manifest:embed -opt:ref -opt:icf"
set "cl_out=-out:"


:: --- Define Lib Paths -------------------------------------------------------
set sdl_inc_dir=..\vendor\SDL3\include
set cgltf_inc_dir=..\vendor\cgltf\include
set stb_inc_dir=..\vendor\stb\include
set nob_inc_dir=..\vendor\nob\include

set sdl_lib_dir=..\vendor\SDL3\lib\x64

set libinc=-I%sdl_inc_dir% -I%cgltf_inc_dir% -I%stb_inc_dir% -I%nob_inc_dir%
set libpaths=-LIBPATH:%sdl_lib_dir%


:: --- Compile/Link Definitions ---------------------------------
if "%debug%"=="1"     set compile=%cl_debug%
if "%release%"=="1"   set compile=%cl_release%
set "compile_link=%cl_linker%"
set "out=%cl_out%"
set "inc=%libinc% -I..\code"
set "libs=%libpaths%"


if "%pack%"=="1" goto build_packer


:: --- Compile Shaders ------------------------------------------
glslc -fshader-stage=vertex ..\shaders\basic.vsh -o basic_vertex.spv
glslc -fshader-stage=fragment ..\shaders\basic.fsh -o basic_fragment.spv

%compile% %inc% ..\code\main.c %compile_link% %out%main.exe %libs%
goto copy_files

:build_packer
%compile% %inc% ..\code\packer_main.c %compile_link% %out%packer.exe %libs%
goto copy_files

:copy_files
:: --- Copy over files -----------------------------------------
if not exist SDL3.dll (
    mklink SDL3.dll %sdl_lib_dir%\SDL3.dll
)
if not exist NewSponza_Main_glTF_003.gltf (
    mklink NewSponza_Main_glTF_003.gltf ..\data\NewSponza_Main_glTF_003.gltf
)
if not exist NewSponza_Main_glTF_003.bin (
    mklink NewSponza_Main_glTF_003.bin ..\data\NewSponza_Main_glTF_003.bin
)
