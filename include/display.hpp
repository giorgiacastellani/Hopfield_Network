#ifndef DISPLAY_HPP
#define DISPLAY_HPP

#include <string>
#include <iostream>

namespace Hopfield {
// Funzione per visualizzare la finestra SFML
void showResults(const std::string& path_clean,
                 const std::string& path_corrupted,
                 const std::string& path_reconstructed);


// Gestisce la lettura e la validazione dell'input da terminale
int getValidInput(int min, int max);
}

#endif // DISPLAY_HPP
