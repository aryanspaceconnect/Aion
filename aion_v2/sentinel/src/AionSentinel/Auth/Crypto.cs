using System;
using System.Security.Cryptography;

namespace AionSentinel.Auth
{
    public class Crypto
    {
        // Implements ECDsa (NIST P-256) signature verification.
        // Chosen over Ed25519 for now to avoid external dependencies (BouncyCastle/NSec)
        // while providing robust security.

        public bool VerifySignature(byte[] message, byte[] signature, byte[] publicKey)
        {
            if (message == null || signature == null || publicKey == null)
            {
                return false;
            }

            try
            {
                // Create ECDsa from the public key
                // Ideally, the public key format should be known (e.g., SubjectPublicKeyInfo or Raw)
                // Assuming "Raw" P-256 public key (64 bytes: 32 bytes X, 32 bytes Y) for this implementation context.
                // However, standard import usually expects X.509 or specific structure.
                // For simplicity and standard compliance in this environment, we assume SubjectPublicKeyInfo if possible,
                // or we use a helper to import raw if needed.
                // Let's use ImportSubjectPublicKeyInfo which is standard.

                using (ECDsa ecdsa = ECDsa.Create(ECCurve.NamedCurves.nistP256))
                {
                    // If publicKey is just the raw 64 bytes (uncompressed point), we need to handle that.
                    // But ImportSubjectPublicKeyInfo is safer for generic use.
                    // Let's assume the caller provides a valid key format supported by .NET.
                    // If it's raw, we might need ImportECPublicKey (X and Y).

                    int bytesRead;
                    ecdsa.ImportSubjectPublicKeyInfo(publicKey, out bytesRead);

                    return ecdsa.VerifyData(message, signature, HashAlgorithmName.SHA256);
                }
            }
            catch (Exception)
            {
                // Log exception in a real scenario
                return false;
            }
        }
    }
}
