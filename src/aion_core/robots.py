from urllib.robotparser import RobotFileParser
from urllib.parse import urlparse

class RobotsVerifier:
    def __init__(self, user_agent="AIONBot"):
        self.user_agent = user_agent
        self.parsers = {}

    def can_fetch(self, url):
        try:
            parsed = urlparse(url)
            base = f"{parsed.scheme}://{parsed.netloc}"

            if base not in self.parsers:
                rp = RobotFileParser()
                rp.set_url(base + "/robots.txt")
                try:
                    rp.read()
                except:
                    pass # Fail open or closed? Let's fail open for now but log.
                self.parsers[base] = rp

            return self.parsers[base].can_fetch(self.user_agent, url)
        except:
            return True
