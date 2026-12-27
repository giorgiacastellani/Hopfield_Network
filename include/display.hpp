#ifndef DISPLAY_HPP
#define DISPLAY_HPP

#include <string>


namespace Hopfield {
void showResults(const std::string& path_clean,
                 const std::string& path_corrupted,
                 const std::string& path_reconstructed);


int getValidInput(int min, int max);
} //namespace Hopfield

#endif //DISPLAY_HPP
