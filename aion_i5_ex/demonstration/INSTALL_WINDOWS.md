# How to Run the Reality Engine on Windows

**Welcome to the Windows Installation Guide.**
So, you want to run a thermodynamic physics engine on the OS famous for Blue Screens? Bold choice. I respect it.

Since Aion i5 EX digs deep into system memory and threads, we highly recommend **WSL2 (Windows Subsystem for Linux)**. It's like having a penguin living in your walls, which is exactly what we need.

---

## Method A: The Path of Least Resistance (WSL2)

### 1. Invite the Penguin
If you haven't installed WSL yet, open PowerShell as Administrator and type:
```powershell
wsl --install
```
Restart your computer. Yes, really. Windows loves restarts.

### 2. Enter the Matrix
Open your new "Ubuntu" terminal. You are now in Linux. Feels powerful, right?

### 3. Install the Tools
We need `g++` (the compiler) and `make` (the builder).
```bash
sudo apt update
sudo apt install build-essential
```

### 4. Compile the Universe
Navigate to the `aion_i5_ex` folder (wherever you cloned this repo).
```bash
cd aion_i5_ex/tests/
g++ -std=c++17 -pthread UniverseSim.cpp -o universe_sim
```
*Note: If you see warnings, that's just the compiler trying to understand Quantum Gravity. Ignore them.*

### 5. The Big Bang
Run it.
```bash
./universe_sim
```
If you see text scrolling about "Entropy Reduction" and "Crystallization," congratulations. You have just simulated a small universe inside Windows.

---

## Method B: The Hard Way (Visual Studio / MSVC)

If you insist on using native Windows tools because you enjoy pain:

1.  **Install Visual Studio Community.** Make sure to check "Desktop development with C++".
2.  **Open the Folder.** Open `aion_i5_ex` as a folder/project.
3.  **The Headers.** You might need to change `<unistd.h>` to `<io.h>` in some legacy files (though `i5_ex` is mostly standard C++).
4.  **The Flags.** Ensure you set the standard to C++17 (`/std:c++17`).
5.  **Build.** Press `Ctrl+Shift+B`.
6.  **Run.**

*Warning: The "Maxwell's Demon" component assumes it can judge entropy freely. Windows Defender might mistake it for a virus because it's "too curious." (Joking... mostly).*
