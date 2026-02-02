# Troubleshooting & FAQ

**"I tried to create a universe and it segfaulted."**
-- *Common User Complaint*

Don't worry. Debugging reality is part of the job.

---

### Q: The `UniverseSim` is running forever.
**A:** Is it? Or is it just calculating the exact position of 100,000 particles?
*   **Check:** Look at the "Time per step" output.
*   **Fix:** If it's >1000ms, you might be running the v1 Gravity (Naive N^2). Ensure you are running `UniverseSim.cpp` which uses `RealBarnesHut` (the Octree version).

### Q: I get "Segmentation Fault (Core Dumped)".
**A:** You touched the void.
*   **Likely Cause:** Stack Overflow in the recursive Octree (`RealBarnesHut`).
*   **Fix:** Are your particles all at the exact same coordinate? If `dist = 0`, the tree subdivides infinitely trying to separate them. Add jitter to your input data.

### Q: The Entropy isn't going down.
**A:** Heat Death has arrived early?
*   **Cause:** The `AdaptiveDemon` might have set the acceptance threshold too low, letting in too much noise.
*   **Fix:** Adjust the PID coefficients in `AdaptiveDemon.hpp`. Or, accept that some data is just chaos.

### Q: Why do I need "Quantum Manifolds" to search for cat pictures?
**A:** You don't.
*   If you want to search for "cat", use `grep`.
*   If you want to ask, "Why are cats the guardians of the internet?", you need **Aion**. Aion understands that "Cat" is gravimetrically linked to "Internet Culture," "Egypt," and "Toxoplasmosis." It finds the *concept*, not the string.

### Q: Is this AI?
**A:** No. AI predicts the next token. Aion simulates the physics of meaning. It's not hallucinating; it's measuring.
