#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "../include/acquisition.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <filesystem>
#include <fstream>

// https://github.com/doctest/doctest

// --------------------------------
// --- 'ACQUISITION' FILE TESTS ---
// --------------------------------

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

    // verifichiamo anche che tutti i neuroni siano inizializzati a -1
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
    Hopfield::HopfieldPattern pattern(2, 2); // 4 neuroni

    // Modifica tramite operator[] non-const
    pattern[0] = 1;
    pattern[3] = 1;

    // Lettura tramite operator[]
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

    CHECK_FALSE(p1 == p2); // O equivalente: CHECK((p1 == p2) == false);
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

    // Con soglia 127.0f -> deve essere +1
    pattern.binarize(img, 127.0f);
    CHECK(pattern[0] == 1);

    // Con soglia più severa 200.0f -> lo stesso pixel deve diventare -1
    pattern.binarize(img, 200.0f);
    CHECK(pattern[0] == -1);
  }

  SUBCASE("Index validity")
  {
    sf::Image img;
    img.create(2, 2);

    // (0,0): Bianco -> index 0=0*2+0
    // (1,0): Nero   -> index 1=0*2+1
    // (0,1): Nero   -> index 2=2*1+0
    // (1,1): Bianco -> index 3=1*2+1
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

    // Se l'immagine sorgente è vuota (0x0), anche richiedendo un target 20x20
    // la funzione deve fallire in sicurezza e restituire un pattern vuoto (0x0)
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

    // 1. Larghezza target pari a 0 -> Ritorna pattern vuoto (0x0)
    Hopfield::HopfieldPattern zero_width_pattern =
        pattern.interpolate(valid_image, 0, 20);
    CHECK(zero_width_pattern.getWidth() == 0);
    CHECK(zero_width_pattern.getHeight() == 0);
    CHECK(zero_width_pattern.getSize() == 0);

    // 2. Altezza target pari a 0 -> Ritorna pattern vuoto (0x0)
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

    // 1. Immagine tutta bianca -> Ogni singolo neurone deve essere +1
    for (std::size_t i = 0; i < white_pattern.getSize(); ++i) {
      CHECK(white_pattern[i] == 1);
    }

    // 2. Immagine tutta nera -> Ogni singolo neurone deve essere -1
    for (std::size_t i = 0; i < black_pattern.getSize(); ++i) {
      CHECK(black_pattern[i] == -1);
    }
  }

  SUBCASE("Binarization threshold (split image)")
  {
    // 1. Creiamo un'immagine 100x100: Metà superiore BIANCA, metà inferiore
    // NERA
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

    // 2. Controllo metà superiore (primi 50 neuroni -> indici da 0 a 49):
    // devono essere +1
    for (std::size_t i = 0; i < 50; ++i) {
      CHECK(scaled_pattern[i] == 1);
    }

    // 3. Controllo metà inferiore (ultimi 50 neuroni -> indici da 50 a 99):
    // devono essere -1
    for (std::size_t i = 50; i < 100; ++i) {
      CHECK(scaled_pattern[i] == -1);
    }
  }

  SUBCASE("Non-square resizing and dimension getters")
  {
    // 1. Immagine rettangolare sorgente (200x100 pixel)
    sf::Image src_image;
    src_image.create(200, 100, sf::Color::White);

    Hopfield::HopfieldPattern pattern;
    // Ridimensioniamo a una griglia rettangolare di 20x5 neuroni
    Hopfield::HopfieldPattern resized = pattern.interpolate(src_image, 20, 5);

    // 2. Verifica dei getter delle dimensioni
    CHECK(resized.getWidth() == 20);
    CHECK(resized.getHeight() == 5);
    CHECK(resized.getSize() == 100); // 20 * 5 = 100 neuroni totali

    // 3. Verifica che il valore dei neuroni sia coerente (+1)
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
                                       {}); // data_ è vuoto necessariamente
    Hopfield::HopfieldPattern pattern2(5, 0,
                                       {}); // data_ è vuoto necessariamente
    Hopfield::HopfieldPattern
        pattern3; // width_ = 0, height_ = 0, data_ è vuoto (default)

    CHECK(pattern1.saveToFile("out1.png") == false);
    CHECK(pattern2.saveToFile("out2.png") == false);
    CHECK(pattern3.saveToFile("out3.png") == false);
  }

  SUBCASE("Exported image dimensions")
  {
    // creo un oggetto HopfieldPattern con i parametri che voglio io;
    Hopfield::HopfieldPattern pattern(2, 1, {1, 1});

    // salvo l'oggetto su un percorso e controllo che il salvataggio sia
    // avvenuto correttamente, non dovrebbe essere fermato da nessuno dei 3
    // check
    CHECK(pattern.saveToFile("out.png") == true);

    // credo un oggetto immagine e usando il metodo SFML lo carico
    sf::Image saved_image;
    REQUIRE(saved_image.loadFromFile("out.png"));
    // check vero e proprio: l'oggetto salvato è stato salvato con le stesse
    // dimensioni di pattern?
    CHECK(saved_image.getSize().x == 2);
    CHECK(saved_image.getSize().y == 1);

    std::filesystem::remove("out.png");
  }

  SUBCASE("Invalid data values rejection")
  {
    Hopfield::HopfieldPattern pattern(2, 2, {1, 1, -1, 3});

    CHECK(pattern.saveToFile("out.png") == false); // per via della presenza di
                                                   // 3
  }

  SUBCASE("Pixel color mapping correctness")
  {
    // Pattern 2x1: primo valore 1 (Bianco), secondo valore -1 (Nero)
    Hopfield::HopfieldPattern pattern(2, 1, {1, -1});

    REQUIRE(pattern.saveToFile("test_colors.png"));

    sf::Image saved_image;
    REQUIRE(saved_image.loadFromFile("test_colors.png"));

    // Verifica la corrispondenza dei colori sui singoli pixel
    CHECK(saved_image.getPixel(0, 0) == sf::Color::White);
    CHECK(saved_image.getPixel(1, 0) == sf::Color::Black);

    std::filesystem::remove("test_colors.png");
  }
}

