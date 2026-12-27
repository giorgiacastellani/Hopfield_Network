#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "../include/acquisition.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <filesystem>
#include <fstream>



TEST_CASE("'HopfieldPattern' constructor and quick methods")
{
  SUBCASE("Default constructor")
  {
    Hopfield::HopfieldPattern pattern;
    CHECK(pattern.getWidth() == 0);
    CHECK(pattern.getHeight() == 0);
    CHECK(pattern.getSize() == 0);
  }

  SUBCASE("User-defined constructor")
  {
    unsigned int w = 3;
    unsigned int h = 2;
    Hopfield::HopfieldPattern pattern(w, h);

    CHECK(pattern.getWidth() == w);
    CHECK(pattern.getHeight() == h);
    CHECK(pattern.getSize() == 6);

    bool all_inactive = true;
    for (std::size_t i = 0; i < pattern.getSize(); ++i) {
      if (pattern[i] != -1) {
        all_inactive = false;
        break;
      }
    }
    CHECK(all_inactive);
  }

  SUBCASE("Access operator []")
  {
    Hopfield::HopfieldPattern pattern(2, 2); 

    pattern[0] = 1;
    pattern[3] = 1;

    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
    CHECK(pattern[2] == -1);
    CHECK(pattern[3] == 1);
  }

  SUBCASE("Identical patterns should be equal")
  {
    Hopfield::HopfieldPattern p1(std::vector<int>{1, -1, 1, -1});
    Hopfield::HopfieldPattern p2(std::vector<int>{1, -1, 1, -1});

    CHECK(p1 == p2);
  }

  SUBCASE("Different patterns should not be equal")
  {
    Hopfield::HopfieldPattern p1(std::vector<int>{1, -1, 1, -1});
    Hopfield::HopfieldPattern p2(std::vector<int>{1, 1, -1, -1});

    CHECK_FALSE(p1 == p2);
}
}

TEST_CASE("Binarization method")
{
  SUBCASE("Black&White pixels")
  {
    sf::Image img;
    img.create(2, 1);
    img.setPixel(0, 0, sf::Color::White);
    img.setPixel(1, 0, sf::Color::Black);

    Hopfield::HopfieldPattern pattern;
    pattern.binarize(img);

    CHECK(pattern.getWidth() == 2);
    CHECK(pattern.getHeight() == 1);
    CHECK(pattern.getSize()
          == static_cast<std::size_t>(img.getSize().x)
                 * static_cast<std::size_t>(img.getSize().y));
    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
  }

  SUBCASE("Threshold value")
  {
    sf::Image img;
    img.create(2, 1);

    img.setPixel(0, 0, sf::Color(127, 127, 127));
    img.setPixel(1, 0, sf::Color(126, 126, 126));

    Hopfield::HopfieldPattern pattern;
    pattern.binarize(img, 127.0f);

    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
  }

  SUBCASE("Custom threshold")
  {
    sf::Image img;
    img.create(1, 1);

    img.setPixel(0, 0, sf::Color(180, 180, 180));

    Hopfield::HopfieldPattern pattern;

    pattern.binarize(img, 127.0f);
    CHECK(pattern[0] == 1);

    pattern.binarize(img, 200.0f);
    CHECK(pattern[0] == -1);
  }

  SUBCASE("Index validity")
  {
    sf::Image img;
    img.create(2, 2);

    img.setPixel(0, 0, sf::Color::White);
    img.setPixel(1, 0, sf::Color::Black);
    img.setPixel(0, 1, sf::Color::Black);
    img.setPixel(1, 1, sf::Color::White);

    Hopfield::HopfieldPattern pattern;
    pattern.binarize(img, 127.0f);

    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
    CHECK(pattern[2] == -1);
    CHECK(pattern[3] == 1);
  }
}

