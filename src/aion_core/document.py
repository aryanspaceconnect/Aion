from pydantic import BaseModel, Field
from typing import List, Optional, Dict
from datetime import datetime
import hashlib

class Document(BaseModel):
    id: str = Field(default_factory=lambda: "")
    url: str
    canonical_url: Optional[str] = None
    title: str
    text: str
    links: List[str] = []
    images: List[Dict] = []  # List of {url: str, data: bytes (optional), path: str}
    meta: Dict = {}
    timestamp: datetime = Field(default_factory=datetime.now)
    content_hash: str = ""

    def __init__(self, **data):
        super().__init__(**data)
        if not self.content_hash:
            self.content_hash = hashlib.sha256(self.text.encode()).hexdigest()
        if not self.id:
            self.id = hashlib.sha256(self.url.encode()).hexdigest()
        if not self.canonical_url:
            self.canonical_url = self.url
