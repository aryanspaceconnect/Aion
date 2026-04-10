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
#include <memory>
#include <mutex>

// --- CORE PHYSICS ENGINE (Inlined to ensure integrity) ---

namespace SpaceConnect {
namespace Physics {

// High-Dimensional Vector (Position)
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

    void add(const Vector& other) {
        for(size_t i=0; i<coords.size(); ++i) coords[i] += other.coords[i];
    }

    void scale(double s) {
        for(size_t i=0; i<coords.size(); ++i) coords[i] *= s;
    }
};

// Data Particle
struct Particle {
    int id;
    Vector position;
    Vector velocity;
    double mass;
    std::string content;

    Particle(int id, int dim, double m, std::string c)
        : id(id), position(dim), velocity(dim), mass(m), content(c) {}
};

// Octree Node for Barnes-Hut
struct OctreeNode {
    Vector center_of_mass;
    double total_mass;
    Vector min_bound;
    Vector max_bound;
    Particle* particle = nullptr; // Leaf only
    std::vector<std::unique_ptr<OctreeNode>> children;

    OctreeNode(Vector min, Vector max, int dim)
        : center_of_mass(dim), total_mass(0), min_bound(min), max_bound(max) {}

    bool is_leaf() const { return children.empty(); }
};

class RealBarnesHut {
    std::unique_ptr<OctreeNode> root;
    int dim;
    double theta = 0.5;

public:
    RealBarnesHut(int d) : dim(d) {}

    void build_tree(std::vector<Particle>& particles) {
        if (particles.empty()) return;

        Vector min_b = particles[0].position;
        Vector max_b = particles[0].position;

        for (const auto& p : particles) {
            for (int k = 0; k < dim; ++k) {
                if (p.position.coords[k] < min_b.coords[k]) min_b.coords[k] = p.position.coords[k];
                if (p.position.coords[k] > max_b.coords[k]) max_b.coords[k] = p.position.coords[k];
            }
        }

        for (int k = 0; k < dim; ++k) {
            min_b.coords[k] -= 1.0;
            max_b.coords[k] += 1.0;
        }

        double max_size = 0;
        for (int k = 0; k < dim; ++k) {
            double size = max_b.coords[k] - min_b.coords[k];
            if (size > max_size) max_size = size;
        }
        for (int k = 0; k < dim; ++k) {
            max_b.coords[k] = min_b.coords[k] + max_size;
        }

        root = std::make_unique<OctreeNode>(min_b, max_b, dim);

        for(auto& p : particles) insert(root.get(), &p);
        compute_mass(root.get());
    }

    void compute_forces(std::vector<Particle>& particles) {
        for(auto& p : particles) {
            Vector force(dim);
            apply_force(root.get(), p, force);
            if (p.mass > 0) {
                force.scale(1.0/p.mass);
                p.velocity.add(force);
            }
        }
    }

private:
    void insert(OctreeNode* node, Particle* p) {
        if(node->is_leaf()) {
            if(node->particle == nullptr) {
                node->particle = p;
            } else {
                // Prevent infinite recursion if positions are identical
                if (node->particle->position.distance_sq(p->position) < 1e-9) {
                    return;
                }
                // Split
                subdivide(node);
                // Re-insert old if exists (could be null if just created/cleared?)
                // Wait, if node->particle was set, we need to move it to children
                if (node->particle) {
                    Particle* old = node->particle;
                    node->particle = nullptr; // Clear first
                    insert(node, old);
                }
                insert(node, p);
            }
        } else {
            int octant = get_octant(node, p);
            insert(node->children[octant].get(), p);
        }
    }

