// AION SDK for Aura Integration
// Usage:
// const aion = new AionSDK({ apiKey: '...' });
// const results = await aion.search('query');

class AionSDK {
    constructor(config) {
        self.baseUrl = config.baseUrl || 'https://api.aion.network';
        self.apiKey = config.apiKey;
    }

    async search(query) {
        const resp = await fetch(`${self.baseUrl}/v1/search?q=${encodeURIComponent(query)}`, {
            headers: {
                'Authorization': `Bearer ${self.apiKey}`
            }
        });
        return await resp.json();
    }

    async verify(claim) {
         const resp = await fetch(`${self.baseUrl}/v1/verify`, {
            method: 'POST',
            body: JSON.stringify({ text: claim }),
            headers: {
                'Content-Type': 'application/json',
                'Authorization': `Bearer ${self.apiKey}`
            }
        });
        return await resp.json();
    }
}
