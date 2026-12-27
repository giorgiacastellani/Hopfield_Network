#include "../include/acquisition.hpp"
#include "../include/display.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <exception>

int main()
{
  try{

  std::filesystem::create_directories("data/text");
  std::filesystem::create_directories("data/images/raw");
  std::filesystem::create_directories("data/images/processed");
  std::filesystem::create_directories("data/images/corrupted");
  std::filesystem::create_directories("data/images/reconstructed");

  unsigned int target_width  = 75;
  unsigned int target_height = 75;
  std::size_t N             = target_width * target_height;
  std::size_t P             = 5; 
  float noise_rate = 0.30f;
  float cut_ratio  = 0.30f;

  Hopfield::NetworkTrainer trainer(N);
  std::vector<Hopfield::HopfieldPattern> original_patterns;

  std::cout << "\n === PATTERN ACQUISITION === \n";

  for (std::size_t i = 0; i < P; ++i) {
    sf::Image original_image;
    std::string input_filename =
        "data/images/raw/img" + std::to_string(i) + ".png";

    if (!original_image.loadFromFile(input_filename)) {
      std::cerr << "Error: unable to load the image! \n";
      return EXIT_FAILURE;
    }

    Hopfield::HopfieldPattern ready_pattern =
    Hopfield::HopfieldPattern::interpolate(original_image, target_width,
                                           target_height);

    std::cout << "Pattern " << i << " acquired successfully("
              << ready_pattern.getSize() << " neurons)\n";

    std::string output_filename =
        "data/images/processed/ready_img" + std::to_string(i) + ".png";
    if (ready_pattern.saveToFile(output_filename)) {
      std::cout << "Saved to:" << output_filename << " \n";
    }

    trainer.addPattern(ready_pattern);
    original_patterns.push_back(ready_pattern);
  }

  std::cout << "\n=== HOPFIELD NETWORK TRAINING === \n";

  std::string weights_filepath = "data/text/weights.txt";

  std::vector<std::vector<double>> weights;
  if (std::filesystem::exists(weights_filepath)) {
    std::cout << "Loading weight matrix from file ('" << weights_filepath
              << "')...\n";
    weights = trainer.loadWeightsFromFile(weights_filepath);
  } else {
    std::cout << "Calculating new weight matrix (Hebb's Rule)...\n";
    weights = trainer.train();

    if (trainer.saveWeightsToFile(weights_filepath, weights)) {
      std::cout << "Weight matrix successfully saved to '" << weights_filepath
                << "'\n";
    } else {
      std::cerr << "Error saving weight matrix!\n";
      return 1;
    }
  }

  int num_images = static_cast<int>(original_patterns.size());

  std::cout << "\n=== IMAGE SELECTION FOR RECALL ===\n";
  std::cout << "Enter image index (0 to " << (num_images - 1)
            << ") or -1 for ALL: ";

  int choice = Hopfield::getValidInput(-1, num_images - 1);
  std::size_t start_idx = (choice == -1) ? 0 : static_cast<std::size_t>(choice);
  std::size_t end_idx   = (choice == -1) ? original_patterns.size()
                                         : static_cast<std::size_t>(choice + 1);

  std::cout << "\n=== CORRUPTED INPUT GENERATION ===\n";

  std::cout << "Select corruption method:\n";
  std::cout << " 1. Random Noise\n";
  std::cout << " 2. Systematic Cut\n";
  std::cout << "Choice (1 or 2): ";
  int corruption_method = Hopfield::getValidInput(1, 2);

  std::vector<Hopfield::HopfieldPattern> corrupted_patterns(
      original_patterns.size());
  std::string prefix = (corruption_method == 1) ? "noise_" : "cut_";

  for (std::size_t i = start_idx; i < end_idx; ++i) {
    const Hopfield::HopfieldPattern& clean_pattern = original_patterns[i];
    Hopfield::HopfieldPattern corrupted_pattern;

    if (corruption_method == 1) {
      corrupted_pattern = clean_pattern.corruptNoise(noise_rate);
    } else {
      corrupted_pattern = clean_pattern.corruptSystematic(cut_ratio);
    }

    std::string corrupted_filename = "data/images/corrupted/corrupted_" + prefix
                                   + std::to_string(i) + ".png";
    corrupted_pattern.saveToFile(corrupted_filename);
    corrupted_patterns[i] = corrupted_pattern;

    std::cout << "Pattern " << i
              << " corrupted successfully -> Generated: " << corrupted_filename
              << "\n";
  }
  std::cout << "\n=== PATTERN RECONSTRUCTION ===\n";

  for (std::size_t i = start_idx; i < end_idx; ++i) {
    std::string clean_file =
        "data/images/processed/ready_img" + std::to_string(i) + ".png";
    std::string corrupted_file = "data/images/corrupted/corrupted_" + prefix
                               + std::to_string(i) + ".png";
    std::string recall_file    = "data/images/reconstructed/reconstructed_"
                               + prefix + std::to_string(i) + ".png";

    Hopfield::HopfieldPattern pattern = corrupted_patterns[i];

    patternUpdate(pattern, weights);

    pattern.saveToFile(recall_file);

    std::cout << "Pattern " << i
              << " reconstructed successfully -> Saved to: " << recall_file
              << "\n";

    Hopfield::showResults(clean_file, corrupted_file, recall_file);
  }

  std::cout << "\n=== EXECUTION COMPLETED SUCCESSFULLY ===\n";

  return 0;
}
catch (const std::exception& e) {     
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  } catch (...) {
    std::cerr << "Unknown exception\n";
    return EXIT_FAILURE;
  }                                        
}
