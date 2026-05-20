# Summary
This is a multi-threaded graphical application using SDL to render the classic Sponza scene and explore rendering techniques. The rendering is designed using SDL_gpu to focus on the rendering code, minimize verbosity, and increase portability. The project is designed to be cross-platform, but only the Windows layer exists currently.

This repo also provides the [Sponza](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html) scene with 4K textures provided by Intel under the Creative Commons Attribution license.

There is also a multi-threaded asset packer to pre-process the textures for decompression and offline mipmap generation. Because of the pre-process textures, lower-end GPUs should still be able to run the program with the downsampled textures instead of 4K.

## Dependencies
If you just want to run the (unsigned) release, there are no additional dependencies to download. To build the code you need the MSVC compiler and Google's [glslc](https://github.com/google/shaderc) shader compiler.

## How to Build
First you need to download the data and unzip it. The file structure should look like:
```Text
rendering_playground/
├── code/
├── shaders/
├── vendor/
├── data/
│   ├── NewSponza_Main_glTF_003.bin
│   ├── NewSponza_Main_glTF_003.gltf
│   └── textures/
│       ├── arch_Albedo.png
│       ├── brick_Normal.png
│       ├── ceiling_MetallicRoughness.png
│       └── ... (remaining 4K asset textures)
├── .gitignore
├── README.md
├── build.bat
└── screenshot.png
```

Make sure you're in a VisualStudio developer environment by calling vcvarsall.bat or using the C/C++ terminal profile.

1. To build the asset packer just run
```CMD
.\build.bat pack
```

2. Go to the build directory
```CMD
cd .\build\
```

3. Run the asset packer
```CMD
.\packer.exe
```

4. Build the actual program
```CMD
..\build.bat
```

5. Run
```CMD
.\main.exe
```

You should see the scene load and look something like this:
![Screenshot](screenshot.png)

## Controls
- Move laterally with WASD
- Move vertically with Space Bar and Left Shift
- Hold Right Mouse Button and Drag the mouse to look around
- Click X or Alt+F4 to close the app