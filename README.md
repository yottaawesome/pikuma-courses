# Pikuma courses

## Introduction

My code and exercises as part of doing [Pikuma's](https://pikuma.com/) 3D graphics and games related courses.

## Building and running

You'll need Visual Studio 2026 with the _Desktop development with C++_ workload installed alongside [vcpkg](https://github.com/microsoft/vcpkg) (either with Visual Studio's `vcpkg package manager` component or standalone installation). Once set up, you only need to build the project and the dependencies will be downloaded and installed (the initial build may fail so just build again).

## Changes

### 3D Graphics Programming course

The coursework for the 3D Graphics Programming course is implemented in C on Pikuma, whereas I've chosen to implement my coursework in C++23, as C is cumbersome, error-prone and primitive to work with.

### 2D Game Engine course

The course is done in C++17, but I've elected to use C++23, mainly for use of C++ modules, RAII, aggregate initialisation, and other convenient features. I work on a super ultrawide monitor, and I've zoomed things in so the low-res sprites have better visibility for me. This will mean lower resolution monitors may display the sprites at unusually large sizes.

### Miscellaneous

I work on Windows and lack access to a Linux or Mac device, so I haven't bothered making anything cross-platform. I use Visual Studio 2026, with `vcpkg` to manage dependencies such as sdl, so I've not included them in the repo. I've also used newer versions of the dependencies, which required updating some of the old course code to work with the newer versions. 

## Additional resources

* [Scratchapixel 3.0](https://scratchapixel.com/)
