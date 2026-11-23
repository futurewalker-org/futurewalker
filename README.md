# Futurewalker

[![windows-2026](https://github.com/futurewalker-org/futurewalker/actions/workflows/windows-2026.yml/badge.svg?event=push)](https://github.com/futurewalker-org/futurewalker/actions/workflows/windows-2026.yml)
[![windows-2022](https://github.com/futurewalker-org/futurewalker/actions/workflows/windows-2022.yml/badge.svg?event=push)](https://github.com/futurewalker-org/futurewalker/actions/workflows/windows-2022.yml)
[![macos-26](https://github.com/futurewalker-org/futurewalker/actions/workflows/macos-26.yml/badge.svg?event=push)](https://github.com/futurewalker-org/futurewalker/actions/workflows/macos-26.yml)

A cross-platform GUI application framework written in C++23.  

> [!NOTE]  
> Futurewalker is currently in active development. 
> If you're interested in the project, try it out and give us your feedback!  
> You can clone [futurewalker-cpp-template](https://github.com/futurewalker-org/futurewalker-cpp-template) repo and start tinkering with it.

<img src=docs/images/20260904_Gallery_TextButton.png width=412> <img src=docs/images/20260904_Gallery_Color.png width=412>

## Overview

* Class-based retained-mode API
* Composable, responsive layout system
* Customizable styling system
* Coroutine support
* GPU accelerated graphics powered by Skia
* Styleless core + styled components

## Project goals

The primary goal of this project is to create a modern GUI framework for complex tool applications.

More specific goals are:

* Supporting a wide range of features required by complex native applications
* Incorporating modern GUI concepts like responsive layouts, gestures, etc
* Focusing on flexibility, customizability, and extensibility
* Supporting multiple platforms, ideally all of popular ones
* Decent performance and energy efficiency
* Better safety story compared to other C++ frameworks
* Better async story compared to other C++ frameworks

Non-goals:

* Native look and feel
* In-game UIs
* Externally hosted UIs like audio software plugins

## Project status

The current focus of development is building the underlying machinery for higher-level components.  
A few UI controls and layouts are available at the moment.

### Supported platforms

Currently only supports Windows 11.

| OS | Support Status |
| ---- | ---- |
| Windows 10 | ❔ Undecided |
| Windows 11 | 🚧 In Development |
| macOS | 🚧 In Development |
| iOS | 📝 Planned for 2027~ |
| Android | 📝 Planned for 2027~ |
| Linux | ❔ Undecided |
| Web | ❔ Undecided |

## Building

> [!NOTE]  
> These instructions are for building the tests and examples in this repository.  
> If you want to build your own application using Futurewalker, see [futurewalker-cpp-template](https://github.com/futurewalker-org/futurewalker-cpp-template) repository.

You can build tests and examples with following steps:

1. Install Conan package manager

```
pip3 install conan
```

2. Set up the local Skia package

```
git clone https://github.com/mocabe/conan-skia.git
conan remote add conan_skia ./conan-skia
```

3. Build the project

```
git clone https://github.com/mocabe/futurewalker.git
cd futurewalker
conan build . -pr:h=./conan/vs2022_x86_64_Debug.profile --build=missing
```

## Documentation

> [!NOTE]  
> TODO

## License

Futurewalker is licensed under the [Mozilla Public License 2.0](https://www.mozilla.org/en-US/MPL/2.0/).  
Additionally, codes under `examples` folder are licensed under the [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/legalcode.txt) License (public domain).

This repository contains icon SVG files provided by [Lucide Icons](https://github.com/lucide-icons/lucide) project, which is licensed under the [ISC License](https://github.com/lucide-icons/lucide/blob/main/LICENSE).
