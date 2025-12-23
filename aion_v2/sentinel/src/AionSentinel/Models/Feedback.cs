using System;
using System.Text.Json;

namespace AionSentinel.Models
{
    public class FeedbackRequest
    {
        public string Query { get; set; }
        public string Url { get; set; }
        public string Comment { get; set; }
    }

    public class FeedbackVector
    {
        public string Query { get; set; }
        public double OffensivenessScore { get; set; }
        public double RelevanceDelta { get; set; }
        public string Category { get; set; }
    }
}
