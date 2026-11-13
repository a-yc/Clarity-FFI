# 🚀 Clarity-FFI
A lightweight fastflag injector for Roblox. Project made for friends.

### A modern, high-performance _fastflag injector_ for __Roblox__. UI made in C# WPF, and backend made in c++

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

## Installing the program
### Through installer (recommended):
+ Installer will be made soon!
### Through source:
```bash
git clone https://github.com/a-yc/Clarity-FFI.git
```
+ Compile the files of each folder from x64 release. Then, merge the files together.
    + This is because the main.exe must be in the same directory as clarityUI.
    
+ Rename main.exe into backend.exe
+ After your done, run ClarityUI! 


### If there are any issues, message me.