#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <string_view>
#include <cstring>
#include <algorithm>

// --- Old Tokenizer (Baseline) ---
void tokenize_old(const std::string& content, std::vector<std::string>& tokens) {
    size_t start = 0;
    for (size_t i = 0; i < content.length(); ++i) {
        if (content[i] == ' ') {
            if (i > start) tokens.push_back(content.substr(start, i - start));
            start = i + 1;
        }
    }
    if (start < content.length()) tokens.push_back(content.substr(start));
}

// --- Previous Optimized (StringView Manual Loop) ---
void tokenize_manual(std::string_view content, std::vector<std::string_view>& tokens) {
    size_t start = 0;
    for (size_t i = 0; i < content.length(); ++i) {
        if (content[i] == ' ') {
            if (i > start) tokens.emplace_back(content.substr(start, i - start));
            start = i + 1;
        }
    }
    if (start < content.length()) tokens.emplace_back(content.substr(start));
}

// --- New Optimized (StringView Find + Reserve) ---
void tokenize_simd(std::string_view content, std::vector<std::string_view>& tokens) {
    // Optimization 1: Reserve roughly 1 token per 6 chars (avg English word + space)
    tokens.reserve(content.size() / 6);

    // Optimization 2: Use std::string_view::find (which typically uses SIMD memchr)
    size_t start = 0;
    size_t end = content.find(' ');

    while (end != std::string_view::npos) {
        if (end > start) {
            tokens.emplace_back(content.substr(start, end - start));
        }
        start = end + 1;
        end = content.find(' ', start);
    }

    if (start < content.length()) {
        tokens.emplace_back(content.substr(start));
    }
}

int main() {
    // Generate large input
    std::string text;
    text.reserve(50 * 1024 * 1024); // 50MB
    for (int i = 0; i < 5000000; ++i) {
        text += "word" + std::to_string(i % 100) + " ";
    }

    std::cout << "Input size: " << text.size() / (1024.0 * 1024.0) << " MB" << std::endl;

    const int ITERATIONS = 20;
    size_t total_tokens_check = 0;

    // --- Benchmark Old ---
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        size_t total_tokens = 0;
        for (int i = 0; i < ITERATIONS; ++i) {
            std::vector<std::string> tokens;
            tokenize_old(text, tokens);
            total_tokens += tokens.size();
        }
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> duration = end_time - start_time;
        std::cout << "Baseline (std::string copies): " << duration.count() << " ms ("
                  << total_tokens / ITERATIONS << " tokens/iter)" << std::endl;
        total_tokens_check = total_tokens;
    }

    // --- Benchmark Manual Loop ---
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        size_t total_tokens = 0;
        for (int i = 0; i < ITERATIONS; ++i) {
            std::vector<std::string_view> tokens;
            tokenize_manual(text, tokens);
            total_tokens += tokens.size();
        }
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> duration = end_time - start_time;
        std::cout << "Optimized 1 (StringView Manual): " << duration.count() << " ms ("
                  << total_tokens / ITERATIONS << " tokens/iter)" << std::endl;

        if (total_tokens != total_tokens_check) std::cerr << "ERROR: Manual loop count mismatch!" << std::endl;
    }

    // --- Benchmark SIMD + Reserve ---
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        size_t total_tokens = 0;
        for (int i = 0; i < ITERATIONS; ++i) {
            std::vector<std::string_view> tokens;
            tokenize_simd(text, tokens);
            total_tokens += tokens.size();
        }
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> duration = end_time - start_time;
        std::cout << "Optimized 2 (StringView Find+Reserve): " << duration.count() << " ms ("
                  << total_tokens / ITERATIONS << " tokens/iter)" << std::endl;

        if (total_tokens != total_tokens_check) std::cerr << "ERROR: SIMD loop count mismatch!" << std::endl;
    }

    return 0;
}
