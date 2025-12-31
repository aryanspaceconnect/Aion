using System;
using System.IO;
using System.Text.Json;
using System.Threading.Tasks;
using System.Text.RegularExpressions;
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
                    // Security: Limit Request Size (Prevent DoS)
                    // Check Content-Length if present
                    if (context.Request.ContentLength.HasValue && context.Request.ContentLength > 10240)
                    {
                        context.Response.StatusCode = 413;
                        await context.Response.WriteAsync("{\"error\": \"Payload too large\"}");
                        return;
                    }

                    // Security: Robust Read with Limit (Handles Chunked Transfer)
                    using var reader = new StreamReader(context.Request.Body);
                    char[] buffer = new char[10240];
                    int charsRead = await reader.ReadAsync(buffer, 0, 10240);

                    // Check if there is more data
                    if (charsRead == 10240 && !reader.EndOfStream)
                    {
                         // If we filled the buffer and not at end, it's too big (or exactly 10KB, but we reject for safety/simplicity in this check context or we peek)
                         // Actually, Stream reader might behave differently.
                         // Safer: Read up to limit + 1
                         // But char buffer is easier.
                         // Let's check context.Request.Body.ReadAsync in loop?
                         // StreamReader is easier. If we read 10KB and there's more...
                         // Let's peek or try reading one more char.
                         char[] overflow = new char[1];
                         if (await reader.ReadAsync(overflow, 0, 1) > 0)
                         {
                             context.Response.StatusCode = 413;
                             await context.Response.WriteAsync("{\"error\": \"Payload too large\"}");
                             return;
                         }
                    }

                    var body = new string(buffer, 0, charsRead);

                    try
                    {
                        var request = JsonSerializer.Deserialize<FeedbackRequest>(body);
                        var translator = context.RequestServices.GetRequiredService<IFeedbackTranslator>();

                        // 1. Translate Text -> Vector (Using "LLM")
                        var vector = await translator.TranslateAsync(request);

                        // 2. Log Vector for Nightly Python Trainer
                        // Security: Limit Log File Size
                        var logFile = "feedback_vectors.log";
                        var logEntry = JsonSerializer.Serialize(vector) + "\n";

                        if (!File.Exists(logFile) || new FileInfo(logFile).Length < 10 * 1024 * 1024)
                        {
                             await File.AppendAllTextAsync(logFile, logEntry);
                        }

                        await context.Response.WriteAsync("{\"status\": \"acknowledged\", \"vector\": \"queued\"}");
                    }
                    catch (Exception)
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

                    // Security: Robust XSS/Input Validation
                    var isValid = Regex.IsMatch(query, @"^[a-zA-Z0-9\s\?\.\-_]+$");

                    if (!isValid || query.Length > 100)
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
