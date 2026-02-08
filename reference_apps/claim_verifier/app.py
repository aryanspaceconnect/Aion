from fastapi import FastAPI
from pydantic import BaseModel
from typing import List

app = FastAPI(title="AION Claim Verifier")

class ClaimRequest(BaseModel):
    text: str

class Verdict(BaseModel):
    claim: str
    status: str  # Verified, Debunked, Unproven
    confidence: float
    evidence: List[dict]

@app.post("/api/verify", response_model=Verdict)
def verify_claim(req: ClaimRequest):
    # Stub logic for sandbox
    # In prod: Embed claim -> Vector Search -> Rerank pairs -> NLI Model

    status = "Unproven"
    confidence = 0.5
    evidence = []

    if "earth is flat" in req.text.lower():
        status = "Debunked"
        confidence = 0.99
        evidence = [{"source": "NASA", "snippet": "Images from space confirm spherical Earth."}]
    elif "rust" in req.text.lower():
        status = "Verified"
        confidence = 0.95
        evidence = [{"source": "Rust Lang", "snippet": "Rust is memory safe."}]

    return Verdict(
        claim=req.text,
        status=status,
        confidence=confidence,
        evidence=evidence
    )