// test distorsione pattern
TEST_CASE("Pattern corruption - edge cases")
{
  // Pattern di prova: 4 pixel (2x2) tutti a +1
  std::vector<int> data = {1, 1, 1, 1};
  Hopfield::HopfieldPattern original(2, 2, data);

  // Rumore nullo o negativo (0%) non modifica l'immagine"
  SUBCASE("Zero or negative noise rate")
  {
    Hopfield::HopfieldPattern corrupted = original.corruptNoise(0.0f);
    CHECK(corrupted.getSize() == 4);
    for (std::size_t i = 0; i < corrupted.getSize(); ++i) {
      CHECK(corrupted[i] == original[i]);
    }
  }

  // Taglio nullo o negativo (0%) non modifica l'immagine"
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
  // Vettore di 10 pixel tutti a +1
  std::vector<int> data = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  Hopfield::HopfieldPattern original(10, 1, data);

  // Applichiamo un taglio del 50% (5 pixel intatti, 5 pixel invertiti)
  Hopfield::HopfieldPattern corrupted = original.corruptSystematic(0.5f);

  // Verifichiamo i primi 5
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(corrupted[i] == 1);
  }

  // Verifichiamo gli ultimi 5, devono essere -1
  for (std::size_t i = 5; i < 10; ++i) {
    CHECK(corrupted[i] == -1);
  }
}

TEST_CASE("Random noise pattern corruption")
{
  std::vector<int> data(100, 1); // 100 pixel invece di 10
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

  // Con 100 pixel e 30% di rumore ci aspettiamo circa 30 pixel invertiti
  // Usiamo un intervallo di sicurezza (es. tra 10 e 50) per evitare qualsiasi
  // errore casuale
  CHECK(inverted_count >= 10);
  CHECK(inverted_count <= 50);
}

//-----------------------------
//--- TRAINING MODULE TESTS ---
//-----------------------------

