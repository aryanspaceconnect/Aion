using System;
using System.IO;
using System.Text.Json;
using System.Threading.Tasks;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.Hosting;
using Microsoft.AspNetCore.Http;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Hosting;
using AionSentinel.Services;
using AionSentinel.Models;

namespace AionSentinel
{
    public class Program
    {
        public static void Main(string[] args)
        {
            CreateHostBuilder(args).Build().Run();
        }

        public static IHostBuilder CreateHostBuilder(string[] args) =>
            Host.CreateDefaultBuilder(args)
                .ConfigureWebHostDefaults(webBuilder =>
                {
                    webBuilder.UseStartup<Startup>();
                    webBuilder.UseUrls("http://0.0.0.0:5000");
                });
    }

    public class Startup
    {
        public void ConfigureServices(IServiceCollection services)
        {
            services.AddSingleton<IFeedbackTranslator, MockLlmTranslator>();
        }

        public void Configure(IApplicationBuilder app, IWebHostEnvironment env)
        {
            app.UseRouting();

            app.UseEndpoints(endpoints =>
            {
                // The Feedback Endpoint
                endpoints.MapPost("/api/feedback", async context =>
                {
                    using var reader = new StreamReader(context.Request.Body);
                    var body = await reader.ReadToEndAsync();

                    try
                    {
                        var request = JsonSerializer.Deserialize<FeedbackRequest>(body);
                        var translator = context.RequestServices.GetRequiredService<IFeedbackTranslator>();

                        // 1. Translate Text -> Vector (Using "LLM")
                        var vector = await translator.TranslateAsync(request);

                        // 2. Log Vector for Nightly Python Trainer
                        // In prod, this goes to Kafka. Here, a JSON log file.
                        var logEntry = JsonSerializer.Serialize(vector) + "\n";
                        await File.AppendAllTextAsync("feedback_vectors.log", logEntry);

                        await context.Response.WriteAsync("{\"status\": \"acknowledged\", \"vector\": \"queued\"}");
                    }
                    catch (Exception ex)
                    {
                        context.Response.StatusCode = 400;
                        await context.Response.WriteAsync("{\"error\": \"Invalid Request\"}");
                    }
                });

                // The Search Gateway (Proxy to C++ Core)
                endpoints.MapGet("/search", async context =>
                {
                    // Firewall Logic (Sentinel)
                    var query = context.Request.Query["q"].ToString();
                    if (query.Contains("<script") || query.Length > 100)
                    {
                        context.Response.StatusCode = 403;
                        await context.Response.WriteAsync("{\"error\": \"Blocked by AionSentinel\"}");
                        return;
                    }

                    // In real implementation: Forward to C++ IPC
                    // Mock Response for Sandbox
                    await context.Response.WriteAsync("{\"results\": []}");
                });
            });
        }
    }
}
