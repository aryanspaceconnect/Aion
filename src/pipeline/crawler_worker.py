import requests
from concurrent.futures import ThreadPoolExecutor, as_completed
import multiprocessing
from queue import Empty
from src.aion_core.fetcher import Fetcher
from src.aion_core.spam_detector import SpamDetector
from src.aion_core.robots import RobotsVerifier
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
        self.robots = RobotsVerifier(user_agent="AIONBot/3.0")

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
        imgs = [img['src'] for img in soup.find_all('img', src=True)]

        # Normalize links and images
        abs_links = []
        base_url = self.config['components']['sim_web'].get('url', 'http://localhost') # Fallback

        # Use simple URL joining or logic. For Real Web, we need full resolution.
        # But for SimWeb/Beginner, let's keep it simple or use urllib.parse.urljoin
        from urllib.parse import urljoin

        for l in links:
            abs_links.append(urljoin(url, l))

        abs_imgs = []
        for i in imgs:
            abs_imgs.append(urljoin(url, i))

        return Document(
            url=url,
            title=title,
            text=text,
            links=abs_links,
            images=[{"url": i} for i in abs_imgs]
        )

    def _fetch_image_content(self, url):
        try:
            r = requests.get(url, timeout=2)
            if r.status_code == 200:
                return r.content
        except Exception:
            pass
        return None

    def process_url(self, url):
        if not self.robots.can_fetch(url):
            # print(f"Blocked by robots.txt: {url}")
            return

        # print(f"CrawlerWorker-{self.worker_id}: Fetching {url}")
        try:
            html = self.fetcher.fetch(url)
            if html:
                doc = self.parse(html, url)

                # Fetch Images (if configured)
                # In a real massive crawl, we might do this in a separate stage.
                # For this "Real Web with Images" request, we do it here.
                if self.config.get('crawl_images', False):
                    # Concurrent fetch using ThreadPoolExecutor
                    target_images = doc.images[:5]  # Limit to 5 images per page to avoid death

                    with ThreadPoolExecutor(max_workers=5) as executor:
                        future_to_img = {
                            executor.submit(self._fetch_image_content, img['url']): img
                            for img in target_images
                        }

                        for future in as_completed(future_to_img):
                            img = future_to_img[future]
                            try:
                                data = future.result()
                                if data:
                                    img['data'] = data
                            except Exception:
                                pass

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
        except Exception as e:
            # print(f"CrawlerWorker Error on {url}: {e}")
            pass
