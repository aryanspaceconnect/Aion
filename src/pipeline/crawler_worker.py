import multiprocessing
from queue import Empty
import time
import asyncio
from src.aion_core.fetcher import Fetcher
from src.aion_core.spam_detector import SpamDetector
from bs4 import BeautifulSoup
from src.aion_core.document import Document

class CrawlerWorker(multiprocessing.Process):
    def __init__(self, url_queue, result_queue, config, worker_id, new_links_queue=None):
        super().__init__()
        self.url_queue = url_queue
        self.result_queue = result_queue
        self.new_links_queue = new_links_queue
        self.config = config
        self.worker_id = worker_id
        self.fetcher = None
        self.spam_detector = None

    def run(self):
        # Initialize resources inside the process
        print(f"CrawlerWorker-{self.worker_id}: Starting...")
        self.fetcher = Fetcher(use_native=(self.config['components']['fetcher']['type'] == 'rust_native'))
        self.spam_detector = SpamDetector()

        # We can use asyncio here for concurrency *within* the worker if we want,
        # but for simplicity and robustness in this refactor, let's stick to a tight synchronous loop per worker
        # and scale by adding more worker processes. This avoids the async+thread segfault risk entirely.

        while True:
            try:
                url = self.url_queue.get(timeout=2)
                if url == "STOP":
                    break

                self.process_url(url)
            except Empty:
                continue
            except Exception as e:
                print(f"CrawlerWorker-{self.worker_id}: Error {e}")

        print(f"CrawlerWorker-{self.worker_id}: Stopped.")

    def parse(self, html, url):
        # Lightweight parse
        soup = BeautifulSoup(html, 'html.parser')
        title = soup.title.string if soup.title else "No Title"
        text = soup.get_text()
        links = [a['href'] for a in soup.find_all('a', href=True)]

        # Normalize links
        abs_links = []
        base_url = self.config['components']['sim_web']['url']
        for l in links:
            if l.startswith('/'):
                abs_links.append(base_url.rstrip('/') + l)
            elif l.startswith('http'):
                abs_links.append(l)

        return Document(
            url=url,
            title=title,
            text=text,
            links=abs_links
        )

    def process_url(self, url):
        # print(f"CrawlerWorker-{self.worker_id}: Fetching {url}")
        html = self.fetcher.fetch(url)
        if html:
            doc = self.parse(html, url)

            # Spam Check
            score = self.spam_detector.check(doc)
            doc.meta['spam_score'] = score

            if score > 0.85:
                # print(f"Spam discarded: {url}")
                pass
            else:
                self.result_queue.put(doc)
                if self.new_links_queue and doc.links:
                    self.new_links_queue.put(doc.links)
