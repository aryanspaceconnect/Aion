from fastapi import FastAPI
from pydantic import BaseModel
from typing import List

app = FastAPI(title="AION Merchant Comparator")

class ProductRequest(BaseModel):
    product_name: str

@app.get("/api/compare")
def compare_prices(q: str):
    # Mock data
    return {
        "canonical_product": q,
        "offers": [
            {"merchant": "Store A", "price": 99.99, "trust": "High", "link": "http://store-a.com/item"},
            {"merchant": "Store B", "price": 89.50, "trust": "Medium", "link": "http://store-b.com/item"},
            {"merchant": "FakeStore", "price": 10.00, "trust": "Scam", "link": "http://fakestore.com/item"},
        ],
        "recommendation": "Store B offers best value with acceptable trust."
    }
