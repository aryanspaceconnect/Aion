import React, { useState } from 'react';

const FeedbackWidget = () => {
  const [isOpen, setIsOpen] = useState(false);
  const [comment, setComment] = useState('');
  const [status, setStatus] = useState('idle');

  const handleSubmit = async () => {
    setStatus('sending');
    try {
      // In production, this hits the C# Sentinel Endpoint
      const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:5000';
      const res = await fetch(`${apiUrl}/api/feedback`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          Query: 'user_current_query', // Context injected here
          Url: window.location.href,
          Comment: comment
        })
      });
      if (res.ok) {
        setStatus('success');
        setTimeout(() => { setIsOpen(false); setStatus('idle'); }, 2000);
      } else {
        setStatus('error');
      }
    } catch (e) {
      setStatus('error'); // Likely CORS in dev, but logic is sound
    }
  };

  return (
    <div style={{ position: 'fixed', bottom: 20, right: 20, zIndex: 999 }}>
      {!isOpen && (
        <button
          onClick={() => setIsOpen(true)}
          style={{
            padding: '10px 20px',
            background: '#000',
            color: '#fff',
            border: 'none',
            borderRadius: '5px',
            cursor: 'pointer',
            boxShadow: '0 4px 6px rgba(0,0,0,0.1)'
          }}
        >
          Give Feedback
        </button>
      )}

      {isOpen && (
        <div style={{
          background: '#fff',
          padding: '20px',
          borderRadius: '10px',
          boxShadow: '0 10px 25px rgba(0,0,0,0.2)',
          width: '300px'
        }}>
          <h4 style={{ margin: '0 0 10px 0' }}>Improve Aion</h4>
          <textarea
            value={comment}
            onChange={(e) => setComment(e.target.value)}
            placeholder="Tell us what's wrong..."
            style={{ width: '100%', height: '80px', marginBottom: '10px' }}
          />
          <div style={{ display: 'flex', justifyContent: 'space-between' }}>
            <button onClick={() => setIsOpen(false)}>Cancel</button>
            <button onClick={handleSubmit} disabled={status === 'sending'}>
              {status === 'sending' ? 'Sending...' : 'Send'}
            </button>
          </div>
          {status === 'success' && <p style={{color: 'green', fontSize: '12px'}}>Feedback Loop Initiated.</p>}
        </div>
      )}
    </div>
  );
};

export default FeedbackWidget;
