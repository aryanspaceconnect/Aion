package com.aion.harvester.graph;

import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

/**
 * GraphBuilder: Constructs the Link Graph for PageRank.
 *
 * Implements Theory #2 (PageRank) and #5 (HITS).
 * Uses a sparse adjacency matrix approach (Map<ID, List<ID>>).
 */
public class GraphBuilder {

    // Adjacency List: Page -> List of Outbound Links
    private final Map<String, Map<String, Integer>> graph = new ConcurrentHashMap<>();

    // In-Degree count for initial trust estimation
    private final Map<String, Integer> inDegree = new ConcurrentHashMap<>();

    public void addEdge(String sourceUrl, String targetUrl) {
        graph.computeIfAbsent(sourceUrl, k -> new HashMap<>())
             .merge(targetUrl, 1, Integer::sum);

        inDegree.merge(targetUrl, 1, Integer::sum);
    }

    /**
     * Calculates PageRank (Theory #2) offline.
     * Iterative Power Method.
     */
    public Map<String, Double> computePageRank(int iterations, double dampingFactor) {
        Map<String, Double> ranks = new HashMap<>();
        int N = graph.size();
        double initialRank = 1.0 / N;

        // Initialize
        for (String node : graph.keySet()) {
            ranks.put(node, initialRank);
        }

        // Power Iteration
        for (int i = 0; i < iterations; i++) {
            Map<String, Double> newRanks = new HashMap<>();
            double d = dampingFactor;

            for (String node : graph.keySet()) {
                double rankSum = 0.0;

                // Find all pages pointing TO 'node' (Reverse Graph needed in real prod, iterating all for prototype)
                // Optimization: In real AION, we'd maintain the reverse graph.
                for (Map.Entry<String, Map<String, Integer>> entry : graph.entrySet()) {
                    String source = entry.getKey();
                    if (entry.getValue().containsKey(node)) {
                        int outDegree = entry.getValue().size();
                        rankSum += ranks.get(source) / outDegree;
                    }
                }

                double pr = (1 - d) + (d * rankSum);
                newRanks.put(node, pr);
            }
            ranks = newRanks;
        }
        return ranks;
    }
}
