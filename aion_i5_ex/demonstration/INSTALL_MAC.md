# How to Run the Reality Engine on macOS

**Welcome to the Mac Installation Guide.**
Ah, macOS. The Unix that dresses well. You're in a good place for this. The Reality Engine runs beautifully on Apple Silicon, provided you don't fight the system integrity protection too hard.

---

## 1. The Prerequisites (Homebrew)
If you don't have Homebrew, you are living on the edge. Install it.
Then, get the essentials:
```bash
brew install gcc
```
*Note: macOS comes with `clang` (aliased as `gcc`), which is fine. But real `gcc` gives us better openmp support if we ever need it.*

## 2. The Compile (Terminal)
Open Terminal (or iTerm2 if you're fancy). Navigate to the project.

```bash
cd aion_i5_ex/tests/
```

Compile the **Universe Simulation**:
```bash
clang++ -std=c++17 -pthread UniverseSim.cpp -o universe_sim
```

**Troubleshooting Apple Silicon (M1/M2/M3):**
If you see errors about architecture, don't panic. The `pthread` flag usually handles it, but if you're doing FFI with Python (Polyglot), make sure your Python installation matches your terminal architecture (arm64 vs x86_64). Rosetta 2 is magic, but mixing archs is a curse.

## 3. The Launch
```bash
./universe_sim
```

### What to expect?
You will see the "Big Crunch" happen.
*   **Gravity:** Objects attracting.
*   **Ricci Flow:** Space smoothing.
*   **Entropy:** Dropping.

If your fan spins up, don't worry. That's just the sound of the universe organizing itself. It costs energy to lower entropy (Landauer's Principle). Your MacBook is paying the thermodynamic debt.
