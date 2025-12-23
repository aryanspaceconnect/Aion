using System;
using System.IO;
using System.Threading.Tasks;
using AionSentinel.Models;

namespace AionSentinel.Services
{
    public interface IFeedbackTranslator
    {
        Task<FeedbackVector> TranslateAsync(FeedbackRequest request);
    }

    public class MockLlmTranslator : IFeedbackTranslator
    {
        // This Service mocks the External LLM API call requested by the user.
        // It "Translates" raw text into Mathematical Vectors for the Nightly Trainer.

        public async Task<FeedbackVector> TranslateAsync(FeedbackRequest request)
        {
            // Simulate Network Latency to LLM Provider
            await Task.Delay(50);

            // Simple Heuristic "Mock" of an LLM analysis
            var vector = new FeedbackVector
            {
                Query = request.Query,
                OffensivenessScore = 0.0,
                RelevanceDelta = 0.0,
                Category = "General"
            };

            var commentLower = request.Comment.ToLower();

            if (commentLower.Contains("offensive") || commentLower.Contains("hate"))
            {
                vector.OffensivenessScore = 0.95;
                vector.Category = "Safety";
                vector.RelevanceDelta = -1.0; // Strongly demote
            }
            else if (commentLower.Contains("irrelevant") || commentLower.Contains("bad"))
            {
                vector.RelevanceDelta = -0.5; // Demote
                vector.Category = "Quality";
            }
            else if (commentLower.Contains("good") || commentLower.Contains("perfect"))
            {
                vector.RelevanceDelta = 0.5; // Promote
                vector.Category = "Quality";
            }

            return vector;
        }
    }
}
