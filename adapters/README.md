# Adapters & Mock Mode

This directory contains adapters for external services.

## Mock Mode
By default, adapters run in Mock Mode for testing/sandbox environments.

To enable real API calls, set the corresponding environment variable:
- `TWITTER_API_KEY`
- `BING_API_KEY`
- `GOOGLE_API_KEY`

## Example Usage (Python)

```python
from adapters.twitter import TwitterAdapter

# Will return mock data if key is missing
adapter = TwitterAdapter()
tweets = adapter.search("rust lang")
```
