from abc import ABC, abstractmethod
import os
import shutil

class BlobStorage(ABC):
    @abstractmethod
    def save(self, doc_id: str, content: bytes):
        pass

    @abstractmethod
    def load(self, doc_id: str) -> bytes:
        pass

class LocalBlobStorage(BlobStorage):
    def __init__(self, base_path="data/storage"):
        self.base_path = base_path
        os.makedirs(base_path, exist_ok=True)

    def save(self, doc_id: str, content: bytes):
        path = os.path.join(self.base_path, doc_id)
        with open(path, "wb") as f:
            f.write(content)

    def load(self, doc_id: str) -> bytes:
        path = os.path.join(self.base_path, doc_id)
        with open(path, "rb") as f:
            return f.read()

class GoogleCloudStorage(BlobStorage):
    def __init__(self, bucket_name: str, api_key: str = None):
        self.bucket_name = bucket_name
        self.api_key = api_key
        # In future: import google.cloud.storage

    def save(self, doc_id: str, content: bytes):
        # Stub
        print(f"GCS-STUB: Would upload {doc_id} to {self.bucket_name}")

    def load(self, doc_id: str) -> bytes:
        # Stub
        return b""