TEST_CASE("Bilinear interpolation method")
{
  SUBCASE("Empty Source Image")
  {
    Hopfield::HopfieldPattern pattern;

    sf::Image empty_image;
    Hopfield::HopfieldPattern empty_image_pattern =
        pattern.interpolate(empty_image, 20, 20);

    CHECK(empty_image_pattern.getWidth() == 0);
    CHECK(empty_image_pattern.getHeight() == 0);
    CHECK(empty_image_pattern.getSize() == 0);
  }

  SUBCASE("Zero target dimensions")
  {
    Hopfield::HopfieldPattern pattern;

    sf::Image valid_image;
    valid_image.create(50, 50, sf::Color::White);

    Hopfield::HopfieldPattern zero_width_pattern =
        pattern.interpolate(valid_image, 0, 20);
    CHECK(zero_width_pattern.getWidth() == 0);
    CHECK(zero_width_pattern.getHeight() == 0);
    CHECK(zero_width_pattern.getSize() == 0);

    Hopfield::HopfieldPattern zero_height_pattern =
        pattern.interpolate(valid_image, 20, 0);
    CHECK(zero_height_pattern.getWidth() == 0);
    CHECK(zero_height_pattern.getHeight() == 0);
    CHECK(zero_height_pattern.getSize() == 0);
  }

  SUBCASE("Dimensions and neuron count")
  {
    sf::Image source_image;
    source_image.create(137, 89, sf::Color::Red);

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern resized_pattern =
        pattern.interpolate(source_image, 20, 20);

    CHECK(resized_pattern.getWidth() == 20);
    CHECK(resized_pattern.getHeight() == 20);
    CHECK(resized_pattern.getSize() == 400);
  }

  SUBCASE("Solid colors (all white and all black)")
  {
    sf::Image white_image, black_image;
    white_image.create(100, 100, sf::Color::White);
    black_image.create(100, 100, sf::Color::Black);

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern white_pattern =
        pattern.interpolate(white_image, 10, 10);
    Hopfield::HopfieldPattern black_pattern =
        pattern.interpolate(black_image, 10, 10);

    for (std::size_t i = 0; i < white_pattern.getSize(); ++i) {
      CHECK(white_pattern[i] == 1);
    }

    for (std::size_t i = 0; i < black_pattern.getSize(); ++i) {
      CHECK(black_pattern[i] == -1);
    }
  }

  SUBCASE("Binarization threshold (split image)")
  {
    sf::Image split_image;
    split_image.create(100, 100, sf::Color::Black);
    for (unsigned int x = 0; x < 100; ++x) {
      for (unsigned int y = 0; y < 50; ++y) {
        split_image.setPixel(x, y, sf::Color::White);
      }
    }

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern scaled_pattern =
        pattern.interpolate(split_image, 10, 10);

    for (std::size_t i = 0; i < 50; ++i) {
      CHECK(scaled_pattern[i] == 1);
    }

    for (std::size_t i = 50; i < 100; ++i) {
      CHECK(scaled_pattern[i] == -1);
    }
  }

  SUBCASE("Non-square resizing and dimension getters")
  {
    sf::Image src_image;
    src_image.create(200, 100, sf::Color::White);

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern resized = pattern.interpolate(src_image, 20, 5);

    CHECK(resized.getWidth() == 20);
    CHECK(resized.getHeight() == 5);
    CHECK(resized.getSize() == 100);  

    for (std::size_t i = 0; i < resized.getSize(); ++i) {
      CHECK(resized[i] == 1);
    }
  }
}

