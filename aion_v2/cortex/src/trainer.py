import json
import numpy as np
import os
import sys
import math
from dataclasses import dataclass
from typing import List, Dict

# AION Cortex: Evolutionary Optimizer
# FIRST PRINCIPLES:
# 1. Gradient Free: We don't have differentiable ranking functions (yet). Use Evolution.
# 2. Online Learning: Adapts to user feedback nightly.
# 3. Robustness: Prevents weights from diverging to infinity.

CONFIG_FILE = "aion_weights.json"
FEEDBACK_LOG = "feedback_vectors.log"

@dataclass
class Genotype:
    k1: float           # BM25 Term Saturation
    b: float            # BM25 Length Normalization
    w_semantic: float   # Vector Sim Weight
    w_trust: float      # PageRank Weight
    w_freshness: float  # Time Decay Weight

    def to_vector(self) -> np.ndarray:
        return np.array([self.k1, self.b, self.w_semantic, self.w_trust, self.w_freshness])

    @staticmethod
    def from_vector(vec: np.ndarray) -> 'Genotype':
        return Genotype(
            k1=max(0.1, vec[0]), # Constraints
            b=max(0.0, min(1.0, vec[1])),
            w_semantic=max(0.0, vec[2]),
            w_trust=max(0.0, vec[3]),
            w_freshness=max(0.0, vec[4])
        )

@dataclass
class FeedbackStats:
    """Pre-aggregated feedback statistics for O(1) fitness evaluation."""
    pos_count: int = 0
    neg_count: int = 0

class EvolutionEngine:
    def __init__(self, population_size=20, sigma=0.1):
        self.pop_size = population_size
        self.sigma = sigma # Mutation strength
        self.current_weights = self.load_weights()
        self.rng = np.random.default_rng()

    def load_weights(self) -> Genotype:
        if os.path.exists(CONFIG_FILE):
            with open(CONFIG_FILE, 'r') as f:
                data = json.load(f)
                return Genotype(**data)
        return Genotype(1.2, 0.75, 0.3, 0.4, 0.1)

    def load_feedback(self) -> List[Dict]:
        """
        Parses feedback logs.
        Format: {"Query": "...", "RelevanceDelta": -1.0, ...}
        """
        data = []
        if os.path.exists(FEEDBACK_LOG):
            with open(FEEDBACK_LOG, 'r') as f:
                for line in f:
                    try:
                        data.append(json.loads(line))
                    except:
                        pass
        return data

    def preprocess_feedback(self, feedback: List[Dict]) -> FeedbackStats:
        """
        Aggregates feedback into O(1) statistics to optimize fitness evaluation.
        Complexity: O(N)
        """
        stats = FeedbackStats()
        for entry in feedback:
            relevance = entry.get('RelevanceDelta', 0.0)
            if relevance < 0:
                stats.neg_count += 1
            elif relevance > 0:
                stats.pos_count += 1
        return stats

    def evaluate_fitness(self, gene: Genotype, stats: FeedbackStats) -> float:
        """
        Simulates how well a set of weights would have performed given the feedback.
        Uses pre-aggregated statistics for O(1) evaluation.
        """
        loss = 0.0

        # Negative Feedback Contribution
        # Original: loss += (gene.w_semantic * 0.5) + (gene.k1 * 0.1)
        if stats.neg_count > 0:
            loss += stats.neg_count * ((gene.w_semantic * 0.5) + (gene.k1 * 0.1))

        # Positive Feedback Contribution
        # Original: loss -= (gene.w_semantic * 0.5) + (gene.w_trust * 0.5)
        if stats.pos_count > 0:
            loss -= stats.pos_count * ((gene.w_semantic * 0.5) + (gene.w_trust * 0.5))

        return -loss # Maximize Fitness

    def optimize(self):
        print(f"[CORTEX] Starting Evolution. Baseline: {self.current_weights}")
        feedback = self.load_feedback()
        if not feedback:
            print("[CORTEX] No feedback data. Sleeping.")
            return

        # Pre-process feedback once (O(N))
        stats = self.preprocess_feedback(feedback)

        # 1. Generate Population (Mutation)
        base_vec = self.current_weights.to_vector()
        population = []

        for _ in range(self.pop_size):
            noise = self.rng.normal(0, self.sigma, size=base_vec.shape)
            mutated = base_vec + noise
            population.append(Genotype.from_vector(mutated))

        # 2. Evaluate (O(P))
        scores = []
        for gene in population:
            scores.append(self.evaluate_fitness(gene, stats))

        # 3. Select (Top 20%)
        # Simple Truncation Selection
        indices = np.argsort(scores)[::-1] # Descending
        top_k = self.pop_size // 5
        elite_indices = indices[:top_k]

        # 4. Recombine (Average of Elites)
        new_vec = np.zeros_like(base_vec)
        for idx in elite_indices:
            new_vec += population[idx].to_vector()
        new_vec /= top_k

        new_genotype = Genotype.from_vector(new_vec)

        # Log Improvement
        best_score = scores[indices[0]]
        print(f"[CORTEX] Best Fitness: {best_score}")
        print(f"[CORTEX] New Genotype: {new_genotype}")

        # 5. Commit
        self.save_weights(new_genotype)

    def save_weights(self, gene: Genotype):
        with open(CONFIG_FILE, 'w') as f:
            json.dump(gene.__dict__, f, indent=4)

if __name__ == "__main__":
    engine = EvolutionEngine()
    engine.optimize()
