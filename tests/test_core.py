from src.aion_core.document import Document
from src.aion_core.indexer import Indexer
import os

def test_document_creation():
    doc = Document(url="http://example.com", title="Test", text="Hello world")
    assert doc.id is not None
    assert doc.content_hash is not None

def test_indexer_flow():
    # Use separate DB for test
    test_db = "data/test/meta.db"
    test_idx = "data/test/vec.index"
    if os.path.exists(test_db): os.remove(test_db)
    if os.path.exists(test_idx): os.remove(test_idx)

    idx = Indexer(db_path=test_db, index_path=test_idx)
    doc = Document(url="http://test.com", title="Test Doc", text="Rust is fast")

    idx.add_document(doc)

    # Lexical Search
    results = idx.lexical_search("Rust")
    assert len(results) == 1
    assert results[0].title == "Test Doc"