TEST_CASE("Interpolation averages the neighbouring pixels")
{
  SUBCASE("Horizontal average")
  {
    sf::Image img;
    img.create(3, 1);
    img.setPixel(0, 0, sf::Color(0, 0, 0));
    img.setPixel(1, 0, sf::Color(100, 100, 100));
    img.setPixel(2, 0, sf::Color(200, 200, 200));

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern resized = pattern.interpolate(img, 2, 1);

    CHECK(resized[0] == -1);
    CHECK(resized[1] == 1);
  }

  SUBCASE("Vertical average")
  {
    sf::Image img;
    img.create(1, 3);
    img.setPixel(0, 0, sf::Color(0, 0, 0));
    img.setPixel(0, 1, sf::Color(100, 100, 100));
    img.setPixel(0, 2, sf::Color(200, 200, 200));

    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern resized = pattern.interpolate(img, 1, 2);

    CHECK(resized[0] == -1);
    CHECK(resized[1] == 1);
  }
}
TEST_CASE("saveToFile method")
{
  SUBCASE("Empty image")
  {
    Hopfield::HopfieldPattern pattern1(0, 5,
                                       {}); 
    Hopfield::HopfieldPattern pattern2(5, 0,
                                       {}); 
    Hopfield::HopfieldPattern
        pattern3; 

    CHECK(pattern1.saveToFile("out1.png") == false);
    CHECK(pattern2.saveToFile("out2.png") == false);
    CHECK(pattern3.saveToFile("out3.png") == false);
  }

  SUBCASE("Exported image dimensions")
  {
    Hopfield::HopfieldPattern pattern(2, 1, {1, 1});

    CHECK(pattern.saveToFile("out.png") == true);

    sf::Image saved_image;
    REQUIRE(saved_image.loadFromFile("out.png"));
    CHECK(saved_image.getSize().x == 2);
    CHECK(saved_image.getSize().y == 1);

    std::filesystem::remove("out.png");
  }

  SUBCASE("Invalid data values rejection")
  {
    Hopfield::HopfieldPattern pattern(2, 2, {1, 1, -1, 3});

    CHECK(pattern.saveToFile("out.png") == false);  
  }

  SUBCASE("Pixel color mapping correctness")
  {
    Hopfield::HopfieldPattern pattern(2, 1, {1, -1});

    REQUIRE(pattern.saveToFile("test_colors.png"));

    sf::Image saved_image;
    REQUIRE(saved_image.loadFromFile("test_colors.png"));

    CHECK(saved_image.getPixel(0, 0) == sf::Color::White);
    CHECK(saved_image.getPixel(1, 0) == sf::Color::Black);

    std::filesystem::remove("test_colors.png");
  }
}

TEST_CASE("Pattern corruption - edge cases")
{
  std::vector<int> data = {1, 1, 1, 1};
  Hopfield::HopfieldPattern original(2, 2, data);

  SUBCASE("Zero or negative noise rate")
  {
    Hopfield::HopfieldPattern corrupted = original.corruptNoise(0.0f);
    CHECK(corrupted.getSize() == 4);
    for (std::size_t i = 0; i < corrupted.getSize(); ++i) {
      CHECK(corrupted[i] == original[i]);
    }
  }

  SUBCASE("Zero or negative systematic cut")
  {
    Hopfield::HopfieldPattern corrupted = original.corruptSystematic(0.0f);
    CHECK(corrupted.getSize() == 4);
    for (std::size_t i = 0; i < corrupted.getSize(); ++i) {
      CHECK(corrupted[i] == original[i]);
    }
  }

  SUBCASE("Empty pattern corruption handling")
  {
    Hopfield::HopfieldPattern empty_pattern;
    Hopfield::HopfieldPattern corrupted_noise =
        empty_pattern.corruptNoise(0.5f);
    Hopfield::HopfieldPattern corrupted_cut =
        empty_pattern.corruptSystematic(0.5f);

    CHECK(corrupted_noise.getSize() == 0);
    CHECK(corrupted_cut.getSize() == 0);
  }
}

TEST_CASE("Systematic pattern corruption")
{
  std::vector<int> data = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  Hopfield::HopfieldPattern original(10, 1, data);

  Hopfield::HopfieldPattern corrupted = original.corruptSystematic(0.5f);

  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(corrupted[i] == 1);
  }

  for (std::size_t i = 5; i < 10; ++i) {
    CHECK(corrupted[i] == -1);
  }
}

TEST_CASE("Random noise pattern corruption")
{
  std::vector<int> data(100, 1); 
  Hopfield::HopfieldPattern original(100, 1, data);

  auto corrupted = original.corruptNoise(0.3f);

  CHECK(corrupted.getWidth() == original.getWidth());
  CHECK(corrupted.getHeight() == original.getHeight());
  CHECK(corrupted.getSize() == original.getSize());

  int inverted_count = 0;
  for (std::size_t i = 0; i < original.getSize(); ++i) {
    if (corrupted[i] != original[i]) {
      inverted_count++;
    }
  }

  CHECK(inverted_count >= 10);
  CHECK(inverted_count <= 50);
}


