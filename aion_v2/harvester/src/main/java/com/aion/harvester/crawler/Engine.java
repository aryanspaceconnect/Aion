package com.aion.harvester.crawler;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.time.Duration;
import java.util.Collections;
import java.util.HashSet;
import java.util.Set;
import java.util.concurrent.*;
import java.util.logging.Logger;

/**
 * AION Harvester Engine.
 *
 * FIRST PRINCIPLES:
 * 1. Concurrency: Java 21 Virtual Threads allow 1M+ concurrent tasks.
 * 2. Throughput: Limited only by bandwidth and politeness, not CPU context switching.
 * 3. Architecture: Seed Queue -> Worker Pool -> Fetch -> Parse -> Store.
 */
public class Engine {
    private static final Logger logger = Logger.getLogger(Engine.class.getName());

    // Config
    private static final int WORKER_COUNT = 1000; // Virtual Threads
    private static final Duration TIMEOUT = Duration.ofSeconds(10);
    private static final String USER_AGENT = "AionBot/1.0 (+http://aion.search/bot)";

    // State
    private final BlockingQueue<URI> frontier = new LinkedBlockingQueue<>();
    private final Set<URI> visited = Collections.synchronizedSet(new HashSet<>());
    private final ExecutorService executor;
    private final HttpClient client;

    // Components
    // private final RobotsParser robots;
    // private final AionLexer lexer;
    // private final IpcBridge bridge;

    public Engine() {
        // Use Virtual Threads for massive concurrency
        this.executor = Executors.newVirtualThreadPerTaskExecutor();

        this.client = HttpClient.newBuilder()
                .connectTimeout(TIMEOUT)
                .followRedirects(HttpClient.Redirect.NORMAL)
                .version(HttpClient.Version.HTTP_2) // Prefer H2
                .build();
    }

    public void start() {
        logger.info("[AION] Harvester Engine Starting...");

        // Seed
        frontier.add(URI.create("https://en.wikipedia.org/wiki/Main_Page"));
        frontier.add(URI.create("https://news.ycombinator.com/"));

        // Launch Workers
        for (int i = 0; i < WORKER_COUNT; i++) {
            executor.submit(this::workerLoop);
        }
    }

    public void stop() {
        executor.shutdownNow();
    }

    private void workerLoop() {
        while (!Thread.currentThread().isInterrupted()) {
            try {
                URI url = frontier.take(); // Block until URL available

                if (!visited.add(url)) continue; // Atomic check-and-set needed in prod
                if (!shouldCrawl(url)) continue;

                process(url);

                // Politeness delay (Simplified)
                Thread.sleep(100);

            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                break;
            } catch (Exception e) {
                logger.warning("Error processing: " + e.getMessage());
            }
        }
    }

    private void process(URI url) {
        try {
            HttpRequest req = HttpRequest.newBuilder()
                    .uri(url)
                    .header("User-Agent", USER_AGENT)
                    .GET()
                    .build();

            // Blocking call (cheap in Virtual Threads)
            HttpResponse<String> res = client.send(req, HttpResponse.BodyHandlers.ofString());

            if (res.statusCode() == 200) {
                String html = res.body();

                // 1. Send to Core for Indexing (IPC)
                // bridge.sendDocument(url.toString(), html);

                // 2. Extract Links
                // List<URI> links = lexer.extractLinks(html, url);
                // for (URI link : links) {
                //    if (!visited.contains(link)) frontier.add(link);
                // }

                logger.info("Crawled: " + url + " (" + html.length() + " bytes)");
            }

        } catch (Exception e) {
            logger.warning("Failed to fetch " + url + ": " + e.getMessage());
        }
    }

    private boolean shouldCrawl(URI url) {
        // 1. Check Robots.txt (Cache)
        // 2. Check Domain Blocklist
        // 3. Check Depth Limit
        return url.getScheme().startsWith("http");
    }

    public static void main(String[] args) {
        Engine engine = new Engine();
        engine.start();

        // Keep alive
        try {
            Thread.sleep(Long.MAX_VALUE);
        } catch (InterruptedException e) {
            engine.stop();
        }
    }
}
