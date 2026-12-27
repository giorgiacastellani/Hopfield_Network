#include "../include/recall.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric> //È la libreria che contiene l'algoritmo inner_product.

namespace Hopfield {

double calculateEnergy(const HopfieldPattern& pattern,
                       const std::vector<std::vector<double>>& weights)
{
  std::size_t N = pattern.getSize();

  // weights.size() restituisce il numero di righe della matrice
  // weights.empty() darà true se la matrice ha 0 righe e false altrimenti
  // weights[i].size() restituisce il numero di colonne della riga i-esima
  // N: numero di pixel di ciascun pattern
  // P: numero di pattern presentati ... serve solo in fase di addestramento
  // weights deve necessariamente essere NxN perché rappresenta le connessioni

  if (N == 0 || weights.empty() || weights.size() != N || weights[0].size() != N) {
    throw std::invalid_argument("Error: Weight matrix must be square and match pattern size N!");
}
  double energy = 0.0;

  for (std::size_t i = 0; i < N; ++i) {
     energy += pattern[i]
            * std::inner_product(weights[i].begin(), weights[i].end(),
                                 pattern.getData().begin(), 0.0);
  }

  return -0.5 * energy;
}

void patternUpdate(Hopfield::HopfieldPattern& pattern,
                   const std::vector<std::vector<double>>& weights)
{
  std::size_t N = pattern.getSize();

  if (weights.empty() || weights.size() != N) {
    throw std::invalid_argument("Error: Invalid weight matrix!");
  }
for (const auto& row : weights) {
    if (row.size() != N) {
      throw std::invalid_argument("Error: Weight matrix is not square!");
    }
  }
  bool converged        = false;
  std::size_t iteration = 0;
  // energia iniziale del pattern corrotto
  double current_energy = calculateEnergy(pattern, weights);
  std::cout << "[Iteration 0] Energy associated with corrupted pattern:"
            << current_energy << "\n";

  while (!converged) {
    converged = true;
    ++iteration;

    for (size_t i = 0; i < N; ++i) {
            double sum = std::inner_product(weights[i].begin(), weights[i].end(),
                                      pattern.getData().begin(), 0.0);

      // Calcolo del nuovo stato
      int new_state = (sum >= 0.0) ? 1 : -1;

      // Se il neurone cambia stato, aggiorniamo e continuiamo il while
      if (new_state != pattern[i]) {
        pattern[i] = new_state;
        converged  = false;
      }
    }

   // Calcolo e monitoraggio dell'energia all'iterazione corrente E(t)
        current_energy = calculateEnergy(pattern, weights);
        std::cout << "[Iteration " << iteration << "] Energy: " << current_energy << "\n";
    }

    std::cout << "-> Convergence reached in " << iteration << " iterations.\n";
}
} // namespace Hopfield