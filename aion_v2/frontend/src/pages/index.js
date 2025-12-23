import React, { useState, useEffect } from 'react';
import FeedbackWidget from '../components/FeedbackWidget';

export default function Home() {
  const [query, setQuery] = useState('');
  const [results, setResults] = useState([]);
  const [latency, setLatency] = useState(null);

  const handleSearch = async (e) => {
    e.preventDefault();
    const start = performance.now();

    // Simulate API Call to Sentinel -> Core
    // await fetch(...)

    const end = performance.now();
    setLatency((end - start).toFixed(2));

    // Mock Results
    setResults([
      { title: "First Principles of Aion", snippet: "How we replaced the stack.", score: 0.99 },
      { title: "Mathematical Ranking", snippet: "Why Group Theory matters.", score: 0.85 }
    ]);
  };

  return (
    <div style={{ fontFamily: 'Arial, sans-serif', maxWidth: '800px', margin: '0 auto', padding: '50px' }}>
      <h1 style={{ textAlign: 'center', fontSize: '3rem' }}>AION</h1>

      <form onSubmit={handleSearch} style={{ display: 'flex', gap: '10px', marginBottom: '40px' }}>
        <input
          type="text"
          value={query}
          onChange={(e) => setQuery(e.target.value)}
          placeholder="Search the deep web..."
          style={{ flex: 1, padding: '15px', fontSize: '18px', borderRadius: '30px', border: '1px solid #ccc' }}
        />
      </form>

      {latency && (
        <div style={{ color: '#888', marginBottom: '20px' }}>
          Executed in <span style={{ color: 'green', fontWeight: 'bold' }}>{latency}ms</span>
        </div>
      )}

      <div>
        {results.map((r, i) => (
          <div key={i} style={{ marginBottom: '30px' }}>
            <h3 style={{ margin: '0 0 5px 0' }}><a href="#" style={{ color: '#1a0dab' }}>{r.title}</a></h3>
            <p style={{ margin: 0, color: '#4d5156' }}>{r.snippet}</p>
          </div>
        ))}
      </div>

      <FeedbackWidget />
    </div>
  );
}
