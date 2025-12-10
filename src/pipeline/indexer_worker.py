import multiprocessing
from queue import Empty
import time
from src.aion_core.indexer import Indexer
from src.aion_core.storage import LocalBlobStorage

class IndexerWorker(multiprocessing.Process):
    def __init__(self, result_queue, config):
        super().__init__()
        self.result_queue = result_queue
        self.config = config
        self.indexer = None
        self.storage = None
        self.documents_indexed = 0

    def run(self):
        print("IndexerWorker: Starting...")
        # Initialize Indexer ONLY here. It owns the DB and FAISS.
        # This guarantees single-threaded access to these resources.
        self.indexer = Indexer()
        self.storage = LocalBlobStorage()

        while True:
            try:
                doc = self.result_queue.get(timeout=2)
                if doc == "STOP":
                    break

                self.process_doc(doc)
            except Empty:
                continue
            except Exception as e:
                print(f"IndexerWorker: Error {e}")

        print(f"IndexerWorker: Stopped. Total indexed: {self.documents_indexed}")

    def process_doc(self, doc):
        # 1. Store Blob
        self.storage.save(doc.id, doc.text.encode())

        # 1b. Store Images
        if hasattr(doc, 'images'):
            for i, img in enumerate(doc.images):
                if 'data' in img and img['data']:
                    # Simple naming strategy: doc_id_img_i.jpg
                    # In prod, hash the content.
                    img_name = f"{doc.id}_img_{i}.bin"
                    self.storage.save(img_name, img['data'])

        # 2. Update Indices
        self.indexer.add_document(doc)
        self.documents_indexed += 1

        if self.documents_indexed % 100 == 0:
            print(f"IndexerWorker: Indexed {self.documents_indexed} documents.")
