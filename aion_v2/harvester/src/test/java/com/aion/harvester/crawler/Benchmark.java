package com.aion.harvester.crawler;

import java.net.URI;
import java.util.Collections;
import java.util.HashSet;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

public class Benchmark {
    // Increase concurrency to show the real bottleneck of synchronized blocks
    private static final int THREADS = 100_000;
    private static final int OPS_PER_THREAD = 20;
    private static final int TOTAL_OPS = THREADS * OPS_PER_THREAD;

    public static void main(String[] args) throws InterruptedException {
        System.out.println("===============================================================");
        System.out.println("  AION HARVESTER BENCHMARK: Virtual Thread Set Contention");
        System.out.println("===============================================================");
        System.out.printf("Threads: %d (Virtual)\n", THREADS);
        System.out.printf("Ops/Thread: %d\n", OPS_PER_THREAD);
        System.out.printf("Total Operations: %d\n", TOTAL_OPS);
        System.out.println("---------------------------------------------------------------");

        // Warmup (optional but good for JIT)
        System.out.println("Warming up JIT...");
        runTest("Warmup-Sync", Collections.synchronizedSet(new HashSet<>()), 100, 100);
        runTest("Warmup-Conc", ConcurrentHashMap.newKeySet(), 100, 100);
        System.out.println("Warmup complete.\n");

        // Baseline: Synchronized Set
        // This simulates the current production bottleneck where a single mutex
        // forces serialization of all threads, potentially pinning carrier threads.
        Set<URI> syncSet = Collections.synchronizedSet(new HashSet<>());
        runTest("SynchronizedSet (Baseline)", syncSet, THREADS, OPS_PER_THREAD);

        // Optimized: ConcurrentHashMap KeySet
        // This uses lock striping (16 segments by default) and CAS operations,
        // allowing true parallelism on multicore systems.
        Set<URI> concurrentSet = ConcurrentHashMap.newKeySet();
        runTest("ConcurrentHashMap (Optimized)", concurrentSet, THREADS, OPS_PER_THREAD);

        System.out.println("===============================================================");
    }

    private static void runTest(String name, Set<URI> set, int threads, int ops) throws InterruptedException {
        ExecutorService executor = Executors.newVirtualThreadPerTaskExecutor();

        long start = System.nanoTime();

        for (int i = 0; i < threads; i++) {
            executor.submit(() -> {
                long tid = Thread.currentThread().threadId();
                for (int j = 0; j < ops; j++) {
                    // Create a unique URI to force insertion (write-heavy workload)
                    URI uri = URI.create("http://aion.search/p/" + tid + "/" + j);
                    set.add(uri);
                }
            });
        }

        executor.shutdown();
        boolean finished = executor.awaitTermination(5, TimeUnit.MINUTES);
        long end = System.nanoTime();

        if (!finished) {
            System.out.println(name + ": TIMED OUT!");
            return;
        }

        double seconds = (end - start) / 1_000_000_000.0;
        double throughput = (threads * ops) / seconds;

        System.out.printf("%-30s: %8.4f sec | %12.2f ops/sec\n", name, seconds, throughput);
    }
}
