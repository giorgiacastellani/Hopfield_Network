#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "acquisition.hpp"
#include "doctest.h"
#include "training.hpp"

// https://github.com/doctest/doctest

// DOBBIAMO UNIFORMARE LA LINGUA

using namespace Hopfield;

// -------------------------------------------------------------
// 1. TEST HOPFIELD PATTERN - COSTRUTTORI E METODI SEMPLICI
// -------------------------------------------------------------
TEST_CASE("HopfieldPattern - Costruttori e Getter/Utili")
{
  SUBCASE("Default Constructor")
  {
    HopfieldPattern pattern;
    CHECK(pattern.getWidth() == 0);
    CHECK(pattern.getHeight() == 0);
    CHECK(pattern.getSize() == 0);
  }

  SUBCASE("Costruttore")
  {
    unsigned int w = 3;
    unsigned int h = 2;
    HopfieldPattern pattern(w, h);

    CHECK(pattern.getWidth() == w);
    CHECK(pattern.getHeight() == h);
    CHECK(pattern.getSize() == 6);

    // verifichiamo anche che tutti i neuroni siano inizializzati a -1
    bool tutti_inattivi = true;
    for (std::size_t i = 0; i < pattern.getSize(); ++i) {
      if (pattern[i] != -1) {
        tutti_inattivi = false;
        break;
      }
    }
    CHECK(tutti_inattivi == true);
  }
  SUBCASE("Operatore d'accesso [] in Lettura e Scrittura")
  {
    HopfieldPattern pattern(2, 2); // 4 neuroni

    // Modifica tramite operator[] non-const
    pattern[0] = 1;
    pattern[3] = 1;

    // Lettura tramite operator[]
    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
    CHECK(pattern[2] == -1);
    CHECK(pattern[3] == 1);
  }
}

// -------------------------------------------------------------
// 2. TEST METODO BINARIZE
// -------------------------------------------------------------
TEST_CASE("HopfieldPattern - Binarizzazione Immagine")
{
  SUBCASE("Caso standard con pixel bianco e nero")
  {
    sf::Image img;
    img.create(2, 1);
    img.setPixel(0, 0, sf::Color::White); // g = 255 -> +1
    img.setPixel(1, 0, sf::Color::Black); // g = 0   -> -1

    HopfieldPattern pattern;
    pattern.binarize(img, 127.0f);

    CHECK(pattern.getWidth() == 2);
    CHECK(pattern.getHeight() == 1);
    CHECK(pattern.getSize()
          == static_cast<std::size_t>(img.getSize().x)
                 * static_cast<std::size_t>(img.getSize().y));
    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
  }

  SUBCASE("Valore limite")
  {
    sf::Image img;
    img.create(2, 1);

    img.setPixel(0, 0, sf::Color(127, 127, 127));
    img.setPixel(1, 0, sf::Color(126, 126, 126));

    HopfieldPattern pattern;
    pattern.binarize(img, 127.0f);

    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
  }

  SUBCASE("Soglia Custom")
  {
    sf::Image img;
    img.create(1, 1);

    img.setPixel(0, 0, sf::Color(180, 180, 180));

    HopfieldPattern pattern;

    // Con soglia 127.0f -> deve essere +1
    pattern.binarize(img, 127.0f);
    CHECK(pattern[0] == 1);

    // Con soglia più severa 200.0f -> lo stesso pixel deve diventare -1
    pattern.binarize(img, 200.0f);
    CHECK(pattern[0] == -1);
  }

  SUBCASE("Correttezza Indici")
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

    HopfieldPattern pattern;
    pattern.binarize(img, 127.0f);

    CHECK(pattern[0] == 1);
    CHECK(pattern[1] == -1);
    CHECK(pattern[2] == -1);
    CHECK(pattern[3] == 1);
  }
}

// -------------------------------------------------------------
// 3. TEST METODO INTERPOLATE (RIDIMENSIONAMENTO BILINEARE)
// ------------------------------------------------------------