    void subdivide(OctreeNode* node) {
        Vector center(dim);
        for (int k = 0; k < dim; ++k) {
            center.coords[k] = (node->min_bound.coords[k] + node->max_bound.coords[k]) * 0.5;
        }

        for(int i=0; i<8; ++i) {
            Vector new_min = node->min_bound;
            Vector new_max = center;

            if (i & 1) { new_min.coords[0] = center.coords[0]; new_max.coords[0] = node->max_bound.coords[0]; }
            else       { new_max.coords[0] = center.coords[0]; }

            if (i & 2) { new_min.coords[1] = center.coords[1]; new_max.coords[1] = node->max_bound.coords[1]; }
            else       { new_max.coords[1] = center.coords[1]; }

            if (i & 4) { new_min.coords[2] = center.coords[2]; new_max.coords[2] = node->max_bound.coords[2]; }
            else       { new_max.coords[2] = center.coords[2]; }

            node->children.push_back(std::make_unique<OctreeNode>(new_min, new_max, dim));
        }
    }

    int get_octant(OctreeNode* node, Particle* p) {
        int octant = 0;
        for (int k = 0; k < dim; ++k) {
            double center = (node->min_bound.coords[k] + node->max_bound.coords[k]) * 0.5;
            if (p->position.coords[k] >= center) {
                octant |= (1 << k);
            }
        }
        return octant;
    }

    void compute_mass(OctreeNode* node) {
        if (node->is_leaf()) {
            if (node->particle) {
                node->center_of_mass = node->particle->position;
                node->total_mass = node->particle->mass;
            }
        } else {
            node->total_mass = 0;
            Vector w_pos(dim);
            bool has_mass = false;
            for(auto& c : node->children) {
                compute_mass(c.get());
                if (c->total_mass > 0) {
                   node->total_mass += c->total_mass;
                   Vector p = c->center_of_mass;
                   p.scale(c->total_mass);
                   w_pos.add(p);
                   has_mass = true;
                }
            }
            if (has_mass && node->total_mass > 0) {
                w_pos.scale(1.0 / node->total_mass);
                node->center_of_mass = w_pos;
            }
        }
    }

    void apply_force(OctreeNode* node, const Particle& p, Vector& force) {
        if (node->total_mass <= 0) return;

        double dist_sq = node->center_of_mass.distance_sq(p.position);
        double dist = std::sqrt(dist_sq);
        double s = node->max_bound.coords[0] - node->min_bound.coords[0];

        if (node->is_leaf()) {
            if (node->particle && node->particle->id != p.id) {
                calculate_direct_force(node->center_of_mass, node->total_mass, p, force, dist_sq, dist);
            }
        } else {
            if (s / dist < theta) {
                calculate_direct_force(node->center_of_mass, node->total_mass, p, force, dist_sq, dist);
            } else {
                for (auto& child : node->children) {
                    apply_force(child.get(), p, force);
                }
            }
        }
    }

    void calculate_direct_force(const Vector& pos, double mass, const Particle& p, Vector& force, double dist_sq, double dist) {
        if (dist_sq < 0.1) dist_sq = 0.1;
        if (dist < 0.3) dist = 0.3;

        double G = 0.1;
        double f_mag = (G * p.mass * mass) / dist_sq;

        Vector dir = pos;
        for (int k = 0; k < dim; ++k) dir.coords[k] -= p.position.coords[k];

        dir.scale(1.0 / dist);
        dir.scale(f_mag);
        force.add(dir);
    }
};

class SemanticSpace {
    std::vector<Particle> particles;
    int dimensions;
    const double G = 0.1;
    const double DT = 0.1;

public:
    SemanticSpace(int dim) : dimensions(dim) {}

    void inject_particle(int id, double mass, const std::string& content, const std::vector<double>& embedding) {
        Particle p(id, dimensions, mass, content);
        p.position.coords = embedding;
        particles.push_back(p);
    }

