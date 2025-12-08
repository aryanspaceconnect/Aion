from fastapi import FastAPI, HTTPException
import requests
from bs4 import BeautifulSoup
from pydantic import BaseModel

app = FastAPI(title="AION Clean Reader")

class CleanRequest(BaseModel):
    url: str

@app.post("/api/clean")
def clean_page(req: CleanRequest):
    try:
        # Simulate fetch
        resp = requests.get(req.url, timeout=5)
        soup = BeautifulSoup(resp.text, 'html.parser')

        # Remove clutter
        for tag in soup(['script', 'style', 'nav', 'footer', 'iframe']):
            tag.decompose()

        title = soup.title.string if soup.title else "Untitled"
        body = soup.get_text(separator='\n\n')

        return {
            "title": title,
            "content": body[:2000],  # Truncate for demo
            "original_url": req.url,
            "mode": "AION_CLEAN_V1"
        }
    except Exception as e:
        raise HTTPException(status_code=400, detail=str(e))
