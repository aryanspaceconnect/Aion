from fastapi import FastAPI, HTTPException
from fastapi.staticfiles import StaticFiles
from fastapi.responses import HTMLResponse
from pydantic import BaseModel
from typing import List, Optional
import sys
import os

# Add root to path to import core
sys.path.append(os.getcwd())
from src.aion_core.indexer import Indexer

app = FastAPI(title="AION Search Console")

# Initialize Core (Shared Index)
indexer = Indexer()

class SearchResponse(BaseModel):
    results: List[dict]
    latency_ms: float

@app.get("/api/search")
def search(q: str):
    import time
    start = time.time()

    # 1. Lexical Search (SQLite)
    docs = indexer.lexical_search(q)

    # 2. Mock Provenance/Explanation
    results = []
    for doc in docs:
        results.append({
            "title": doc.title,
            "url": doc.url,
            "snippet": doc.text[:150] + "...",
            "provenance": {
                "source": "Simulated Web",
                "trust_score": 0.95,
                "badges": ["canonical"] if "canonical" in doc.url else []
            },
            "explanation": "Matched query terms in title and body."
        })

    latency = (time.time() - start) * 1000
    return {"results": results, "latency_ms": latency}

@app.get("/", response_class=HTMLResponse)
def read_root():
    return """
    <!DOCTYPE html>
    <html>
    <head>
        <title>AION Search Console</title>
        <script src="https://cdn.tailwindcss.com"></script>
    </head>
    <body class="bg-slate-900 text-white min-h-screen p-10">
        <div class="max-w-4xl mx-auto">
            <h1 class="text-4xl font-bold mb-8 text-cyan-400">AION v3 <span class="text-sm text-gray-500">Master Builder</span></h1>

            <div class="flex gap-4 mb-8">
                <input type="text" id="query" class="flex-1 p-4 rounded bg-slate-800 border border-slate-700 focus:border-cyan-500 outline-none" placeholder="Search the infinite index..." onkeydown="if(event.key==='Enter') search()">
                <button onclick="search()" class="bg-cyan-600 hover:bg-cyan-500 px-8 rounded font-bold">Search</button>
            </div>

            <div id="results" class="space-y-6"></div>
        </div>

        <script>
            async function search() {
                const q = document.getElementById('query').value;
                const res = await fetch(`/api/search?q=${encodeURIComponent(q)}`);
                const data = await res.json();

                const container = document.getElementById('results');
                container.innerHTML = '';

                data.results.forEach(r => {
                    const div = document.createElement('div');
                    div.className = 'bg-slate-800 p-6 rounded border border-slate-700 hover:border-slate-600 transition';
                    div.innerHTML = `
                        <div class="flex items-center gap-2 mb-2">
                            <span class="bg-green-900 text-green-300 text-xs px-2 py-0.5 rounded">TRUSTED</span>
                            <a href="${r.url}" class="text-sm text-gray-400 hover:text-white truncate">${r.url}</a>
                        </div>
                        <h3 class="text-xl font-bold text-cyan-300 mb-2"><a href="${r.url}">${r.title}</a></h3>
                        <p class="text-gray-300 mb-4">${r.snippet}</p>
                        <div class="text-xs text-gray-500 border-t border-slate-700 pt-2 flex justify-between">
                            <span>Why: ${r.explanation}</span>
                            <span>latency: ${data.latency_ms.toFixed(2)}ms</span>
                        </div>
                    `;
                    container.appendChild(div);
                });
            }
        </script>
    </body>
    </html>
    """

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8001)
