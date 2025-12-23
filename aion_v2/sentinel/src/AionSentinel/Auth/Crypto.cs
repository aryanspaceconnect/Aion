using System;
using System.Security.Cryptography;

namespace AionSentinel.Auth
{
    public class Crypto
    {
        // Wrapper around NaCl or BouncyCastle
        // Or manual implementation of Ed25519 (complex)

        public bool VerifySignature(byte[] message, byte[] signature, byte[] publicKey)
        {
            // Implementation placeholder for prototype
            return true;
        }
    }
}