TEST_CASE("'NetworkTrainer' state and weight matrix computation")
{
  SUBCASE("Initial state and getters")
  {
    Hopfield::NetworkTrainer trainer(9); // 9 neuroni
    CHECK(trainer.getPatternSize() == 9);
    CHECK(trainer.getPatternCount()
          == 0); // assicura che l'oggetto appena creato non abbia ancora nessun
                 // pattern di addestramento
    CHECK(trainer.empty() == true);
  }

  SUBCASE("Pattern validation")
  {
    Hopfield::NetworkTrainer trainer(3);

    // Valid pattern (N=3, values must be +1 or -1)
    Hopfield::HopfieldPattern p_valid(
        3, 1, {1, -1, 1}); // Height, weight e il valore dei tre pixel
    trainer.addPattern(p_valid);
    CHECK(trainer.getPatternCount() == 1);
    CHECK(trainer.empty() == false);

    // Wrong pattern size (N=4 )
    Hopfield::HopfieldPattern p_wrong_size(4, 1, {1, -1, 1, -1});
    CHECK_THROWS(trainer.addPattern(
        p_wrong_size)); // CAPIRE SE USARE QUESTO O CHECK THROWS WITH, CON ANCHE
                        // IL MESSAGGIO ANNESSO
    CHECK(trainer.getPatternCount() == 1); // Count should not increase

    // 3. Invalid pattern values
    Hopfield::HopfieldPattern p_invalid_val(3, 1, {1, 0, -1});
    CHECK_THROWS(trainer.addPattern(p_invalid_val));
    CHECK(trainer.getPatternCount() == 1);
    // Count should not increase
  }

  SUBCASE("Exception on training empty dataset")
  {
    Hopfield::NetworkTrainer trainer(4);

    // Chiamando train() with no patterns must throw std::invalid_argument
    REQUIRE_THROWS_AS(
        trainer.train(),
        std::invalid_argument); // usiamo questo e non check, quando se continua
                                // potrebbe essere rischioso
  }

  SUBCASE("Weight matrix calculation (Hebb's rule)")
  {
    // Create a trainer for pattern size N = 3
    Hopfield::NetworkTrainer trainer(3);

    // i due pattern
    Hopfield::HopfieldPattern p1(3, 1, {1, -1, 1});
    Hopfield::HopfieldPattern p2(3, 1, {1, 1, -1});

    trainer.addPattern(p1);
    trainer.addPattern(p2);

    auto W = trainer.train();

    // verifichiamo le dimensioni della matrice
    CHECK(W.size() == 3);
    CHECK(W[0].size() == 3); // verifichiamo la prim,a riga contenga 3 elementi

    // verifichiamo la diagonale contenga zeri
    CHECK(W[0][0] == 0.0);
    CHECK(W[1][1] == 0.0);
    CHECK(W[2][2] == 0.0);

    // verifichiamo la matrice sia simmetrica
    CHECK(W[0][1] == W[1][0]);
    CHECK(W[0][2] == W[2][0]);
    CHECK(W[1][2] == W[2][1]);

    // controlliamo i valori numerici calcolati a mano :
    // W[0][1] = ( (1)*(-1) + (1)*(1) ) / 3 = 0 / 3 = 0.0
    CHECK(W[0][1] == 0.0);

    // W[1][2] = ( (-1)*(1) + (1)*(-1) ) / 3 = -2 / 3 = -0.6666...
    CHECK(W[1][2] == doctest::Approx(-2.0 / 3.0));
  }
}
TEST_CASE("Weight matrix file persistence")
{
  SUBCASE("Saving and reading output file")
  {
    Hopfield::NetworkTrainer trainer(
        2); // Si crea una rete di dimensione $N = 2$, si inserisce un pattern
            // semplice e si calcola la matrice $W$

    Hopfield::HopfieldPattern p1(2, 1, {1, -1});
    trainer.addPattern(p1);

    auto W                              = trainer.train();
    std::filesystem::path test_filepath = "test_weights_output.txt";

    // 1. Verify saving returns true
    CHECK(trainer.saveWeightsToFile(test_filepath, W) == true);

    // 2. Verify file exists on disk
    CHECK(std::filesystem::exists(test_filepath) == true);

    // Verifica il file si apra se no blocca tutto, grazie a require, metodo
    // diverso da check
    std::ifstream file(test_filepath);
    REQUIRE(file.is_open());

    std::size_t read_N;
    file >> read_N;
    CHECK(read_N == 2); // la prima linea deve avere N=2

    // Read saved values in 2x2 matrix
    double w00, w01, w10, w11;
    file >> w00 >> w01 >> w10 >> w11;

    CHECK(w00 == 0.0);
    CHECK(w01 == W[0][1]);
    CHECK(w10 == W[1][0]);
    CHECK(w11 == 0.0);

    file.close();

    // elimina il file creato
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

    // Creazione rapida del file di test
    {
      std::ofstream stream(temp_file);
      stream << "2\n0.0 0.5\n0.5 0.0\n";
    }

    const auto loaded_weights = trainer.loadWeightsFromFile(temp_file);
    const std::vector<std::vector<double>> expected_weights = {{0.0, 0.5},
                                                               {0.5, 0.0}};

    // Confronto diretto tra vettori 2D (std::vector gestisce l'uguaglianza
    // nativamente)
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
    // Inizializzazione diretta del pattern con i valori {1, -1}
    Hopfield::HopfieldPattern sample_pattern(std::vector<int>{1, -1});
    trainer.addPattern(sample_pattern);

    const auto original_weights           = trainer.train();
    const std::filesystem::path temp_file = "temp_roundtrip_weights.txt";

    REQUIRE(trainer.saveWeightsToFile(temp_file, original_weights));
    const auto loaded_weights = trainer.loadWeightsFromFile(temp_file);

    // Verifico che la matrice ricaricata sia identica a quella generata
    CHECK(loaded_weights == original_weights);

    std::filesystem::remove(temp_file);
  }
}
//---------------------------
//--- RECALL MODULE TESTS ---
//---------------------------

