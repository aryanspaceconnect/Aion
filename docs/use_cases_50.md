# AION v3 - 50 Product Use Cases

This document defines 50 concrete product use cases powered by the AION v3 platform.

## 1. Core Search & Discovery
1.  **Official Source Finder**: Uses `trust_score` and `canonical_url` to place official brand pages at #1.
2.  **Dev Documentation Search**: specialized index for code docs (Rust/Python) with version filtering.
3.  **Academic Paper Discovery**: Integrates ArXiv/PubMed adapters to find open-access PDFs.
4.  **News Timeline**: Clusters articles by `timestamp` and `event_entity` to show story evolution.
5.  **Local Event Finder**: Geo-aware ranking for pages with `Schema.org/Event` markup.
6.  **Podcast Search**: Transcripts indexed with timestamp-deep-linking.
7.  **Video Inside Search**: Search within video content via transcript indexing.
8.  **Dataset Finder**: Locates CSV/JSON/Parquet files on open web.
9.  **Gov Data Search**: Prioritizes `.gov` and transparency portals.
10. **Blog Discovery**: Filters for personal/indie web blogs (removes SEO spam farms).

## 2. Trust & Verification
11. **Claim Verifier**: Input a sentence, get "Verified/Debunked/Unproven" with evidence.
12. **Scam Detector**: Browser extension checking `spam_score` of current page.
13. **Deepfake Text Spotter**: Analyze text perplexity to flag AI-generated content without disclosure.
14. **Merchant Trust Score**: Aggregates return policies, reviews, and domain age.
15. **Crypto Token Safety**: Checks contract address against known hacks/scams list.
16. **Phishing Shield**: Real-time homoglyph detection for banking URLs.
17. **Provenance Explorer**: Visual graph showing who first published a piece of info.
18. **Review Aggregator**: Cross-references reviews from multiple platforms to detect bot rings.
19. **Author Credibility Check**: Shows other works by the same author and their citation count.
20. **License Auditor**: Verifies if content usage respects CC/Copyright licenses.

## 3. Commerce & Shopping
21. **Price History Tracker**: Tracks `product_price` over time from snapshots.
22. **Inventory Alert**: Monitors "Out of Stock" status on pages.
23. **Coupon Finder**: Extract valid codes from verifiable sources.
24. **Sustainable Product Search**: Boosts brands with verified ESG reports.
25. **Second-hand Aggregator**: Finds used items across forums/craigslist/ebay.
26. **Visual Product Search**: Search by image similarity for furniture/fashion.
27. **Parts Compatibility**: "Does X fit Y?" answer engine using manual schemas.
28. **Recall Monitor**: Alerts users if searched products have safety recalls.
29. **Subscription Manager**: Identifies recurring billing patterns in user emails (via adapter).
30. **Gift Recommender**: semantic search for "gifts for 10yo who likes space".

## 4. Knowledge Management (Enterprise/Personal)
31. **Personal Research Assistant**: "Agent Connector" that remembers reading history.
32. **Legal Case Precedent**: Search court records (via Adapter).
33. **Patent Prior Art**: Semantic search against patent database.
34. **Internal Wiki Search**: Index Confluence/Notion via Adapters.
35. **Competitor Monitor**: Alert on changes to competitor pricing/landing pages.
36. **Brand Sentiment Tracker**: Aggregates mentions across social adapters.
37. **Regulatory Compliance Watch**: Monitors updates to specific laws/codes.
38. **Dark Web Monitor**: Checks for leaked credentials (hash matching).
39. **Expert Finder**: Identifies top authors in a niche domain.
40. **Trend Spotter**: Bursty keyword detection in specific verticals.

## 5. Developer & AI Agent Tools
41. **RAG Context Provider**: API for LLMs to get grounded facts (`/api/rag?q=...`).
42. **Fact Check API**: For automated content moderation systems.
43. **Entity Resolver**: "Which 'Apple'?" (Fruit vs Corp) disambiguation service.
44. **Link Rot Fixer**: Finds broken links and suggests archived versions.
45. **Text Cleaner API**: "Readability" as a Service.
46. **Structured Data Extractor**: API to turn HTML -> JSON-LD.
47. **Crawl-as-a-Service**: Rent the AION fetcher for specific domain monitoring.
48. **Vector Embedding Service**: Embed text using AION's tuned models.
49. **Dataset Generator**: Create training data from web subsets (e.g., "all rust code").
50. **Global Deduplication Oracle**: Check if a document exists anywhere else on web.