    // Using the Inline Barnes-Hut or N^2
    void simulate_gravity_n2() {
         // 1. Calculate Forces
        std::vector<Vector> forces(particles.size(), Vector(dimensions));

        for (size_t i = 0; i < particles.size(); ++i) {
            for (size_t j = i + 1; j < particles.size(); ++j) {
                Particle& p1 = particles[i];
                Particle& p2 = particles[j];

                double dist_sq = p1.position.distance_sq(p2.position);
                if (dist_sq < 0.001) dist_sq = 0.001;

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

        // 2. Update
        for (size_t i = 0; i < particles.size(); ++i) {
            Vector acc = forces[i];
            acc.scale(1.0 / particles[i].mass);
            acc.scale(DT);
            particles[i].velocity.add(acc);
            particles[i].velocity.scale(0.95); // Drag
            Vector d_pos = particles[i].velocity;
            d_pos.scale(DT);
            particles[i].position.add(d_pos);
        }
    }

    void simulate_gravity_bh() {
        RealBarnesHut bh(dimensions);
        bh.build_tree(particles);
        bh.compute_forces(particles);

        // Update Position & Velocity
        for (size_t i = 0; i < particles.size(); ++i) {
            particles[i].velocity.scale(0.95); // Drag
            Vector d_pos = particles[i].velocity;
            d_pos.scale(DT);
            particles[i].position.add(d_pos);
        }
    }

    const std::vector<Particle>& get_universe() const {
        return particles;
    }

    std::vector<Particle>& get_universe_mutable() {
        return particles;
    }
};

}
}

// --- SIMULATION LOGIC ---

using namespace SpaceConnect;
using namespace SpaceConnect::Physics;

struct User {
    int id;
    std::string handle;
    std::vector<int> following;
};

struct Tweet {
    int id;
    int author_id;
    std::string content;
};

// Simulation State
std::vector<User> users;
std::vector<Tweet> tweets;
SemanticSpace social_graph(3);

std::mt19937 gen(12345);
std::uniform_real_distribution<double> interest_dist(-10.0, 10.0);

std::string gen_handle(int i) {
    return "User_" + std::to_string(i);
}

int main() {
    std::cout << "=== TWITTER UNIVERSE SIMULATION (STANDALONE) ===" << std::endl;
    std::cout << "Generating 10,000 Users as Physical Particles..." << std::endl;

    int NUM_USERS = 10000;

    // 1. Big Bang
    for(int i=0; i<NUM_USERS; ++i) {
        User u;
        u.id = i;
        u.handle = gen_handle(i);
        users.push_back(u);
        std::vector<double> vec = {interest_dist(gen), interest_dist(gen), interest_dist(gen)};
        social_graph.inject_particle(i, 1.0, u.handle, vec);
    }

    // 2. Physics Simulation
    std::cout << "[Physics] Simulating Social Gravity (Barnes-Hut)..." << std::endl;

    auto start = std::chrono::high_resolution_clock::now();
    for(int step=0; step<10; ++step) { // 10 steps for demo speed
        social_graph.simulate_gravity_bh();
        if (step % 2 == 0) std::cout << "  > Step " << step << " complete." << std::endl;
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "  > Simulation Time: " << std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count() << "ms" << std::endl;

    // 3. Interaction
    std::cout << "[Interaction] Calculating Emergent Graph..." << std::endl;
    long follows = 0;
    auto& particles = social_graph.get_universe_mutable();

    for(int i=0; i<NUM_USERS; ++i) {
        // Sample random users for potential connection
        for(int k=0; k<20; ++k) {
            int j = gen() % NUM_USERS;
            if (i == j) continue;
            double dist_sq = particles[i].position.distance_sq(particles[j].position);
            if (dist_sq < 5.0) {
                users[i].following.push_back(j);
                follows++;
                particles[j].mass += 0.05; // Clout increase
            }
        }

        if (particles[i].mass > 1.2) {
            Tweet t;
            t.id = tweets.size();
            t.author_id = i;
            t.content = "Content from " + users[i].handle;
            tweets.push_back(t);
        }
    }

    std::cout << "=== RESULTS ===" << std::endl;
    std::cout << "Total Users: " << NUM_USERS << std::endl;
    std::cout << "Total Follows: " << follows << " (Emergent)" << std::endl;
    std::cout << "Total Tweets: " << tweets.size() << std::endl;

    // Calculate Entropy
    double entropy = 0;
    for(auto& p : particles) {
        double e = 0;
        for(double c : p.position.coords) e += c*c;
        entropy += std::sqrt(e);
    }
    entropy /= particles.size();
    std::cout << "System Entropy: " << entropy << std::endl;

    return 0;
}