TEST_CASE("calculateEnergy method")
{
  SUBCASE("Energy values: corrupted pattern vs reconstructed pattern")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1, 1, 1, 1, -1, -1}; // N=10
    Hopfield::HopfieldPattern original_pattern(data_);

    // inizializzazione e addestramento del trainer
    Hopfield::NetworkTrainer trainer(data_.size());
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    // corruzione del pattern
    Hopfield::HopfieldPattern corrupted_pattern_noise =
        original_pattern.corruptNoise(0.2f);
    Hopfield::HopfieldPattern corrupted_pattern_systematic =
        original_pattern.corruptSystematic(0.2f);

    // calcolo energia del pattern corrotto
    double energy_corrupted_noise =
        Hopfield::calculateEnergy(corrupted_pattern_noise, weights);
    double energy_corrupted_systematic =
        Hopfield::calculateEnergy(corrupted_pattern_systematic, weights);

    // ricostruzione tramite patternUpdate
    Hopfield::HopfieldPattern reconstructed_pattern_noise =
        corrupted_pattern_noise;
    Hopfield::patternUpdate(reconstructed_pattern_noise, weights);

    Hopfield::HopfieldPattern reconstructed_pattern_systematic =
        corrupted_pattern_systematic;
    Hopfield::patternUpdate(reconstructed_pattern_systematic, weights);

    // calcolo energia del pattern ricostruito
    double energy_reconstructed_noise =
        Hopfield::calculateEnergy(reconstructed_pattern_noise, weights);
    double energy_reconstructed_systematic =
        Hopfield::calculateEnergy(reconstructed_pattern_systematic, weights);

    // verifiche
    CHECK(energy_reconstructed_noise <= energy_corrupted_noise);
    CHECK(energy_reconstructed_systematic <= energy_corrupted_systematic);

    CHECK(reconstructed_pattern_noise == original_pattern);
    CHECK(reconstructed_pattern_systematic == original_pattern);
  }

  SUBCASE("Symmetry check")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1, 1, 1, 1, -1, -1}; // N=10
    Hopfield::HopfieldPattern original_pattern(data_);

    // Addestramento
    Hopfield::NetworkTrainer trainer(data_.size());
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    // Creazione dell'Anti-Pattern
    Hopfield::HopfieldPattern inverted_pattern = original_pattern;
    for (std::size_t i = 0; i < inverted_pattern.getSize(); ++i) {
      inverted_pattern[i] *= -1;
    }

    // Calcolo delle energie
    double e_original = Hopfield::calculateEnergy(original_pattern, weights);
    double e_inverted = Hopfield::calculateEnergy(inverted_pattern, weights);

    // Verifiche
    CHECK(e_original == e_inverted);
  }

  SUBCASE("Invalid input check")
  {
    std::vector<int> data_ = {1, -1, 1, -1, 1}; // N=5
    Hopfield::HopfieldPattern pattern(data_);

    // Matrice dei pesi con dimensione errata (es. 3x3 invece di 5x5)
    std::vector<std::vector<double>> wrong_size_weights(3,
                                                        std::vector<double>(3));

    // Matrice dei pesi vuota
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
        2, std::vector<double>(2, 0.0)); // 2x2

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
    // Matrice di pesi per un pattern semplice [1, -1]
    std::vector<std::vector<double>> weights = {{0.0, -1.0}, {-1.0, 0.0}};
    Hopfield::HopfieldPattern stable_pattern(std::vector<int>{1, -1});
    Hopfield::HopfieldPattern original_copy = stable_pattern;

    Hopfield::patternUpdate(stable_pattern, weights);

    CHECK(stable_pattern == original_copy);
  }

  SUBCASE("Corrupted pattern reconstructs correctly")
  {
    // Pattern originale memorizzato su N = 4
    Hopfield::HopfieldPattern original_pattern(std::vector<int>{1, 1, 1, 1});
    Hopfield::NetworkTrainer trainer(4);
    trainer.addPattern(original_pattern);
    std::vector<std::vector<double>> weights = trainer.train();

    // Pattern corrotto con 1 solo bit errato (maggioranza 3 su 4 intatta)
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
