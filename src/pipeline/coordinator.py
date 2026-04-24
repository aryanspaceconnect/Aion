import multiprocessing
import time
import yaml
from src.pipeline.crawler_worker import CrawlerWorker
from src.pipeline.indexer_worker import IndexerWorker

class FrontierManager(multiprocessing.Process):
    def __init__(self, new_links_queue, url_queue, max_pages, start_url):
        super().__init__()
        self.new_links_queue = new_links_queue
        self.url_queue = url_queue
        self.max_pages = max_pages
        self.start_url = start_url
        self.visited = set()
        self.count = 0

    def run(self):
        print("FrontierManager: Starting...")
        self.url_queue.put(self.start_url)
        self.visited.add(self.start_url)
        self.count = 1

        while self.count < self.max_pages:
            try:
                # Get batch of links
                links = self.new_links_queue.get(timeout=5)
                if links == "STOP":
                    break

                for link in links:
                    if link not in self.visited:
                        self.visited.add(link)
                        self.url_queue.put(link)
                        self.count += 1
                        if self.count >= self.max_pages:
                            break
            except:
                continue

        print(f"FrontierManager: Reached max pages {self.count}")
        # Signal stop
        self.url_queue.put("STOP")

def run_coordinator(config, max_pages):
    url_queue = multiprocessing.Queue()
    result_queue = multiprocessing.Queue()
    new_links_queue = multiprocessing.Queue()

    # 1. Frontier
    frontier = FrontierManager(new_links_queue, url_queue, max_pages, config['components']['sim_web']['url'])
    frontier.start()

    # 2. Indexer
    indexer = IndexerWorker(result_queue, config)
    indexer.start()

    # 3. Crawlers
    crawlers = []
    for i in range(4):
        # Modified CrawlerWorker to put links in new_links_queue
        c = CrawlerWorker(url_queue, result_queue, config, i, new_links_queue=new_links_queue)
        c.start()
        crawlers.append(c)

    frontier.join()

    # Shutdown sequence
    print("Coordinator: Shutting down workers...")
    for _ in crawlers: url_queue.put("STOP")
    for c in crawlers: c.join()
    result_queue.put("STOP")
    indexer.join()