TEST_CASE("HopfieldPattern - Bilinear Interpolation")
{
  SUBCASE("Edge case: Empty source image")
  {
    HopfieldPattern pattern;

    // Se l'immagine sorgente è vuota (0x0), anche richiedendo un target 20x20
    // la funzione deve fallire in sicurezza e restituire un pattern vuoto (0x0)
    sf::Image emptyImage;
    HopfieldPattern emptyImagePattern = pattern.interpolate(emptyImage, 20, 20);

    CHECK(emptyImagePattern.getWidth() == 0);
    CHECK(emptyImagePattern.getHeight() == 0);
    CHECK(emptyImagePattern.getSize() == 0);
  }

  SUBCASE("Edge case: Zero target dimensions")
  {
    HopfieldPattern pattern;

    sf::Image validImage;
    validImage.create(50, 50, sf::Color::White);

    // 1. Larghezza target pari a 0 -> Ritorna pattern vuoto (0x0)
    HopfieldPattern zeroWidthPattern = pattern.interpolate(validImage, 0, 20);
    CHECK(zeroWidthPattern.getWidth() == 0);
    CHECK(zeroWidthPattern.getHeight() == 0);
    CHECK(zeroWidthPattern.getSize() == 0);

    // 2. Altezza target pari a 0 -> Ritorna pattern vuoto (0x0)
    HopfieldPattern zeroHeightPattern = pattern.interpolate(validImage, 20, 0);
    CHECK(zeroHeightPattern.getWidth() == 0);
    CHECK(zeroHeightPattern.getHeight() == 0);
    CHECK(zeroHeightPattern.getSize() == 0);
  }
  SUBCASE("Dimensions and neuron count")
  {
    sf::Image sourceImage;
    sourceImage.create(137, 89, sf::Color::Red);

    HopfieldPattern pattern;
    HopfieldPattern resizedPattern = pattern.interpolate(sourceImage, 20, 20);

    CHECK(resizedPattern.getWidth() == 20);
    CHECK(resizedPattern.getHeight() == 20);
    CHECK(resizedPattern.getSize() == 400);
  }
  SUBCASE("Solid colors (All White and All Black)")
  {
    sf::Image whiteImage, blackImage;
    whiteImage.create(100, 100, sf::Color::White);
    blackImage.create(100, 100, sf::Color::Black);

    HopfieldPattern pattern;
    HopfieldPattern whitePattern = pattern.interpolate(whiteImage, 10, 10);
    HopfieldPattern blackPattern = pattern.interpolate(blackImage, 10, 10);

    // 1. Immagine tutta bianca -> Ogni singolo neurone deve essere +1
    for (std::size_t i = 0; i < whitePattern.getSize(); ++i) {
      CHECK(whitePattern[i] == 1);
    }

    // 2. Immagine tutta nera -> Ogni singolo neurone deve essere -1
    for (std::size_t i = 0; i < blackPattern.getSize(); ++i) {
      CHECK(blackPattern[i] == -1);
    }
  }
  SUBCASE("Binarization Threshold (Split Image)")
  {
    // 1. Creiamo un'immagine 100x100: Metà superiore BIANCA, metà inferiore
    // NERA
    sf::Image splitImage;
    splitImage.create(100, 100, sf::Color::Black);
    for (unsigned int x = 0; x < 100; ++x) {
      for (unsigned int y = 0; y < 50; ++y) {
        splitImage.setPixel(x, y, sf::Color::White);
      }
    }

    HopfieldPattern pattern;
    HopfieldPattern scaledPattern = pattern.interpolate(splitImage, 10, 10);

    // 2. Controllo metà superiore (primi 50 neuroni -> indici da 0 a 49):
    // devono essere +1
    for (std::size_t i = 0; i < 50; ++i) {
      CHECK(scaledPattern[i] == 1);
    }

    // 3. Controllo metà inferiore (ultimi 50 neuroni -> indici da 50 a 99):
    // devono essere -1
    for (std::size_t i = 50; i < 100; ++i) {
      CHECK(scaledPattern[i] == -1);
    }
  }
  SUBCASE("Non-Square Resizing and Dimension Getters")
  {
    // 1. Immagine rettangolare sorgente (200x100 pixel)
    sf::Image srcImage;
    srcImage.create(200, 100, sf::Color::White);

    HopfieldPattern pattern;
    // Ridimensioniamo a una griglia rettangolare di 20x5 neuroni
    HopfieldPattern resized = pattern.interpolate(srcImage, 20, 5);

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

// -------------------------------------------------------------
// 4. TEST METODO SAVETOFILE
// -------------------------------------------------------------
TEST_CASE("Hopfieldpattern - Salvataggio immagini")
{
  SUBCASE("Test Immagine Vuota")
  {
    HopfieldPattern pattern1(0, 5, {}); // data_ è vuoto necessariamente
    HopfieldPattern pattern2(5, 0, {}); // data_ è vuoto necessariamente
    HopfieldPattern
        pattern3; // width_ = 0, height_ = 0, data_ è vuoto (default)

    CHECK(pattern1.saveToFile("out1.png") == false);
    CHECK(pattern2.saveToFile("out2.png") == false);
    CHECK(pattern3.saveToFile("out3.png") == false);
  }

  SUBCASE("Test Dimensioni Immagine Salvata")
  {
    // creo un oggetto HopfieldPattern con i parametri che voglio io;
    HopfieldPattern pattern(2, 1, {1, 1});

    // salvo l'oggetto su un percorso e controllo che il salvataggio sia
    // avvenuto correttamente, non dovrebbe essere fermato da nessuno dei 3
    // check
    CHECK(pattern.saveToFile("out.png") == true);

    // credo un oggetto immagine e usando il metodo SFML lo carico
    sf::Image savedImage;
    REQUIRE(savedImage.loadFromFile("out.png"));
    // check vero e proprio: l'oggetto salvato è stato salvato con le stesse
    // dimensioni di pattern?
    CHECK(savedImage.getSize().x == 2);
    CHECK(savedImage.getSize().y == 1);

    std::filesystem::remove("out.png");
  }

  SUBCASE("Gestione di data_ con un elemento diverso da +1 e -1")
  {
    HopfieldPattern pattern(2, 2, {1, 1, -1, 3});

    CHECK(pattern.saveToFile("out.png") == false); // per via della presenza di
                                                   // 3
  }

  SUBCASE("Test Correttezza Mappatura Colori Pixel")
  {
    // Pattern 2x1: primo valore 1 (Bianco), secondo valore -1 (Nero)
    HopfieldPattern pattern(2, 1, {1, -1});

    REQUIRE(pattern.saveToFile("test_colors.png"));

    sf::Image savedImage;
    REQUIRE(savedImage.loadFromFile("test_colors.png"));

    // Verifica la corrispondenza dei colori sui singoli pixel
    CHECK(savedImage.getPixel(0, 0) == sf::Color::White);
    CHECK(savedImage.getPixel(1, 0) == sf::Color::Black);

    std::filesystem::remove("test_colors.png");
  }
}

//------------------------------------------
// 5. TEST NETWORKTRAINER E REGOLE DI HEBB
//------------------------------------------

// IO SOPRA HO FATTO UN TEST CASE PER OGNI METODO
// QUANDO CI RIGUARDIAMO DOBBIAMO UNIFORMARCI
// IO DEVO RIGUARDARE ANCHE I NOMI CHE HO SCELTO

TEST_CASE(
    "NetworkTrainer - Training and Weight Management") // verifica delle
                                                       // condzioni iniziali
{
  SUBCASE("Initial State and Getters")
  {
    NetworkTrainer trainer(9); // 9 neuroni
    CHECK(trainer.getPatternSize() == 9);
    CHECK(trainer.getPatternCount()
          == 0); // assicura che l'oggetto appena creato non abbia ancora nessun
                 // pattern di addestramento
    CHECK(trainer.empty() == true);
  }
  SUBCASE("Validation of Added Patterns")
  {
    NetworkTrainer trainer(3);

    // Valid pattern (N=3, values must be +1 or -1)
    HopfieldPattern p_valid(
        3, 1, {1, -1, 1}); // Height, weight e il valore dei tre pixel
    trainer.addPattern(p_valid);
    CHECK(trainer.getPatternCount() == 1);
    CHECK(trainer.empty() == false);

    // Wrong pattern size (N=4 )
    HopfieldPattern p_wrong_size(4, 1, {1, -1, 1, -1});
    CHECK_THROWS(trainer.addPattern(
        p_wrong_size)); // CAPIRE SE USARE QUESTO O CHECK THROWS WITH, CON ANCHE
                        // IL MESSAGGIO ANNESSO
    CHECK(trainer.getPatternCount() == 1); // Count should not increase

    // 3. Invalid pattern values
    HopfieldPattern p_invalid_val(3, 1, {1, 0, -1});
CHECK_THROWS(trainer.addPattern(p_invalid_val));
CHECK(trainer.getPatternCount() == 1);
    // Count should not increase
  }
  SUBCASE("Exception on Training Empty Dataset")
  {
    NetworkTrainer trainer(4);

    // Chiamando train() with no patterns must throw std::invalid_argument
    REQUIRE_THROWS_AS(
        trainer.train(),
        std::invalid_argument); // usiamo questo e non check, quando se continua
                                // potrebbe essere rischioso
  }
  SUBCASE("Weight Matrix Calculation (Hebb's Rule)")
  {
    // Create a trainer for pattern size N = 3
    NetworkTrainer trainer(3);

    // i due pattern
    HopfieldPattern p1(3, 1, {1, -1, 1});
    HopfieldPattern p2(3, 1, {1, 1, -1});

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
    CHECK(W[1][2]
          == doctest::Approx(-0.666666).epsilon(
              0.001)); // chiesto a gemini la sintassi, verifica che il avlore
                       // sia quello con una tolleranza di epsilon
  }
}
TEST_CASE("NetworkTrainer - Weight File Persistence")
{
  SUBCASE("Saving and Reading Output File")
  {
    NetworkTrainer trainer(
        2); // Si crea una rete di dimensione $N = 2$, si inserisce un pattern
            // semplice e si calcola la matrice $W$
    NetworkTrainer trainer1(2);
    NetworkTrainer trainer2(2);
    HopfieldPattern p1(2, 1, {1, -1});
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
// MI MANCANO ANCORA DUE TEST, LI FINISCO DOPO

TEST_CASE("Metodo printWeights")
{
  SUBCASE("Test Matrice Vuota")
  {
    Hopfield::NetworkTrainer trainer(4);

    std::vector<std::vector<double>> empty_matrix; // default constructor

    trainer.printWeights(empty_matrix);

    CHECK(empty_matrix.empty() == true);
  }

  SUBCASE("Test Matrice Malformata")
  {
    // Creo una matrice 1 x 3 anziché quella 4 x 4 che il metodo richiederebbe
    Hopfield::NetworkTrainer trainer(4);
    std::vector<std::vector<double>> malformed_matrix = {{1.0, 2.0, 3.0}};

    trainer.printWeights(malformed_matrix);
    CHECK(malformed_matrix.size() != trainer.getPatternSize());
  }

  SUBCASE("Test Matrice Valida")
  {
    Hopfield::NetworkTrainer trainer(4);
    Hopfield::HopfieldPattern p1(2, 2, {1, -1, 1, -1});
    trainer.addPattern(p1);

    std::vector<std::vector<double>> W = trainer.train();
    trainer.printWeights(W);

    CHECK(W.size() == 4);
  }
}
// test distorsione pattern
TEST_CASE("Test Corruzione Pattern - Casi Limite (Edge Cases)")
{
  // Pattern di prova: 4 pixel (2x2) tutti a +1
  std::vector<int> data = {1, 1, 1, 1};
  Hopfield::HopfieldPattern original(2, 2, data);

  // Rumore nullo o negativo (0%) non modifica l'immagine"
  SUBCASE("Zero or negative noise rate does not modify pattern")
  {
    Hopfield::HopfieldPattern corrupted = original.corruptNoise(0.0f);
    CHECK(corrupted.getSize() == 4);
    for (std::size_t i = 0; i < corrupted.getSize(); ++i) {
      CHECK(corrupted[i] == original[i]);
    }
  }

  // Taglio nullo o negativo (0%) non modifica l'immagine"
  SUBCASE("Zero or negative cut ratio does not modify pattern")
  {
    Hopfield::HopfieldPattern corrupted = original.corruptSystematic(0.0f);
    CHECK(corrupted.getSize() == 4);
    for (std::size_t i = 0; i < corrupted.getSize(); ++i) {
      CHECK(corrupted[i] == original[i]);
    }
  }

  // Gestione pattern vuoto"
  SUBCASE("Empty pattern handling")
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
TEST_CASE("Test corruptSystematic - Taglio Deterministico")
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
//TEST_CASE("Test corruptNoise - Random Noise")
//{
//  std::vector<int> data = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
//  Hopfield::HopfieldPattern original(10, 1, data);
//
//  // Applichiamo il 30% di rumore
//  auto corrupted = original.corruptNoise(0.3f);
//
//  // Le dimensioni devono essere preservate
//  CHECK(corrupted.getWidth() == original.getWidth());
//  CHECK(corrupted.getHeight() == original.getHeight());
//  CHECK(corrupted.getSize() == original.getSize());
//
//  // Contiamo quanti pixel sono stati effettivamente invertiti
//  int inverted_count = 0; // inizializiamo un contatore a 0 e aumenta di 1
//                          // ogni volta che c'è un pixel invertito
//  for (std::size_t i = 0; i < original.getSize(); ++i) {
//    if (corrupted[i] != original[i]) {
//      inverted_count++;
//    }
//  }
//
//  // Il numero di pixel invertiti deve essere maggiore di 0 e al massimo 3
//  CHECK(inverted_count > 0);
//  CHECK(inverted_count <= 3);
//}
TEST_CASE("Test corruptNoise - Random Noise")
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
  // Usiamo un intervallo di sicurezza (es. tra 10 e 50) per evitare qualsiasi errore casuale
  CHECK(inverted_count >= 10);
  CHECK(inverted_count <= 50);
}