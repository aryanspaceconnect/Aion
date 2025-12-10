import time
import random
import string
from fastapi import FastAPI, Response, Request
from fastapi.responses import HTMLResponse, PlainTextResponse, FileResponse
import uvicorn
import asyncio

app = FastAPI()

# Metrics
metrics = {
    "requests": 0,
    "pages_served": 0,
    "spam_served": 0,
    "start_time": time.time()
}

def generate_random_text(length=100):
    return ''.join(random.choices(string.ascii_letters + ' ', k=length))

@app.middleware("http")
async def add_process_time_header(request: Request, call_next):
    metrics["requests"] += 1
    response = await call_next(request)
    return response

@app.get("/", response_class=HTMLResponse)
def read_root():
    return """
    <html>
        <head><title>Simulated Web Root</title></head>
        <body>
            <h1>Welcome to the Simulated Web</h1>
            <ul>
                <li><a href="/page/1">Normal Page 1</a></li>
                <li><a href="/spam/1">Spam Farm</a></li>
                <li><a href="/js/1">JS Heavy Page</a></li>
                <li><a href="/sitemap.xml">Sitemap</a></li>
            </ul>
        </body>
    </html>
    """

@app.get("/page/{page_id}", response_class=HTMLResponse)
def get_page(page_id: int):
    metrics["pages_served"] += 1
    content = generate_random_text(500)
    links = "".join([f'<li><a href="/page/{random.randint(1, 10000)}">Page {random.randint(1, 10000)}</a></li>' for _ in range(5)])

    return f"""
    <html>
        <head><title>Simulated Page {page_id}</title></head>
        <body>
            <h1>Page {page_id}</h1>
            <p>{content}</p>
            <h3>Links</h3>
            <ul>
                {links}
                <li><a href="/">Back to Root</a></li>
            </ul>
            <img src="/static/test.jpg" alt="A test image" />
            <div class="provenance">Canonical: http://localhost:8000/page/{page_id}</div>
        </body>
    </html>
    """

@app.get("/spam/{spam_id}", response_class=HTMLResponse)
def get_spam(spam_id: int):
    metrics["spam_served"] += 1
    # Generate nearly identical content
    base_content = "Buy cheap watches now! Best price. " * 10
    variation = generate_random_text(10)

    links = "".join([f'<li><a href="/spam/{random.randint(1, 100000)}">Spam {random.randint(1, 100000)}</a></li>' for _ in range(10)])

    return f"""
    <html>
        <head><title>Best Watches {spam_id}</title></head>
        <body>
            <h1>Exclusive Offer {spam_id}</h1>
            <p>{base_content} {variation}</p>
            <ul>{links}</ul>
        </body>
    </html>
    """

@app.get("/js/{js_id}", response_class=HTMLResponse)
def get_js(js_id: int):
    return f"""
    <html>
        <head><title>JS Application {js_id}</title></head>
        <body>
            <div id="content">Loading...</div>
            <script>
                setTimeout(function() {{
                    document.getElementById("content").innerHTML = "<h1>Loaded via JS!</h1><p>This is critical content.</p>";
                }}, 1000);
            </script>
        </body>
    </html>
    """

@app.get("/sitemap.xml", response_class=Response)
def get_sitemap():
    # Return a sitemap with 1000 pages
    xml = '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
    for i in range(1, 101):
        xml += f'  <url><loc>http://localhost:8000/page/{i}</loc><changefreq>daily</changefreq></url>\n'
    xml += '</urlset>'
    return Response(content=xml, media_type="application/xml")

@app.get("/static/test.jpg")
def get_image():
    return FileResponse("sim/static/test.jpg", media_type="image/jpeg")

@app.get("/metrics")
def get_metrics():
    return metrics

if __name__ == "__main__":
    # Use standard port 8000
    uvicorn.run(app, host="0.0.0.0", port=8000)