TEST_CASE("'NetworkTrainer' state and weight matrix computation")
{
  SUBCASE("Initial state and getters")
  {
    Hopfield::NetworkTrainer trainer(9); 
    CHECK(trainer.getPatternSize() == 9);
    CHECK(trainer.getPatternCount()
          == 0); 
    CHECK(trainer.empty() == true);
  }

  SUBCASE("Pattern validation")
  {
    Hopfield::NetworkTrainer trainer(3);

    Hopfield::HopfieldPattern p_valid(
        3, 1, {1, -1, 1}); 
    trainer.addPattern(p_valid);
    CHECK(trainer.getPatternCount() == 1);
    CHECK(trainer.empty() == false);

    Hopfield::HopfieldPattern p_wrong_size(4, 1, {1, -1, 1, -1});
    CHECK_THROWS(trainer.addPattern(
        p_wrong_size)); 
    CHECK(trainer.getPatternCount() == 1); 

    Hopfield::HopfieldPattern p_invalid_val(3, 1, {1, 0, -1});
    CHECK_THROWS(trainer.addPattern(p_invalid_val));
    CHECK(trainer.getPatternCount() == 1);
  }

  SUBCASE("Exception on training empty dataset")
  {
    Hopfield::NetworkTrainer trainer(4);

    REQUIRE_THROWS_AS(
        trainer.train(),
        std::invalid_argument); 
  }

  SUBCASE("Weight matrix calculation (Hebb's rule)")
  {
    Hopfield::NetworkTrainer trainer(3);

    Hopfield::HopfieldPattern p1(3, 1, {1, -1, 1});
    Hopfield::HopfieldPattern p2(3, 1, {1, 1, -1});

    trainer.addPattern(p1);
    trainer.addPattern(p2);

    auto W = trainer.train();

    CHECK(W.size() == 3);
    CHECK(W[0].size() == 3); 

    CHECK(W[0][0] == 0.0);
    CHECK(W[1][1] == 0.0);
    CHECK(W[2][2] == 0.0);

    CHECK(W[0][1] == W[1][0]);
    CHECK(W[0][2] == W[2][0]);
    CHECK(W[1][2] == W[2][1]);

    CHECK(W[0][1] == 0.0);

    CHECK(W[1][2] == doctest::Approx(-2.0 / 3.0));
  }
}
TEST_CASE("Weight matrix file persistence")
{
  SUBCASE("Saving and reading output file")
  {
    Hopfield::NetworkTrainer trainer(
        2);

    Hopfield::HopfieldPattern p1(2, 1, {1, -1});
    trainer.addPattern(p1);

    auto W                              = trainer.train();
    std::filesystem::path test_filepath = "test_weights_output.txt";

    CHECK(trainer.saveWeightsToFile(test_filepath, W) == true);

    CHECK(std::filesystem::exists(test_filepath) == true);

    std::ifstream file(test_filepath);
    REQUIRE(file.is_open());

    std::size_t read_N;
    file >> read_N;
    CHECK(read_N == 2); 

    double w00, w01, w10, w11;
    file >> w00 >> w01 >> w10 >> w11;

    CHECK(w00 == 0.0);
    CHECK(w01 == W[0][1]);
    CHECK(w10 == W[1][0]);
    CHECK(w11 == 0.0);

    file.close();

    std::filesystem::remove(test_filepath);
  }
}
TEST_CASE("NetworkTrainer - loadWeightsFromFile")
{
  const std::size_t network_size = 2;
  Hopfield::NetworkTrainer trainer(network_size);

  SUBCASE("Correct reading from valid file")
  {
    const std::filesystem::path temp_file = "temp_valid_weights.txt";

    {
      std::ofstream stream(temp_file);
      stream << "2\n0.0 0.5\n0.5 0.0\n";
    }

    const auto loaded_weights = trainer.loadWeightsFromFile(temp_file);
    const std::vector<std::vector<double>> expected_weights = {{0.0, 0.5},
                                                               {0.5, 0.0}};

    CHECK(loaded_weights == expected_weights);

    std::filesystem::remove(temp_file);
  }

  SUBCASE("Non-existent file - Handles opening error")
  {
    const std::filesystem::path invalid_path = "non_existent_file.txt";
    CHECK_THROWS_AS(trainer.loadWeightsFromFile(invalid_path),
                    std::runtime_error);
  }

  SUBCASE("Size mismatch - Incompatible N dimension")
  {
    const std::filesystem::path temp_file = "temp_mismatch_weights.txt";
    {
      std::ofstream stream(temp_file);
      stream << "3\n0.0 0.0 0.0\n0.0 0.0 0.0\n0.0 0.0 0.0\n";
    }

    CHECK_THROWS_AS(trainer.loadWeightsFromFile(temp_file), std::runtime_error);

    std::filesystem::remove(temp_file);
  }

  SUBCASE("Round-Trip Test - Save and Load Integration")
  {
    Hopfield::HopfieldPattern sample_pattern(std::vector<int>{1, -1});
    trainer.addPattern(sample_pattern);

    const auto original_weights           = trainer.train();
    const std::filesystem::path temp_file = "temp_roundtrip_weights.txt";

    REQUIRE(trainer.saveWeightsToFile(temp_file, original_weights));
    const auto loaded_weights = trainer.loadWeightsFromFile(temp_file);

    CHECK(loaded_weights == original_weights);

    std::filesystem::remove(temp_file);
  }
}

