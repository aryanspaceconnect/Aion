import re
from typing import Dict

class SpamDetector:
    def __init__(self):
        # Heuristics setup
        self.spam_keywords = {"buy", "cheap", "viagra", "watch", "crypto", "free", "winner"}
        self.homoglyphs = {
            "a": ["à", "á", "â", "ã", "ä", "å"],
            "o": ["ò", "ó", "ô", "õ", "ö"],
            "e": ["è", "é", "ê", "ë"],
            "i": ["ì", "í", "î", "ï"],
        }

    def check(self, doc) -> float:
        score = 0.0

        # 1. Text Analysis
        text_lower = doc.text.lower()
        keyword_hits = 0
        words = text_lower.split()
        if len(words) < 5:
            score += 0.5  # Thin content

        for word in words:
            if word in self.spam_keywords:
                keyword_hits += 1

        if len(words) > 0 and (keyword_hits / len(words)) > 0.1:
            score += 0.8  # Keyword stuffing

        # 2. Link Density
        if len(doc.text) > 0:
            # Approx link density
            link_char_count = sum(len(l) for l in doc.links)
            # Relaxed threshold: link density must be > 2x text length
            if link_char_count > (len(doc.text) * 2):
                score += 0.6  # Link farm

        # 3. URL/Homoglyph Check
        for char in doc.url:
            for k, v in self.homoglyphs.items():
                if char in v:
                    score += 0.9  # Potential homoglyph attack

        return min(score, 1.0)
