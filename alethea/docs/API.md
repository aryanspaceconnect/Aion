# Alethea API Reference

Base URL: `http://localhost:8080`

## Endpoints

### `GET /status`
Check if the engine is running.
**Response:**
```json
{ "status": "running", "version": "1.0" }
```

### `GET /metrics`
Retrieve real-time system and engine metrics.
**Response:**
```json
{
  "crawled": 120,
  "indexed": 45,
  "ram_usage": 15728640,
  "cpu_usage": 2.5,
  "disk_usage": 102400,
  "index_size": 40960,
  "crawl_queue": 0,
  "is_crawling": "true"
}
```

### `POST /crawl/start`
Manually trigger the crawler (uses default seed or queue).
**Response:**
```json
{ "status": "crawl_signal_sent" }
```

### `POST /ai/command`
Send a natural language instruction to the engine.
**Body (Text):**
`Please crawl http://example.com`
**Response:**
```json
{
  "action": "CRAWL",
  "target": "http://example.com",
  "status": "executed"
}
```
**Error Response:**
```json
{ "error": "I didn't understand that command." }
```