TEST_CASE("calculateEnergy method")
{
  SUBCASE("Energy values: corrupted pattern vs reconstructed pattern")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1, 1, 1, 1, -1, -1}; 
    Hopfield::HopfieldPattern original_pattern(data_);

    Hopfield::NetworkTrainer trainer(data_.size());
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    Hopfield::HopfieldPattern corrupted_pattern_noise =
        original_pattern.corruptNoise(0.2f);
    Hopfield::HopfieldPattern corrupted_pattern_systematic =
        original_pattern.corruptSystematic(0.2f);

    double energy_corrupted_noise =
        Hopfield::calculateEnergy(corrupted_pattern_noise, weights);
    double energy_corrupted_systematic =
        Hopfield::calculateEnergy(corrupted_pattern_systematic, weights);

    Hopfield::HopfieldPattern reconstructed_pattern_noise =
        corrupted_pattern_noise;
    Hopfield::patternUpdate(reconstructed_pattern_noise, weights);

    Hopfield::HopfieldPattern reconstructed_pattern_systematic =
        corrupted_pattern_systematic;
    Hopfield::patternUpdate(reconstructed_pattern_systematic, weights);

    double energy_reconstructed_noise =
        Hopfield::calculateEnergy(reconstructed_pattern_noise, weights);
    double energy_reconstructed_systematic =
        Hopfield::calculateEnergy(reconstructed_pattern_systematic, weights);

    CHECK(energy_reconstructed_noise <= energy_corrupted_noise);
    CHECK(energy_reconstructed_systematic <= energy_corrupted_systematic);

    CHECK(reconstructed_pattern_noise == original_pattern);
    CHECK(reconstructed_pattern_systematic == original_pattern);
  }

  SUBCASE("Symmetry check")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1, 1, 1, 1, -1, -1}; 
    Hopfield::HopfieldPattern original_pattern(data_);

    Hopfield::NetworkTrainer trainer(data_.size());
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    Hopfield::HopfieldPattern inverted_pattern = original_pattern;
    for (std::size_t i = 0; i < inverted_pattern.getSize(); ++i) {
      inverted_pattern[i] *= -1;
    }

    double e_original = Hopfield::calculateEnergy(original_pattern, weights);
    double e_inverted = Hopfield::calculateEnergy(inverted_pattern, weights);

    CHECK(e_original == e_inverted);
  }

  SUBCASE("Invalid input check")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1}; 
    Hopfield::HopfieldPattern pattern(data_);

    std::vector<std::vector<double>> wrong_size_weights(3,
                                                        std::vector<double>(3));

    std::vector<std::vector<double>> empty_weights;
    CHECK_THROWS_AS(Hopfield::calculateEnergy(pattern, wrong_size_weights),
                    std::invalid_argument);
    CHECK_THROWS_AS(Hopfield::calculateEnergy(pattern, empty_weights),
                    std::invalid_argument);
  }
}
TEST_CASE("Energy has the expected value")
{
  std::vector<std::vector<double>> weights = {{0.0, -0.5}, {-0.5, 0.0}};

  Hopfield::HopfieldPattern stable_pattern(std::vector<int>{1, -1});
  Hopfield::HopfieldPattern unstable_pattern(std::vector<int>{1, 1});

  double energy_stable   = Hopfield::calculateEnergy(stable_pattern, weights);
  double energy_unstable = Hopfield::calculateEnergy(unstable_pattern, weights);

  CHECK(energy_stable == doctest::Approx(-0.5));
  CHECK(energy_unstable == doctest::Approx(0.5));
}

