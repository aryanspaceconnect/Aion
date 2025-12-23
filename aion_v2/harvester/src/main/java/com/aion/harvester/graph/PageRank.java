package com.aion.harvester.graph;

import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.stream.Collectors;

/**
 * Aion PageRank Engine.
 *
 * FIRST PRINCIPLES:
 * 1. Sparse Matrix: The web is 99.9% empty. Store only existing links.
 * 2. Power Iteration: PR(A) = (1-d) + d * Sum(PR(T)/C(T)).
 * 3. Out-of-Core: Graph might exceed RAM. Stream edges from disk if needed.
 */
public class PageRank {

    private static final double DAMPING = 0.85;
    private static final double EPSILON = 0.0001;
    private static final int MAX_ITERATIONS = 50;

    // Node ID Mapping (Url -> Int)
    private final Map<String, Integer> urlToId = new ConcurrentHashMap<>();
    private final List<String> idToUrl = new ArrayList<>();
    private final AtomicInteger nextId = new AtomicInteger(0);

    // Graph Structure
    // Using simple in-memory for prototype size.
    // In prod: FastUtil Int2ObjectOpenHashMap or Disk-based Graph (e.g. CSR format).
    private final Map<Integer, int[]> outLinks = new ConcurrentHashMap<>();
    private final Map<Integer, int[]> inLinks = new ConcurrentHashMap<>(); // Needed for Pull-based PR

    public void addEdge(String source, String target) {
        int u = getId(source);
        int v = getId(target);

        // This is not thread-safe for the array resize logic without sync.
        // For Builder Mode simplicity, we assume single-threaded build or synchronized wrapper.
        synchronized(this) {
            // Add u -> v
            int[] currentOut = outLinks.getOrDefault(u, new int[0]);
            int[] newOut = Arrays.copyOf(currentOut, currentOut.length + 1);
            newOut[currentOut.length] = v;
            outLinks.put(u, newOut);

            // Add v <- u
            int[] currentIn = inLinks.getOrDefault(v, new int[0]);
            int[] newIn = Arrays.copyOf(currentIn, currentIn.length + 1);
            newIn[currentIn.length] = u;
            inLinks.put(v, newIn);
        }
    }

    public Map<String, Double> compute() {
        int N = nextId.get();
        double[] ranks = new double[N];
        double[] newRanks = new double[N];

        // Initialize
        Arrays.fill(ranks, 1.0 / N);

        for (int iter = 0; iter < MAX_ITERATIONS; iter++) {
            double diff = 0.0;
            double danglingSum = 0.0;

            // Handle dangling nodes (nodes with no out-links)
            // Their rank is distributed evenly to everyone
            for (int i = 0; i < N; i++) {
                if (!outLinks.containsKey(i)) {
                    danglingSum += ranks[i];
                }
            }

            // Power Iteration
            for (int i = 0; i < N; i++) {
                double sum = 0.0;

                // Sum PR from incoming pages
                if (inLinks.containsKey(i)) {
                    for (int incomingId : inLinks.get(i)) {
                        int outDegree = outLinks.get(incomingId).length;
                        sum += ranks[incomingId] / outDegree;
                    }
                }

                sum += danglingSum / N; // Add dangling contribution

                newRanks[i] = (1.0 - DAMPING) + (DAMPING * sum);
                diff += Math.abs(newRanks[i] - ranks[i]);
            }

            // Swap arrays
            System.arraycopy(newRanks, 0, ranks, 0, N);

            System.out.println("Iteration " + iter + " Diff: " + diff);
            if (diff < EPSILON) break;
        }

        // Convert result
        Map<String, Double> result = new HashMap<>();
        for (int i = 0; i < N; i++) {
            result.put(idToUrl.get(i), ranks[i]);
        }
        return result;
    }

    private int getId(String url) {
        return urlToId.computeIfAbsent(url, k -> {
            synchronized(idToUrl) {
                idToUrl.add(k);
                return nextId.getAndIncrement();
            }
        });
    }

    // --- Serialization ---
    public void save(String filename) throws IOException {
        try (DataOutputStream out = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(filename)))) {
            out.writeInt(nextId.get());
            // Save Mapping
            for (String url : idToUrl) {
                out.writeUTF(url);
            }
            // Save Graph (CSR-like)
            out.writeInt(outLinks.size());
            for (var entry : outLinks.entrySet()) {
                out.writeInt(entry.getKey());
                out.writeInt(entry.getValue().length);
                for (int target : entry.getValue()) {
                    out.writeInt(target);
                }
            }
        }
    }
}
