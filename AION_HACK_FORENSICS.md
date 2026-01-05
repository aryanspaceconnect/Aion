# AION v4: Forensic Analysis of the "Synaptic Miswiring" Attack

## 1. Executive Summary
This report details a critical vulnerability discovered in the AION v4 architecture during a "Red Team" penetration test. The attack, dubbed **"Synaptic Miswiring,"** allowed an unprivileged user to exfiltrate Administrator credentials (simulated "Nuclear Codes") by corrupting the in-memory index structure.

**Severity:** CRITICAL
**Impact:** Total System Compromise
**Status:** Patched (v4.1)

---

## 2. The Mechanics of the Instant

To understand the hack, one must understand the exact sequence of events in a healthy system.

### 2.1 The Healthy Synapse (Normal Operation)
When a user requests their profile:
1.  **Cortex Request:** `get_user_profile("hacker")` is called.
2.  **HyperCube Lookup:** The system queries `user_index`. It hashes "hacker" and traverses the Bloom Filters.
3.  **Pointer Retrieval:** The index leaf node returns a `PageID` (e.g., `99`).
4.  **Synaptic Firing:** The `PageCache` receives the request: `get_page(Region:0, Page:99)`.
5.  **Memory Access:** The `NeuronAllocator` retrieves the 4KB block at that address.
6.  **Data Return:** The user sees "Profile: Hacker".

### 2.2 The Miswiring (The Attack)
The attacker simulated a memory corruption event (or a logic bug) that modified the `HyperCubeIndex` directly.

1.  **The Injection:** The attacker overwrote the `PageID` for the key "hacker".
    *   *Before:* `Key="hacker" -> Value=99`
    *   *After:* `Key="hacker" -> Value=0`
2.  **The Trigger:** The attacker called `get_user_profile("hacker")` again.
3.  **The Blind Trust (Pre-Fix):**
    *   The `HyperCubeIndex` successfully found "hacker".
    *   It returned `PageID: 0`.
    *   **Crucial Failure:** The system did not check *who* owns Page 0. It just returned the number.
4.  **The Exfiltration:**
    *   The `PageCache` received `get_page(Region:0, Page:0)`.
    *   Page 0 contains the Admin's "Nuclear Codes."
    *   The `PageCache` faithfully served the data.

---

## 3. Deep Vulnerability Analysis

### 3.1 The "Dumb Muscle" Problem
The `PageCache` and `BlockManager` were designed to be "Muscle"—fast and obedient. They blindly fetched whatever PageID the "Brain" (Index) requested. This separation of concerns, while efficient for performance, proved fatal when the Brain got confused.

---

## 4. Remediation Plan

To fix this, we implemented **Strict Access Control Lists (ACLs)** in the `PageCache`.

### 4.1 The Fix: Synaptic Gatekeepers
We modified the `get_page` signature to require an `AuthToken`.
```cpp
uint8_t* get_page(int region, uint64_t page_id, const AuthToken& token) {
    if (!token.is_admin && region == 0) { // Region 0 = Identity (Admin Only)
        return nullptr; // ACCESS DENIED
    }
    // ... proceed ...
}
```

### 4.2 The Validation Logic
When the attacker now attempts the exploit:
1.  They successfully modify the Index to point to Page 0.
2.  They call `get_user_profile`.
3.  The Index returns `PageID: 0`.
4.  The system calls `get_page(Region:0, Page:0, Token:Guest)`.
5.  **The Gatekeeper:** The `PageCache` sees that a `Guest` token is trying to access `Region 0`.
6.  **The Block:** The request is denied immediately.

### 4.3 Future Work (v5.0)
While ACLs stop this specific attack, we plan to implement **Signed Synapses (HMAC Pointers)** in v5.0. This would cryptographically bind the `PageID` to the `OwnerID`, ensuring that even valid Region accesses cannot be "miswired" to another user's data within the same region.
