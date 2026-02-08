#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <thread>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <map>

// --- AION i5 EX: KERNEL V3 (COMPLEX) ---

namespace SpaceConnect {
namespace Physics {

struct Vector {
    std::vector<double> coords;
    Vector(int dim) : coords(dim, 0.0) {}
    double distance_sq(const Vector& other) const {
        double sum = 0;
        for(size_t i=0; i<coords.size(); ++i) {
            double d = coords[i] - other.coords[i];
            sum += d*d;
        }
        return sum;
    }
    void add(const Vector& other) { for(size_t i=0; i<coords.size(); ++i) coords[i] += other.coords[i]; }
    void scale(double s) { for(size_t i=0; i<coords.size(); ++i) coords[i] *= s; }
};

struct Particle {
    int id;
    Vector position;
    Vector velocity;
    double mass;

    Particle(int id, int dim, double m) : id(id), position(dim), velocity(dim), mass(m) {}
};

class SemanticSpace {
    std::vector<Particle> particles;
    int dimensions;
    const double G = 0.5; // Increased Gravity for faster clustering
    const double DT = 0.1;

public:
    SemanticSpace(int dim) : dimensions(dim) {}

    void inject_particle(int id, double mass, const std::vector<double>& embedding) {
        Particle p(id, dimensions, mass);
        p.position.coords = embedding;
        particles.push_back(p);
    }

    void simulate_gravity_n2() {
        std::vector<Vector> forces(particles.size(), Vector(dimensions));
        for (size_t i = 0; i < particles.size(); ++i) {
            for (size_t j = i + 1; j < particles.size(); ++j) {
                Particle& p1 = particles[i];
                Particle& p2 = particles[j];
                double dist_sq = p1.position.distance_sq(p2.position);
                if (dist_sq < 0.01) dist_sq = 0.01;

                double f_mag = (G * p1.mass * p2.mass) / dist_sq;
                Vector dir = p2.position;
                for(int k=0; k<dimensions; ++k) dir.coords[k] -= p1.position.coords[k];
                double dist = std::sqrt(dist_sq);
                dir.scale(1.0 / dist);
                Vector f = dir;
                f.scale(f_mag);

                forces[i].add(f);
                f.scale(-1.0);
                forces[j].add(f);
            }
        }
        for (size_t i = 0; i < particles.size(); ++i) {
            Vector acc = forces[i];
            acc.scale(1.0 / particles[i].mass); // a = F/m
            acc.scale(DT);
            particles[i].velocity.add(acc);
            particles[i].velocity.scale(0.90); // Stronger Drag for stability
            Vector d_pos = particles[i].velocity;
            d_pos.scale(DT);
            particles[i].position.add(d_pos);
        }
    }

    std::vector<Particle>& get_universe_mutable() { return particles; }

    double calculate_entropy() {
        // Entropy based on spatial distribution (Spread)
        // Simplified: Standard Deviation of positions
        double mean = 0;
        for(const auto& p : particles) mean += p.position.coords[0]; // just X for speed
        mean /= particles.size();

        double variance = 0;
        for(const auto& p : particles) {
            double d = p.position.coords[0] - mean;
            variance += d*d;
        }
        return std::sqrt(variance / particles.size());
    }
};

}
}

// --- COMPLEX SIMULATION LOGIC ---

using namespace SpaceConnect::Physics;

struct Tweet {
    int id;
    int author_id;
    int original_tweet_id; // For retweets (-1 if original)
    std::string content;
    int likes;
    int retweets;
    double viral_coefficient; // 0.0 to 1.0
};

struct User {
    int id;
    std::string handle;
    std::vector<int> following;
};

// State
std::vector<User> users;
std::vector<Tweet> tweets;
SemanticSpace social_graph(3);
std::mt19937 gen(12345);
std::uniform_real_distribution<double> interest_dist(-50.0, 50.0); // Wider space
std::uniform_real_distribution<double> rand_01(0.0, 1.0);

