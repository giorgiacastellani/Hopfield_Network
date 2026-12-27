#ifndef TRAINING_HPP
#define TRAINING_HPP

#include "acquisition.hpp"
#include <cstddef> 
#include <filesystem>
#include <vector>

namespace Hopfield {

class NetworkTrainer
{
 private:
  std::size_t pattern_size_; 
  std::vector<HopfieldPattern>
      patterns_; 

 public:
 explicit NetworkTrainer(std::size_t pattern_size)
      : pattern_size_(pattern_size)
  {}


  void addPattern(const HopfieldPattern& pattern);

  std::size_t getPatternCount() const;

  std::size_t getPatternSize() const;

  bool empty() const;
  

  

  std::vector<std::vector<double>>
  train() const;

  bool saveWeightsToFile(const std::filesystem::path& filepath,
                         const std::vector<std::vector<double>>& weights) const;
  std::vector<std::vector<double>>
  loadWeightsFromFile(const std::filesystem::path& filepath) const;
};

} // namespace Hopfield

#endif // TRAINING_HPP