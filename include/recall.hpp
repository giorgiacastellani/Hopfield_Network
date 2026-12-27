#ifndef RECALL_HPP
#define RECALL_HPP

#include "acquisition.hpp"

#include <vector>

namespace Hopfield {

double calculateEnergy(const HopfieldPattern& pattern,
                       const std::vector<std::vector<double>>& weights);

void patternUpdate(HopfieldPattern& pattern,
                   const std::vector<std::vector<double>>& weights);

} // namespace Hopfield

#endif //RECALL_HPP
