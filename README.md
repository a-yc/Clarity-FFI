# 🚀 Clarity-FFI
A lightweight fastflag injector for Roblox. Project made for friends.

### A modern, high-performance _fastflag injector_ for __Roblox__. Written in C# and C++

## Features:
+ __Offsets update automatically on wpf initialization.__
+ __Preset manager__
+ __Beautiful ui... in my opinion :!__

## Project structure:
```python
Clarity-FFI/
├── UI/
│   ├── MainWindow.xaml       # WPF User Interface Layout
│   └── MainWindow.xaml.cs    # UI Logic, Preset Handling, and offset auto-Updater
├── Src/
│   ├── main.cpp              # C++ Backend Injector Logic
│   ├── fflag_handler.cpp     # Memory Mapping & Offset 
│   └── fflag_handler.hpp     # Dynamic Offset Definitions
```
## Release structure:
```python
Clarity-FFI/
├──Backend.exe # Injector logic. (C++)
├──ClarityUi.exe # This is the main executable (C#)
└──ClarityUI.dll # dependacy for ClarityUI
└──ClarityUI.deps.json # dependacy for ClarityUI
└──ClarityUI.runtimeconfig.json # dependacy for ClarityUI
├──fflags.hpp # fflag offsets, should get updated automatically on init of the ui.
├──active_injection_preset.json # safe injection logic
├── Presets/ # Folder which holds json presets made by the user.
    ├── ...
```
Ps: If you want to have a "backup" of your flags, presets folder keeps them.

## Installing the program
### Through source:
```bash
git clone https://github.com/a-yc/Clarity-FFI.git
```
+ Compile the files of each folder from x64 release. Then, merge the files together──like how it is shown in Release structure.
    + Presets folder, fflags.hpp, and active_injection_preset.json will be made automatically after first run of the program.
    
+ Rename main.exe into backend.exe
+ After your done, run ClarityUI! 

# ⚠️ Disclaimer

There isnt many customizable options... actually none at all.

This is because this program was made from my opinion on the functionality of it.

If you prefer more to it, or for it to handle things a certain way, then be my guest! It is open source!

### If there are any issues in installing and whatnot, message me.
