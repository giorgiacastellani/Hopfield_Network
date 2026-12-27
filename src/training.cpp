#include "../include/training.hpp"
#include <algorithm> 
#include <fstream>   
#include <stdexcept> 

namespace Hopfield {


void NetworkTrainer::addPattern(const HopfieldPattern& pattern)
{
  if (pattern.getSize() != pattern_size_) {
    throw std::invalid_argument("Invalid pattern size!");
  }

  const std::vector<int>& data = pattern.getData();
  if (std::any_of(data.begin(), data.end(),
                  [](int value) { return value != 1 && value != -1; })) {
    throw std::invalid_argument(
        "Pattern contains values other than +1 and -1!");
  }
  patterns_.push_back(pattern);
}

std::size_t NetworkTrainer::getPatternCount() const
{
  return patterns_.size();
}

std::size_t NetworkTrainer::getPatternSize() const
{
  return pattern_size_;
}

bool NetworkTrainer::empty() const
{
  return patterns_.empty();
}


std::vector<std::vector<double>> NetworkTrainer::train()
    const 
{
  if (patterns_.empty()) {
    throw std::invalid_argument("Cannot train: pattern dataset is empty!");
  }

  std::size_t N = pattern_size_;
  std::size_t P = patterns_.size();

  std::vector<std::vector<double>> weights(N, std::vector<double>(N, 0.0));

  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = i + 1; j < N; ++j) {
      double sum = 0.0;

      for (std::size_t mu = 0; mu < P; ++mu) {
        sum += patterns_[mu][i] * patterns_[mu][j];
      }

      double weight_val = sum / static_cast<double>(N);

      weights[i][j] = weight_val;
      weights[j][i] = weight_val;
    }
  }

  return weights;
}
bool NetworkTrainer::saveWeightsToFile(
    const std::filesystem::path& filepath,
    const std::vector<std::vector<double>>& weights) const
{
  std::ofstream file(filepath);

  if (!file.is_open()) {
    return false;
  }

  std::size_t N = weights.size(); 

  file << N << "\n";

  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < N; ++j) {
      file << weights[i][j] << " ";
    }
    file << "\n"; 
  }

  return true;
}
std::vector<std::vector<double>>
NetworkTrainer::loadWeightsFromFile(const std::filesystem::path& filepath) const
{
  std::ifstream file(filepath);
  if (!file.is_open()) {
    throw std::runtime_error("Error: Unable to open weights file!");
  }

  std::size_t N = 0;
  file >> N;

  if (N != pattern_size_) {
    throw std::runtime_error(
        "Error: N dimension in file does not match network size!");
  }

  std::vector<std::vector<double>> weights(N, std::vector<double>(N));

  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < N; ++j) {
      file >> weights[i][j];
    }
  }
  if (file.fail()) { 
    throw std::runtime_error("Error: weights file is incomplete!");
  }

  return weights;
}

} // namespace Hopfield
