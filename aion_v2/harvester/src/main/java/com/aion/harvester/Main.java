package com.aion.harvester;

import com.aion.harvester.parser.AionLexer;
import com.aion.harvester.graph.GraphBuilder;
import java.io.IOException;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class Main {
    public static void main(String[] args) {
        System.out.println("[AION HARVESTER] Starting Ingestion Engine...");

        // Setup Components
        AionLexer lexer = new AionLexer();
        GraphBuilder graph = new GraphBuilder();

        // Java 21 Virtual Threads (Project Loom) ideal for IO-bound crawling
        // For Java 11/17 compat in sandbox, using standard FixedThreadPool
        ExecutorService crawlerPool = Executors.newFixedThreadPool(10);

        HttpClient client = HttpClient.newHttpClient();

        // Seed URLs
        String[] seeds = {"http://localhost:8080/page1.html"};

        for (String seed : seeds) {
            crawlerPool.submit(() -> {
                try {
                    System.out.println("Crawling: " + seed);
                    HttpRequest request = HttpRequest.newBuilder().uri(URI.create(seed)).build();
                    HttpResponse<String> response = client.send(request, HttpResponse.BodyHandlers.ofString());

                    String html = response.body();
                    var tokens = lexer.tokenize(html);

                    System.out.println("Extracted " + tokens.size() + " tokens from " + seed);

                    for (var token : tokens) {
                        if (token.isLink) {
                            graph.addEdge(seed, token.text);
                        } else {
                            // Send to Aion Core (C++) via IPC
                            // Placeholder: System.out.println("Ingesting Term: " + token.text);
                        }
                    }

                } catch (Exception e) {
                    e.printStackTrace();
                }
            });
        }

        // Keep alive for prototype
        try { Thread.sleep(5000); } catch (InterruptedException e) {}

        crawlerPool.shutdown();
        System.out.println("[AION HARVESTER] Cycle Complete.");
    }
}
