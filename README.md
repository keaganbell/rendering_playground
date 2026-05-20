# Summary
This is a multi-threaded graphical application using SDL to render the classic Sponza scene and explore rendering techniques. The rendering is designed using SDL_gpu to focus on the rendering code, minimize verbosity, and increase portability. The project is designed to be cross-platform, but only the Windows layer exists currently.

This project uses the [Sponza](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html) scene with 4K textures provided by Intel under the Creative Commons Attribution license. GitHub won't let me simply include them in the repo because the textures combined are larger than 2 gigabytes. I don't feel like splitting the compressed files and adding the complexity to the project just for purposes of distribution because that is not the focus of this project, so you'll have to download them yourself.

There is also a multi-threaded asset packer to pre-process the textures for decompression and offline mipmap generation. This lets lower-end GPUs be able to run the program with the downsampled textures instead of 4K. Because of GitHub limitations, the release of this project only provides the downsampled packed textures so that it is less than 2 gigabytes.

## Dependencies
If you just want to run the (unsigned) release, there are no additional dependencies to download. To build the code you need the MSVC compiler and Google's [glslc](https://github.com/google/shaderc) shader compiler.

## How to Build
First you need to [download](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html) the data. Just download the *Sponza Base Scene*, unzip it and put it in a *data/* folder in the root of the repository. The file structure should look like:
```Text
rendering_playground/
├── code/
├── shaders/
├── vendor/
├── data/
│   ├── NewSponza_Main_glTF_003.bin
│   ├── NewSponza_Main_glTF_003.gltf
│   └── textures/
│       ├── arch_stone_wall_01_BaseColor.png
│       ├── arch_stone_wall_01_Metalness.png
│       ├── arch_stone_wall_01_Normal.png
│       └── ... (remaining 4K asset textures)
├── .gitignore
├── README.md
├── build.bat
└── screenshot.png
```

Make sure you're in a VisualStudio developer environment by calling vcvarsall.bat or using the C/C++ Windows Terminal profile.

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