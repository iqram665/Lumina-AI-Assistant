# Lumina AI Assistant C Project

A simple real-time system monitor written in C.
It prints CPU usage, RAM usage, and process count.

## Build Instructions

### Using MinGW / GCC
1. Install MinGW or another Windows GCC toolchain.
2. Open a terminal in the project folder.
3. Run:

```powershell
gcc -g -o Lumina-AI_assistant.exe Lumina-AI_assistant.c
```

### Using MSVC
1. Open the "Developer Command Prompt for VS".
2. Run:

```powershell
cl.exe /Zi /FeLumina-AI_assistant.exe Lumina-AI_assistant.c
```

## Run

```powershell
.\Lumina-AI_assistant.exe
```

## VS Code

- Build: Terminal > Run Task > Build (GCC) or Build (MSVC)
- Debug: Run and Debug > Launch with GDB or Launch with MSVC

If you do not have a C compiler installed, install MinGW-w64 or Visual Studio Build Tools first.
