using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Net.Http;
using System.Threading;
using System.Threading.Tasks;

namespace AionSentinel.Gateway
{
    /**
     * Aion Router: Intelligent Request Dispatcher.
     *
     * FIRST PRINCIPLES:
     * 1. Circuit Breaking: Stop hitting a dead backend to allow recovery.
     * 2. Sharding: Route queries based on hash to improve cache hit rates on shards.
     * 3. Retries: Automatic retry with exponential backoff on transient errors.
     */
    public class Router
    {
        private readonly HttpClient _client;
        private readonly List<string> _shards;
        private readonly ConcurrentDictionary<string, CircuitBreaker> _breakers;

        public Router()
        {
            _client = new HttpClient();
            // In prod: Discovery Service
            _shards = new List<string> { "http://127.0.0.1:8081", "http://127.0.0.1:8082" };
            _breakers = new ConcurrentDictionary<string, CircuitBreaker>();
        }

        public async Task<string> RouteQueryAsync(string query, string userId)
        {
            // 1. Determine Shard (Consistent Hashing)
            string shardUrl = SelectShard(query);

            // 2. Check Circuit Breaker
            var breaker = _breakers.GetOrAdd(shardUrl, _ => new CircuitBreaker());
            if (!breaker.AllowRequest())
            {
                throw new Exception("Service Unavailable (Circuit Open)");
            }

            // 3. Execute with Retry
            try
            {
                return await ExecuteWithRetry(shardUrl, query);
            }
            catch (Exception ex)
            {
                breaker.RecordFailure();
                throw;
            }
        }

        private string SelectShard(string key)
        {
            // Simple Modulo Hashing
            int hash = Math.Abs(key.GetHashCode());
            return _shards[hash % _shards.Count];
        }

        private async Task<string> ExecuteWithRetry(string url, string query)
        {
            int attempts = 0;
            int maxAttempts = 3;
            int delay = 50; // ms

            while (true)
            {
                try
                {
                    attempts++;
                    // In real impl: Use AionIPC or gRPC
                    // Prototype: HTTP Wrapper
                    var response = await _client.GetAsync($"{url}/search?q={Uri.EscapeDataString(query)}");

                    if (response.IsSuccessStatusCode)
                    {
                        var breaker = _breakers[url];
                        breaker.RecordSuccess();
                        return await response.Content.ReadAsStringAsync();
                    }

                    if ((int)response.StatusCode >= 500)
                    {
                         throw new HttpRequestException("Server Error");
                    }

                    return await response.Content.ReadAsStringAsync(); // Return 4xx errors
                }
                catch (Exception)
                {
                    if (attempts >= maxAttempts) throw;
                    await Task.Delay(delay);
                    delay *= 2; // Exponential Backoff
                }
            }
        }

        /**
         * Circuit Breaker Pattern.
         * States: CLOSED (OK) -> OPEN (Fail) -> HALF-OPEN (Test)
         */
        private class CircuitBreaker
        {
            private enum State { Closed, Open, HalfOpen }

            private State _state = State.Closed;
            private int _failures = 0;
            private int _threshold = 5;
            private DateTime _lastFailure;
            private TimeSpan _timeout = TimeSpan.FromSeconds(10);
            private readonly object _lock = new object();

            public bool AllowRequest()
            {
                lock (_lock)
                {
                    if (_state == State.Open)
                    {
                        if (DateTime.UtcNow - _lastFailure > _timeout)
                        {
                            _state = State.HalfOpen;
                            return true; // Let one through
                        }
                        return false;
                    }
                    return true;
                }
            }

            public void RecordSuccess()
            {
                lock (_lock)
                {
                    if (_state == State.HalfOpen)
                    {
                        _state = State.Closed;
                        _failures = 0;
                    }
                    else if (_state == State.Closed)
                    {
                        _failures = 0;
                    }
                }
            }

            public void RecordFailure()
            {
                lock (_lock)
                {
                    _failures++;
                    _lastFailure = DateTime.UtcNow;

                    if (_state == State.HalfOpen)
                    {
                        _state = State.Open;
                    }
                    else if (_failures >= _threshold)
                    {
                        _state = State.Open;
                    }
                }
            }
        }
    }
}