int main() {
    std::cout << "=== AION i5 EX: COMPLEX TWITTER SIMULATION ===" << std::endl;
    std::cout << "Config: 1000 Users, 120 Seconds, High Complexity" << std::endl;

    int NUM_USERS = 1000;

    // 1. Genesis (Injection)
    for(int i=0; i<NUM_USERS; ++i) {
        User u;
        u.id = i;
        u.handle = "User_" + std::to_string(i);
        users.push_back(u);
        // Mass = 1.0 + random noise (some start slightly influential)
        double mass = 1.0 + rand_01(gen) * 0.5;
        std::vector<double> vec = {interest_dist(gen), interest_dist(gen), interest_dist(gen)};
        social_graph.inject_particle(i, mass, vec);
    }

    auto start_time = std::chrono::steady_clock::now();
    auto last_log_time = start_time;
    int tick = 0;
    long total_likes = 0;
    long total_retweets = 0;

    std::cout << "timestamp_sec,ticks,entropy,active_tweets,total_likes,total_follows,fps" << std::endl;

    // 2. Event Loop
    while (true) {
        auto now = std::chrono::steady_clock::now();
        double elapsed_sec = std::chrono::duration_cast<std::chrono::duration<double>>(now - start_time).count();
        if (elapsed_sec >= 120.0) break;

        tick++;

        // A. Physics Step (Clustering)
        social_graph.simulate_gravity_n2();

        // B. Interaction Step (The "Mind")
        auto& particles = social_graph.get_universe_mutable();

        for(int i=0; i<NUM_USERS; ++i) {
            // 1. Spontaneous Tweeting (Primordial Heat)
            // Base chance: 0.1% per tick. Multiplied by Mass.
            double tweet_prob = 0.001 * particles[i].mass;
            if (rand_01(gen) < tweet_prob) {
                Tweet t;
                t.id = tweets.size();
                t.author_id = i;
                t.original_tweet_id = -1;
                t.content = "Idea_" + std::to_string(rand());
                t.likes = 0;
                t.retweets = 0;
                t.viral_coefficient = rand_01(gen); // How catchy is it?
                tweets.push_back(t);

                // Tweeting costs energy? No, it gains attention (Mass)
                particles[i].mass += 0.01;
            }

            // 2. Interacting with Neighbors (The Feed)
            // Look at random peers (simulating feed)
            // Or look at spatial neighbors?
            // Hybrid: Look at 5 random spatial neighbors (simulated by random sampling and distance check)
            for(int k=0; k<10; ++k) {
                int j = gen() % NUM_USERS;
                if (i == j) continue;

                double dist_sq = particles[i].position.distance_sq(particles[j].position);

                // If close enough (in "Feed" Range)
                if (dist_sq < 100.0) {
                    // Check if J has tweeted recently (last 50 tweets)
                    int start_t = std::max(0, (int)tweets.size() - 50);
                    for (int t_idx = start_t; t_idx < tweets.size(); ++t_idx) {
                        if (tweets[t_idx].author_id == j) {
                            // Interaction Probability = Viral Coeff / Distance
                            double prob = tweets[t_idx].viral_coefficient / (1.0 + std::sqrt(dist_sq));

                            if (rand_01(gen) < prob) {
                                // LIKE
                                tweets[t_idx].likes++;
                                total_likes++;
                                particles[tweets[t_idx].author_id].mass += 0.05; // Original author gains mass

                                // RETWEET (High Threshold)
                                if (prob > 0.5) {
                                    Tweet rt = tweets[t_idx];
                                    rt.id = tweets.size();
                                    rt.author_id = i; // Retweeter
                                    rt.original_tweet_id = tweets[t_idx].id;
                                    rt.likes = 0;
                                    rt.retweets = 0;
                                    tweets.push_back(rt);

                                    tweets[t_idx].retweets++;
                                    total_retweets++;
                                    particles[j].mass += 0.2; // Huge boost for being retweeted
                                }
                            }
                        }
                    }

                    // FOLLOW Logic
                    if (rand_01(gen) < 0.05) { // 5% chance if close
                         // Check if already following (simplified: just add, assume set later or ignore dups)
                         users[i].following.push_back(j);
                         particles[j].mass += 0.1;
                    }
                }
            }
        }

        // C. Logging (Every 1.0s)
        double since_log = std::chrono::duration_cast<std::chrono::duration<double>>(now - last_log_time).count();
        if (since_log >= 1.0) {
            double entropy = social_graph.calculate_entropy();
            long total_follows = 0;
            for(const auto& u : users) total_follows += u.following.size();

            // Calculate FPS (Ticks since last log)
            // static int last_tick = 0;
            // int fps = tick - last_tick;
            // last_tick = tick;
            // Actually, just printing current state is enough.

            std::cout << elapsed_sec << "," << tick << "," << entropy << "," << tweets.size() << ","
                      << total_likes << "," << total_follows << "," << (1.0/since_log) << std::endl; // last arg is bad approx of FPS, but okay

            last_log_time = now;
        }
    }

    // 3. Save Data
    std::cout << "Saving Data..." << std::endl;

    std::ofstream f_users("users.csv");
    f_users << "id,handle,mass,x,y,z,following_count\n";
    auto& p = social_graph.get_universe_mutable();
    for(int i=0; i<NUM_USERS; ++i) {
        f_users << users[i].id << "," << users[i].handle << "," << p[i].mass << ","
                << p[i].position.coords[0] << "," << p[i].position.coords[1] << "," << p[i].position.coords[2] << ","
                << users[i].following.size() << "\n";
    }
    f_users.close();

    std::ofstream f_tweets("tweets.csv");
    f_tweets << "id,author_id,orig_id,viral,likes,retweets\n";
    for(const auto& t : tweets) {
        f_tweets << t.id << "," << t.author_id << "," << t.original_tweet_id << ","
                 << t.viral_coefficient << "," << t.likes << "," << t.retweets << "\n";
    }
    f_tweets.close();

    std::cout << "Done." << std::endl;
    return 0;
}
