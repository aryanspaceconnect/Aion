# AION MATH: The Theoretical Foundation

AION's ranking is not a magic black box. It is the result of 10 intersecting mathematical fields.

## 1. Vector Space Model (Linear Algebra)
*Concept:* Documents and Queries are vectors in a high-dimensional space.
*Equation:* $ \text{Sim}(D, Q) = \cos(\theta) = \frac{\mathbf{D} \cdot \mathbf{Q}}{\|\mathbf{D}\| \|\mathbf{Q}\|} $
*Implementation:* The Core calculates dot products using SIMD instructions for speed.

## 2. PageRank (Markov Chains)
*Concept:* The authority of a page is the probability of a random surfer landing on it.
*Equation:* $ PR(A) = (1-d) + d \sum_{i=1}^{n} \frac{PR(T_i)}{C(T_i)} $
*Implementation:* Computed offline by the Java Harvester on the Link Graph.

## 3. Bayesian Inference (Probability)
*Concept:* Updating the probability of relevance given new evidence (User Feedback).
*Equation:* $ P(Rel|Feed) = \frac{P(Feed|Rel) P(Rel)}{P(Feed)} $
*Implementation:* The Python Cortex uses this to adjust weights based on feedback logs.

## 4. Shannon Entropy (Information Theory)
*Concept:* Measuring the "information content" of a term. Rare terms have higher entropy/value.
*Equation:* $ H(X) = - \sum p(x) \log p(x) $
*Implementation:* Used to calculate IDF (Inverse Document Frequency) dynamically.

## 5. HITS (Graph Theory)
*Concept:* Separating "Hubs" (lists of links) from "Authorities" (content).
*Equation:* $ A(p) = \sum_{q \to p} H(q) $
*Implementation:* Used to detect spam farms (high Hub score, zero Authority).

## 6. LambdaMART (Learning to Rank)
*Concept:* Minimizing a loss function defined on the ranking list itself (NDCG).
*Implementation:* The "Genetic" optimization step uses gradient boosting principles to tune weights.

## 7. Group Theory (Abstract Algebra)
*Concept:* Invariance under permutation. A query "cheap fast cars" is in the same symmetric group as "fast cheap cars".
*Implementation:* The Tokenizer maps permutations to a canonical "Coset Representative" ID.

## 8. Logistic Regression (Statistics)
*Concept:* Mapping a linear combination of features to a probability (0 to 1).
*Equation:* $ \sigma(z) = \frac{1}{1 + e^{-z}} $
*Implementation:* The final "Trust Score" is a sigmoid function of various signals.

## 9. Okapi BM25 (Probabilistic Retrieval)
*Concept:* The saturation of term frequency. (More mentions != linear gain).
*Equation:* $ \text{score} \propto \frac{tf \cdot (k_1 + 1)}{tf + k_1 \cdot (1 - b + b \cdot L)} $
*Implementation:* The baseline scoring function in the C++ Kernel.

## 10. Game Theory (Nash Equilibrium)
*Concept:* Modeling the "Adversarial Game" between SEO Spammers and the Engine.
*Strategy:* We assume spammers optimize $X$. We choose ranking function $Y$ such that deviations from honest content yield diminishing returns (Nash Equilibrium).
