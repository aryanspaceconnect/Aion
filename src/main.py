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
        self.feedback_queue = multiprocessing.Queue()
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
            # Pass the feedback_queue to allow crawlers to feed discovered links back to the Coordinator
            c = CrawlerWorker(self.url_queue, self.result_queue, self.config, i, new_links_queue=self.feedback_queue)
            c.start()
            crawlers.append(c)

        print(f"Coordinator: Launched {num_crawlers} Reality Engines (Crawlers). Monitoring feedback loop...")

        start_time = time.time()

        try:
            # Main Monitoring Loop: The Heart of the System
            while self.enqueued_count < self.max_pages:
                try:
                    # Non-blocking check for new links from the frontier
                    # We process up to 50 batches per loop to keep the queue drained
                    progress_made = False
                    for _ in range(50):
                        if self.feedback_queue.empty():
                            break

                        try:
                            new_links = self.feedback_queue.get_nowait()
                            added_count = 0

                            for link in new_links:
                                if self.enqueued_count >= self.max_pages:
                                    break

                                if link not in self.visited:
                                    self.visited.add(link)
                                    self.url_queue.put(link)
                                    self.enqueued_count += 1
                                    added_count += 1

                            if added_count > 0:
                                progress_made = True
                        except:
                            break

                    if progress_made:
                         # Optional: Log progress periodically
                         # print(f"Reality Expansion: {self.enqueued_count}/{self.max_pages} pages queued.")
                         pass

                    # Check if workers are alive
                    if not indexer.is_alive():
                        print("Indexer died prematurely!")
                        break

                    # If all crawlers die, we should stop too
                    if all(not c.is_alive() for c in crawlers):
                        print("All crawlers have stopped.")
                        break

                    # Wait a bit to avoid busy loop
                    time.sleep(0.5)

                except Exception as e:
                    print(f"Coordinator Loop Error: {e}")
                    time.sleep(1)

            print(f"Coordinator: Goal Reached (Enqueued {self.enqueued_count} pages). Initiating Shutdown Sequence.")

        except KeyboardInterrupt:
            print("Coordinator: Manual Override Detected. Stopping...")

        # Shutdown
        print("Coordinator: Sending termination signals...")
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

    # Note: This coordinator is fully operational with a built-in Frontier Manager loop.
    print(f"Aion Reality Engine: Initializing with max_pages={args.max_pages}")

    coordinator = AionCoordinator(config, args.max_pages)
    coordinator.start()

if __name__ == "__main__":
    main()
