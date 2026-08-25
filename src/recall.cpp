#include "../include/recall.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>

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

  if (N == 0 || weights.empty() || weights.size() != N
      || weights[0].size() != N) {
    std::cout << "La matrice dei pesi deve essere quadrata e la sua dimensione "
                 "deve coincidere con N! \n";
    return 0.0;
  }

  double energy = 0.0;

  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < N; ++j) {
      energy += weights[i][j] * pattern[i] * pattern[j];
    }
  }

  return -0.5 * energy;
}

void patternUpdate(Hopfield::HopfieldPattern& pattern,
                   std::vector<std::vector<double>>& weights)
{
  std::size_t N = pattern.getSize();

  if (weights.empty() || weights.size() != N) {
    throw std::invalid_argument("Errore: la matrice dei pesi non e' valida!");
  }

  bool converged = false;

  double current_energy = calculateEnergy(pattern, weights);
  std::cout << "Energia associata al pattern corrotto: " << current_energy
            << "\n";

  while (!converged) {
    converged = true; // assumiamo che la rete sia stabile al principio di ogni
                      // iterazione

    for (size_t i = 0; i < N; ++i) {
      if (weights[i].size() != N) {
        throw std::invalid_argument(
            "Errore: la matrice dei pesi non è quadrata!");
      }

      double sum = 0.0;

      // Somma pesata: W_ij * s_j
      for (std::size_t j = 0; j < N; ++j) {
        sum += weights[i][j] * pattern[j];
      }

      // Calcolo del nuovo stato
      int new_state = 0;
      if (sum >= 0.0) {
        new_state = 1;
      } else {
        new_state = -1;
      }

      // Se il neurone cambia stato, aggiorniamo e continuiamo il while
      if (new_state != pattern[i]) {
        pattern[i] = new_state;
        converged  = false;
      }
    }

    double new_energy = calculateEnergy(pattern, weights);
    std::cout << "Energia associata al pattern ricostruito: " << new_energy
              << "\n";
  }
}
} // namespace Hopfield