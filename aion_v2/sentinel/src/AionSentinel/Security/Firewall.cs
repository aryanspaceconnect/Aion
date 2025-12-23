using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;

namespace AionSentinel.Security
{
    /**
     * Aion Firewall: Deep Packet Inspection & Rate Limiting.
     *
     * FIRST PRINCIPLES:
     * 1. Fail Fast: Reject malformed requests before they hit C++.
     * 2. Heuristics over Signatures: Detect intent, not just specific strings.
     * 3. Zero-Allocation (where possible): Use Spans.
     */
    public class Firewall
    {
        // Rate Limiting
        private readonly ConcurrentDictionary<string, TokenBucket> _rateLimits
            = new ConcurrentDictionary<string, TokenBucket>();

        // Heuristics
        private static readonly Regex SqlInjectionPattern = new Regex(
            @"(?i)(\b(OR|AND)\b\s+['""]?\w+['""]?\s*[=<>])|(\b(UNION|SELECT|INSERT|DELETE|DROP)\b)",
            RegexOptions.Compiled);

        private static readonly Regex XssPattern = new Regex(
            @"(?i)(<script>|javascript:|onload=|onerror=)",
            RegexOptions.Compiled);

        public enum Verdict
        {
            ALLOW,
            BLOCK_RATE_LIMIT,
            BLOCK_MALICIOUS,
            BLOCK_PROTOCOL_ERROR
        }

        public struct ScanResult
        {
            public Verdict Verdict;
            public string Reason;
        }

        public ScanResult Inspect(string ipAddress, string query)
        {
            // 1. Rate Check
            if (!CheckRateLimit(ipAddress))
            {
                return new ScanResult { Verdict = Verdict.BLOCK_RATE_LIMIT, Reason = "Too Many Requests" };
            }

            // 2. Length Check (Buffer Overflow Prevention)
            if (query.Length > 1024)
            {
                return new ScanResult { Verdict = Verdict.BLOCK_PROTOCOL_ERROR, Reason = "Query Too Long" };
            }

            // 3. Deep Content Inspection
            if (IsSqlInjection(query))
            {
                return new ScanResult { Verdict = Verdict.BLOCK_MALICIOUS, Reason = "SQL Injection Detected" };
            }

            if (IsXss(query))
            {
                return new ScanResult { Verdict = Verdict.BLOCK_MALICIOUS, Reason = "XSS Detected" };
            }

            // 4. Character Analysis
            if (HasIllegalChars(query))
            {
                return new ScanResult { Verdict = Verdict.BLOCK_MALICIOUS, Reason = "Illegal Characters" };
            }

            return new ScanResult { Verdict = Verdict.ALLOW, Reason = "OK" };
        }

        private bool CheckRateLimit(string ip)
        {
            var bucket = _rateLimits.GetOrAdd(ip, _ => new TokenBucket(100, 10)); // 100 capacity, 10/sec refill
            return bucket.TryConsume(1);
        }

        private bool IsSqlInjection(string input)
        {
            // Regex is slow, check quick patterns first
            if (input.Contains("'") || input.Contains("--") || input.Contains(";"))
            {
                return SqlInjectionPattern.IsMatch(input);
            }
            return false;
        }

        private bool IsXss(string input)
        {
            if (input.Contains("<") || input.Contains(":") || input.Contains("="))
            {
                return XssPattern.IsMatch(input);
            }
            return false;
        }

        private bool HasIllegalChars(string input)
        {
            // Allow only printable ASCII + some unicode?
            // Simplified: Block control chars
            foreach (char c in input)
            {
                if (char.IsControl(c)) return true;
            }
            return false;
        }

        /**
         * Token Bucket Algorithm for Rate Limiting.
         * Thread-Safe lock-free implementation?
         * Using Lock for simplicity in C#.
         */
        private class TokenBucket
        {
            private readonly double _capacity;
            private readonly double _refillRate;
            private double _tokens;
            private long _lastRefillTimestamp;
            private readonly object _lock = new object();

            public TokenBucket(double capacity, double refillRate)
            {
                _capacity = capacity;
                _refillRate = refillRate; // Tokens per second
                _tokens = capacity;
                _lastRefillTimestamp = DateTime.UtcNow.Ticks;
            }

            public bool TryConsume(double amount)
            {
                lock (_lock)
                {
                    Refill();
                    if (_tokens >= amount)
                    {
                        _tokens -= amount;
                        return true;
                    }
                    return false;
                }
            }

            private void Refill()
            {
                long now = DateTime.UtcNow.Ticks;
                double secondsPassed = (now - _lastRefillTimestamp) / (double)TimeSpan.TicksPerSecond;
                double newTokens = secondsPassed * _refillRate;

                if (newTokens > 0)
                {
                    _tokens = Math.Min(_capacity, _tokens + newTokens);
                    _lastRefillTimestamp = now;
                }
            }
        }
    }
}
