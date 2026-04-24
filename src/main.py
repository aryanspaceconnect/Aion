import argparse
import yaml
import time
import multiprocessing
import sys
from queue import Empty
from src.pipeline.crawler_worker import CrawlerWorker
from src.pipeline.indexer_worker import IndexerWorker

class AionCoordinator:
    def __init__(self, config, max_pages):
        self.config = config
        self.max_pages = max_pages
        self.url_queue = multiprocessing.Queue()
        self.result_queue = multiprocessing.Queue()
        self.frontier_queue = multiprocessing.Queue()  # Feedback loop queue
        self.visited = set()
        self.enqueued_count = 0
        self.active_workers = 0

    def start(self):
        start_url = self.config['components']['sim_web']['url']
        print(f"\n--- AION COORDINATOR: INITIALIZING ---")
        print(f"Target: {start_url}")
        print(f"Goal: {self.max_pages} pages")

        # Seed the frontier
        self.url_queue.put(start_url)
        self.visited.add(start_url)
        self.enqueued_count = 1

        # Start Indexer (1 Consumer)
        indexer = IndexerWorker(self.result_queue, self.config)
        indexer.start()
        print(f"Indexer initialized.")

        # Start Crawlers (N Producers)
        num_crawlers = 4  # Could make configurable based on CPU count
        crawlers = []
        for i in range(num_crawlers):
            # Pass frontier_queue as new_links_queue to enable feedback loop
            c = CrawlerWorker(self.url_queue, self.result_queue, self.config, i, new_links_queue=self.frontier_queue)
            c.start()
            crawlers.append(c)

        self.active_workers = num_crawlers
        print(f"Launched {num_crawlers} CrawlerWorkers.")
        print(f"--- FEEDBACK LOOP ENGAGED ---\n")

        start_time = time.time()
        docs_processed = 0 # Currently we don't track completed docs here directly unless we peek result_queue or use a counter
        # To track progress, we can rely on enqueued_count vs max_pages,
        # or implement a shared value. For simplicity and robustness, let's track enqueued URLs.

        try:
            while self.enqueued_count < self.max_pages:
                # 1. Check for new links from Crawlers
                try:
                    # Get a batch of links (list of strings)
                    new_links = self.frontier_queue.get(timeout=1.0)

                    if new_links == "STOP":
                        break

                    # 2. Process new links
                    for link in new_links:
                        if link not in self.visited:
                            if self.enqueued_count >= self.max_pages:
                                break

                            self.visited.add(link)
                            self.url_queue.put(link)
                            self.enqueued_count += 1

                except Empty:
                    # No new links yet, check for timeout/stalls
                    pass

                # 3. Status Update (Visual heartbeat)
                elapsed = time.time() - start_time
                status = f"\r[Running] Time: {elapsed:.1f}s | Enqueued: {self.enqueued_count}/{self.max_pages} | Visited: {len(self.visited)}"
                sys.stdout.write(status)
                sys.stdout.flush()

                # Check if workers are alive (basic health check)
                if not any(c.is_alive() for c in crawlers):
                    print("\nAll crawlers died unexpectedly.")
                    break

                if not indexer.is_alive():
                    print("\nIndexer died unexpectedly.")
                    break

        except KeyboardInterrupt:
            print("\nCoordinator: Interrupted by user.")

        print(f"\n\n--- CRAWL COMPLETE (or limit reached) ---")
        print(f"Total Enqueued: {self.enqueued_count}")
        print(f"Total Visited Set Size: {len(self.visited)}")

        # Shutdown Sequence
        print("Shutting down workers...")

        # Stop Crawlers
        for _ in crawlers: self.url_queue.put("STOP")
        for c in crawlers: c.join()

        # Stop Indexer
        self.result_queue.put("STOP")
        indexer.join()

        print("Coordinator: Shutdown complete.")

def main():
    # Force 'spawn' context to avoid fork safety issues with FAISS/GRPC
    multiprocessing.set_start_method('spawn', force=True)

    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default="configs/profiles/dev.yaml")
    parser.add_argument("--mode", default="dev")
    parser.add_argument("--max-pages", type=int, default=50)
    args = parser.parse_args()

    with open(args.config) as f:
        config = yaml.safe_load(f)

    # Instantiate and run the Coordinator
    coordinator = AionCoordinator(config, args.max_pages)
    coordinator.start()

if __name__ == "__main__":
    main()
