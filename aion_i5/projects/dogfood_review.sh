#!/bin/bash
set -e

# 1. Compile (Fast, reusing previous steps if present, but ensuring existence)
echo "[Dogfood] Compiling Tools..."
g++ -std=c++17 -pthread aion_i5/projects/chronos_wiki/ChronosWiki.cpp -o chronos_wiki
g++ -std=c++17 -pthread aion_i5/projects/dream_catcher/DreamCatcher.cpp -o dream_catcher

# 2. Dogfooding: Store the Review in ChronosWiki (Time Travel)
echo "[Dogfood] Storing Developer Review in ChronosWiki..."
# We pipe commands to the CLI
(
    echo "write 1 Title: Aion i5 Review"
    echo "write 1 Summary: A robust but storage-heavy architecture."
    echo "now"
    echo "time_travel 1 0" # Attempt to read before genesis
    echo "read 1"
    echo "exit"
) | ./chronos_wiki > wiki_session.log

# 3. Dogfooding: Index the concepts in DreamCatcher (Curiosity)
echo "[Dogfood] Indexing concepts in DreamCatcher..."
(
    echo "dream QuantumAllocator_Slab_Logic 0.2" # Low entropy (boring)
    echo "dream FluxScheduler_Async_IO 0.5"
    echo "dream ChronoGraph_Time_Travel 0.9" # High entropy (Weird/New)
    echo "dream EntropicScheduler_Curiosity 0.95"
    echo "process" # Should pick Entropic first
    echo "process" # Then ChronoGraph
    echo "exit"
) | ./dream_catcher > dream_session.log

# 4. Synthesize Log
echo "=== CHRONOS WIKI LOG ===" > aion_i5/projects/DOGFOOD_LOG.txt
cat wiki_session.log >> aion_i5/projects/DOGFOOD_LOG.txt
echo -e "\n=== DREAM CATCHER LOG ===" >> aion_i5/projects/DOGFOOD_LOG.txt
cat dream_session.log >> aion_i5/projects/DOGFOOD_LOG.txt

echo "[Dogfood] Complete. Data saved to aion_i5/projects/DOGFOOD_LOG.txt"
