import faiss
import numpy as np
import sqlite3
import json
import os
from typing import List, Dict
from .document import Document

class Indexer:
    def __init__(self, db_path="data/dev/metadata.db", index_path="data/dev/vector.index"):
        self.db_path = db_path
        self.index_path = index_path

        os.makedirs(os.path.dirname(db_path), exist_ok=True)

        # Metadata Store (SQLite)
        # check_same_thread=False is needed for multi-threaded/async access in Dev
        self.conn = sqlite3.connect(db_path, check_same_thread=False)
        self.cursor = self.conn.cursor()
        self.cursor.execute("""
            CREATE TABLE IF NOT EXISTS documents (
                id TEXT PRIMARY KEY,
                url TEXT,
                title TEXT,
                text TEXT,
                meta JSON
            )
        """)
        self.conn.commit()

        # Vector Store (FAISS)
        self.dimension = 384  # Example dimension (e.g. for small embeddings)
        if os.path.exists(index_path):
            self.index = faiss.read_index(index_path)
        else:
            self.index = faiss.IndexFlatL2(self.dimension)

    def add_document(self, doc: Document, embedding: np.ndarray = None):
        # 1. Store Metadata
        self.cursor.execute(
            "INSERT OR REPLACE INTO documents (id, url, title, text, meta) VALUES (?, ?, ?, ?, ?)",
            (doc.id, doc.url, doc.title, doc.text, json.dumps(doc.meta))
        )
        self.conn.commit()

        # 2. Store Vector (Mock embedding if none provided)
        if embedding is None:
            # Generate random embedding for proof of concept
            embedding = np.random.rand(self.dimension).astype('float32')
        else:
            embedding = embedding.astype('float32')

        self.index.add(np.array([embedding]))

        # Save index (periodically in real app)
        faiss.write_index(self.index, self.index_path)

    def search(self, query_embedding: np.ndarray, k=5):
        D, I = self.index.search(np.array([query_embedding.astype('float32')]), k)
        results = []
        for idx in I[0]:
            if idx == -1: continue
            # Map index ID to document (This is a simplified assumption where doc ID maps linearly to index ID,
            # in production we need an ID map)
            # For now, we will just fetch recent docs or implement a mapping table.
            # Simplified: Just return dummy search results for this PoC or fix the ID mapping.
            pass

        return D, I

    def lexical_search(self, query: str):
        # Simple LIKE search for Dev Profile
        self.cursor.execute("SELECT * FROM documents WHERE text LIKE ?", (f"%{query}%",))
        rows = self.cursor.fetchall()
        docs = []
        for r in rows:
            docs.append(Document(
                id=r[0], url=r[1], title=r[2], text=r[3], meta=json.loads(r[4])
            ))
        return docs
