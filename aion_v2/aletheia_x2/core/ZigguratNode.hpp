#pragma once

#include <vector>
#include <memory>
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <functional>
#include <iostream>
#include <cstring>
#include <list>
#include <fstream>
#include <mutex>

// Universal Intrinsics Macros
#if defined(__x86_64__)
    #include <immintrin.h>
    #if defined(__AVX512F__)
        #define ALETHEIA_SIMD_512
    #endif
#elif defined(__aarch64__)
    #include <arm_neon.h>
    #define ALETHEIA_SIMD_NEON
#elif defined(__riscv)
    #define ALETHEIA_SIMD_RISCV
#endif

namespace AletheiaX2::Core {

    template <typename T, size_t DIM = 0>
    struct ZigguratNode {
        enum class Layer { L1_HNSW, L2_SLUICE, L3_ARCHIVE };
        Layer layer;
        uint64_t id;
        std::vector<T> data;
        std::vector<uint64_t> neighbors; // L1

        ZigguratNode(Layer l, uint64_t _id) : layer(l), id(_id) {
            if constexpr (DIM > 0) {
                data.resize(DIM);
            }
        }

        float distance(const ZigguratNode& other) const {
            if (data.size() != other.data.size()) return INFINITY;
            float dist = 0.0f;
            const T* p1 = data.data();
            const T* p2 = other.data.data();
            size_t n = data.size();

            #if defined(ALETHEIA_SIMD_512)
                size_t i = 0;
                __m512 sum = _mm512_setzero_ps();
                for (; i + 16 <= n; i += 16) {
                    __m512 v1 = _mm512_loadu_ps(p1 + i);
                    __m512 v2 = _mm512_loadu_ps(p2 + i);
                    __m512 diff = _mm512_sub_ps(v1, v2);
                    sum = _mm512_fmadd_ps(diff, diff, sum);
                }
                dist = _mm512_reduce_add_ps(sum);
                for (; i < n; ++i) { float d = p1[i] - p2[i]; dist += d * d; }
            #elif defined(ALETHEIA_SIMD_NEON)
                size_t i = 0;
                float32x4_t sum_vec = vdupq_n_f32(0.0f);
                for (; i + 4 <= n; i += 4) {
                    float32x4_t v1 = vld1q_f32(p1 + i);
                    float32x4_t v2 = vld1q_f32(p2 + i);
                    float32x4_t diff = vsubq_f32(v1, v2);
                    sum_vec = vmlaq_f32(sum_vec, diff, diff);
                }
                float temp[4];
                vst1q_f32(temp, sum_vec);
                dist = temp[0] + temp[1] + temp[2] + temp[3];
                for (; i < n; ++i) { float d = p1[i] - p2[i]; dist += d * d; }
            #else
                for (size_t i = 0; i < n; ++i) { float d = p1[i] - p2[i]; dist += d * d; }
            #endif
            return std::sqrt(dist);
        }
    };

    class TheDreamers {
        std::queue<std::function<void()>> tasks;
        std::vector<std::thread> workers;
        std::mutex queue_mutex;
        std::condition_variable condition;
        bool stop = false;
    public:
        TheDreamers(size_t num_threads) {
            for(size_t i = 0; i < num_threads; ++i) {
                workers.emplace_back([this]{
                    while(true) {
                        std::function<void()> task;
                        {
                            std::unique_lock<std::mutex> lock(this->queue_mutex);
                            this->condition.wait(lock, [this]{ return this->stop || !this->tasks.empty(); });
                            if(this->stop && this->tasks.empty()) return;
                            task = std::move(this->tasks.front());
                            this->tasks.pop();
                        }
                        task();
                    }
                });
            }
        }
        ~TheDreamers() {
            { std::unique_lock<std::mutex> lock(queue_mutex); stop = true; }
            condition.notify_all();
            for(std::thread &worker : workers) worker.join();
        }
        void dream(std::function<void()> task) {
            { std::unique_lock<std::mutex> lock(queue_mutex); tasks.push(task); }
            condition.notify_one();
        }
    };

    template <size_t DIM>
    class Ziggurat {
        // L1: HNSW Graph (Simplified Adjacency List)
        std::vector<ZigguratNode<float, DIM>> l1_cache;

        // L2: Sluice (Sorted Buffer / SkipList Logic)
        std::list<ZigguratNode<float, DIM>> l2_sluice;

        std::unique_ptr<TheDreamers> dreamers;
        std::mutex file_io_mutex; // Protects L3 disk writes

    public:
        Ziggurat() {
            dreamers = std::make_unique<TheDreamers>(2);
        }

        void insert(const std::vector<float>& vec, uint64_t id) {
            // 1. Insert into L1 (Hot Path)
            auto& node = l1_cache.emplace_back(ZigguratNode<float, DIM>::Layer::L1_HNSW, id);
            node.data = vec;

            // 2. Insert into L2 Sluice
            l2_sluice.emplace_back(ZigguratNode<float, DIM>::Layer::L2_SLUICE, id);
            l2_sluice.back().data = vec;

            check_fragmentation();
        }

        void check_fragmentation() {
            // Flush L2 to L3 if size > threshold
            if (l2_sluice.size() > 500) {
                // Copy data for async thread
                auto snapshot = std::make_shared<std::vector<ZigguratNode<float, DIM>>>(
                    std::make_move_iterator(l2_sluice.begin()),
                    std::make_move_iterator(l2_sluice.end())
                );
                l2_sluice.clear();

                dreamers->dream([this, snapshot]() {
                    this->compact_l3(snapshot);
                });
            }
        }

        // Re-Hilbertize L3 (Archive)
        void compact_l3(std::shared_ptr<std::vector<ZigguratNode<float, DIM>>> snapshot) {
            // 1. Hilbert Sort (Simulated by ID sort)
            std::sort(snapshot->begin(), snapshot->end(), [](const auto& a, const auto& b) {
                return a.id < b.id;
            });

            // 2. Write to SSTable (Serialized)
            std::lock_guard<std::mutex> lock(file_io_mutex);
            std::ofstream sst("l3_archive.sst", std::ios::binary | std::ios::app);
            if (!sst) return;

            uint64_t count = snapshot->size();
            sst.write(reinterpret_cast<char*>(&count), sizeof(count));

            for (const auto& node : *snapshot) {
                sst.write(reinterpret_cast<const char*>(&node.id), sizeof(node.id));
                sst.write(reinterpret_cast<const char*>(node.data.data()), DIM * sizeof(float));
            }
            sst.close();
        }

        size_t get_l1_size() const { return l1_cache.size(); }
    };
}
