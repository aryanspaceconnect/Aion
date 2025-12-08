import argparse
import yaml
import time
from bs4 import BeautifulSoup
from collections import deque
from src.aion_core.fetcher import Fetcher
from src.aion_core.indexer import Indexer
from src.aion_core.document import Document

class AionOrchestrator:
    def __init__(self, config):
        self.config = config
        self.fetcher = Fetcher(use_native=(config['components']['fetcher']['type'] == 'rust_native'))
        self.indexer = Indexer()
        self.visited = set()
        self.queue = deque()
        self.documents_indexed = 0

    def parse(self, html, url):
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

    def run_crawl(self, start_url, max_pages=50):
        print(f"Starting crawl from {start_url}...")
        self.queue.append(start_url)

        while self.queue and len(self.visited) < max_pages:
            url = self.queue.popleft()
            if url in self.visited:
                continue

            self.visited.add(url)
            html = self.fetcher.fetch(url)

            if html:
                doc = self.parse(html, url)
                self.indexer.add_document(doc)
                self.documents_indexed += 1

                # print(f"Indexed: {doc.title} ({url})")

                for link in doc.links:
                    if link not in self.visited:
                        self.queue.append(link)
            # time.sleep(0.01)

    def search(self, query):
        return self.indexer.lexical_search(query)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default="configs/profiles/dev.yaml")
    parser.add_argument("--mode", default="dev")
    args = parser.parse_args()

    with open(args.config) as f:
        config = yaml.safe_load(f)

    print(f"Running AION v3 in {args.mode} mode with profile {config['profile_name']}")

    if args.mode == 'dev':
        orchestrator = AionOrchestrator(config)

        start_time = time.time()
        orchestrator.run_crawl(config['components']['sim_web']['url'], max_pages=50)
        end_time = time.time()

        print(f"\nCrawl complete. Fetched {orchestrator.documents_indexed} pages in {end_time - start_time:.2f}s")

        # Test Search
        query = "Page"
        results = orchestrator.search(query)
        print(f"Search for '{query}' found {len(results)} results.")
        if results:
            print(f"Top result: {results[0].title}")

        # Output metrics to file for acceptance report
        with open("acceptance_report/latest_run.json", "w") as f:
            f.write(f'{{"pages": {orchestrator.documents_indexed}, "time": {end_time - start_time}, "results": {len(results)}}}')

if __name__ == "__main__":
    main()
