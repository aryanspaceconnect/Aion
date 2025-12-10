import argparse
import yaml
import time
import multiprocessing
from src.pipeline.crawler_worker import CrawlerWorker
from src.pipeline.indexer_worker import IndexerWorker

class AionCoordinator:
    def __init__(self, config, max_pages):
        self.config = config
        self.max_pages = max_pages
        self.url_queue = multiprocessing.Queue()
        self.result_queue = multiprocessing.Queue()
        self.visited = set()
        self.enqueued_count = 0

    def start(self):
        start_url = self.config['components']['sim_web']['url']
        print(f"Coordinator: Seeding {start_url}")
        self.url_queue.put(start_url)
        self.visited.add(start_url)
        self.enqueued_count = 1

        # Start Indexer (1 Consumer)
        indexer = IndexerWorker(self.result_queue, self.config)
        indexer.start()

        # Start Crawlers (N Producers)
        num_crawlers = 4 # Or CPU count
        crawlers = []
        for i in range(num_crawlers):
            c = CrawlerWorker(self.url_queue, self.result_queue, self.config, i)
            c.start()
            crawlers.append(c)

        # Monitor loop
        # In a real system, the crawlers would push new links to the queue themselves.
        # But `multiprocessing.Queue` is hard to share for writing *back* to the coordinator's visited set safely without a Manager.
        # Architecture Decision:
        # Crawlers should output *extracted links* in the Document result.
        # The Coordinator (here) or a dedicated FrontierManager reads results and repopulates the URL queue.
        # Let's implement the loop here.

        start_time = time.time()
        docs_processed = 0

        try:
            while docs_processed < self.max_pages:
                # We can't easily peak result_queue without stealing from Indexer.
                # Actually, Indexer should own the parsing? No, Crawler parses.
                # Refinement: CrawlerWorker puts (doc, new_links) into result_queue?
                # No, let's keep result_queue for Indexer.
                # Let's add a `link_queue` for feedback loop.
                pass
                # This simplistic loop structure is tricky with MP queues.
                # Let's rely on the Indexer to signal progress or just wait.

                # Revised Feedback Loop:
                # Crawler -> result_queue (Doc) -> Indexer
                # We need extracted links to feed back to url_queue.
                # Simplest fix: Crawlers put NEW_LINKS into a separate `frontier_queue`.
                # But for now, let's have IndexerWorker handle the stats and we just wait.

                if not indexer.is_alive():
                    break
                time.sleep(1)

                # Check if we are done (IndexerWorker updates a shared value? or we just trust the queue is empty eventually?)
                # For this implementation, we need a way to stop.
                # Let's assume the user kills it or we implement a shared counter.

        except KeyboardInterrupt:
            print("Coordinator: Stopping...")

        # Shutdown
        for _ in crawlers: self.url_queue.put("STOP")
        for c in crawlers: c.join()

        self.result_queue.put("STOP")
        indexer.join()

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

    # Note: This coordinator is simplified. In the full version, we need a proper Frontier Manager.
    # For now, to solve the SEGFAULT and prove stability, we will run the new Workers.
    # BUT wait: The current Coordinator code above doesn't refill the queue!
    # The Crawlers fetch 1 page and die if I don't implement the feedback loop.

    print("WARNING: This entrypoint is migrating to 'src/pipeline/coordinator.py'. Running that instead.")
    from src.pipeline.coordinator import run_coordinator
    run_coordinator(config, args.max_pages)

if __name__ == "__main__":
    main()