TEST_CASE("patternUpdate method")
{
  SUBCASE("Invalid argument: empty weight matrix")
  {
    Hopfield::HopfieldPattern pattern(std::vector<int>{1, -1, 1});
    std::vector<std::vector<double>> empty_weights;

    CHECK_THROWS_AS(Hopfield::patternUpdate(pattern, empty_weights),
                    std::invalid_argument);
  }

  SUBCASE("Invalid argument: weights' size does not match pattern size")
  {
    Hopfield::HopfieldPattern pattern(std::vector<int>{1, -1, 1});
    std::vector<std::vector<double>> wrong_size_weights(
        2, std::vector<double>(2, 0.0)); 

    CHECK_THROWS_AS(Hopfield::patternUpdate(pattern, wrong_size_weights),
                    std::invalid_argument);
  }

  SUBCASE("Invalid argument: weights matrix is not square")
  {
    Hopfield::HopfieldPattern pattern(std::vector<int>{1, -1, 1});
    std::vector<std::vector<double>> non_square_weights = {
        {0.0, 1.0, -1.0}, {1.0, 0.0}, {-1.0, 1.0, 0.0}};

    CHECK_THROWS_AS(Hopfield::patternUpdate(pattern, non_square_weights),
                    std::invalid_argument);
  }

  SUBCASE("Stable pattern")
  {
    std::vector<std::vector<double>> weights = {{0.0, -1.0}, {-1.0, 0.0}};
    Hopfield::HopfieldPattern stable_pattern(std::vector<int>{1, -1});
    Hopfield::HopfieldPattern original_copy = stable_pattern;

    Hopfield::patternUpdate(stable_pattern, weights);

    CHECK(stable_pattern == original_copy);
  }

  SUBCASE("Corrupted pattern reconstructs correctly")
  {
    Hopfield::HopfieldPattern original_pattern(std::vector<int>{1, 1, 1, 1});
    Hopfield::NetworkTrainer trainer(4);
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    Hopfield::HopfieldPattern corrupted_pattern(std::vector<int>{1, 1, 1, -1});
    Hopfield::HopfieldPattern expected_pattern(std::vector<int>{1, 1, 1, 1});

    Hopfield::patternUpdate(corrupted_pattern, weights);

    CHECK(corrupted_pattern == expected_pattern);
  }
}
TEST_CASE("Recall: special situations")
{
  SUBCASE("Two stored patterns")
  {
    Hopfield::HopfieldPattern p1(std::vector<int>{-1, 1, 1, -1});
    Hopfield::HopfieldPattern p2(std::vector<int>{1, -1, -1, 1});

    Hopfield::NetworkTrainer trainer(4);
    trainer.addPattern(p1);
    trainer.addPattern(p2);
    std::vector<std::vector<double>> weights = trainer.train();

    Hopfield::HopfieldPattern corrupted_pattern(std::vector<int>{1, -1, 1, -1});
    Hopfield::patternUpdate(corrupted_pattern, weights);

    CHECK(corrupted_pattern == p1);
  }

  SUBCASE("More than one iteration is needed")
  {
    std::vector<std::vector<double>> weights = {
        {0.0, 1.0, 0.0}, {1.0, 0.0, 2.0}, {0.0, 2.0, 0.0}};

    Hopfield::HopfieldPattern corrupted_pattern(std::vector<int>{-1, -1, 1});
    Hopfield::HopfieldPattern expected_pattern(std::vector<int>{1, 1, 1});

    Hopfield::patternUpdate(corrupted_pattern, weights);

    CHECK(corrupted_pattern == expected_pattern);
  }

  SUBCASE("A null sum gives +1")
  {
    std::vector<std::vector<double>> weights = {{0.0, 0.0}, {0.0, 0.0}};

    Hopfield::HopfieldPattern corrupted_pattern(std::vector<int>{-1, -1});
    Hopfield::HopfieldPattern expected_pattern(std::vector<int>{1, 1});

    Hopfield::patternUpdate(corrupted_pattern, weights);

    CHECK(corrupted_pattern == expected_pattern);
  }
}
