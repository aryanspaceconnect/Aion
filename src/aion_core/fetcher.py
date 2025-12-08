import requests
from typing import Optional

class Fetcher:
    def __init__(self, use_native=True):
        self.use_native = use_native
        self.native_module = None
        if self.use_native:
            try:
                import rust_fetcher
                self.native_module = rust_fetcher
                # print("Initialized Native Rust Fetcher")
            except ImportError:
                print("Rust fetcher not found, falling back to Python requests.")
                self.use_native = False

    def fetch(self, url: str) -> Optional[str]:
        if self.use_native and self.native_module:
            try:
                return self.native_module.fetch_url(url)
            except Exception as e:
                print(f"Native fetch failed: {e}")
                return None
        else:
            try:
                resp = requests.get(url, timeout=5)
                if resp.status_code == 200:
                    return resp.text
            except Exception as e:
                print(f"Python fetch failed: {e}")
            return None
