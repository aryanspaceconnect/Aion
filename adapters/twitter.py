import os

class TwitterAdapter:
    def __init__(self):
        self.api_key = os.getenv("TWITTER_API_KEY")
        self.mock_mode = self.api_key is None

    def search(self, query):
        if self.mock_mode:
            return self._mock_response(query)
        else:
            # Real implementation would go here
            raise NotImplementedError("Real API not connected")

    def _mock_response(self, query):
        return [
            {"id": "123", "text": f"Mock tweet about {query}", "user": "sim_user"}
        ]
