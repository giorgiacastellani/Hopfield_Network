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
    // forma le sottocartelle (capire se necessario per vedere se le crea
  // autonomamente o no)

  std::filesystem::create_directories("data/text");
  std::filesystem::create_directories("data/images/raw");
  std::filesystem::create_directories("data/images/processed");
  std::filesystem::create_directories("data/images/corrupted");
  std::filesystem::create_directories("data/images/reconstructed");

  // Configurazione Parametri
  unsigned int target_width  = 75;
  unsigned int target_height = 75;
  std::size_t N             = target_width * target_height; // numero di neuroni
  std::size_t P             = 5; // numero di immagini da caricare

  float noise_rate = 0.30f;
  float cut_ratio  = 0.30f;

  Hopfield::NetworkTrainer trainer(N);
  std::vector<Hopfield::HopfieldPattern> original_patterns;

  //--------------------------------
  //--- PRIMA FASE: ACQUISIZIONE ---
  //--------------------------------
  std::cout << "\n === PATTERN ACQUISITION === \n";

  for (std::size_t i = 0; i < P; ++i) {
    sf::Image original_image;
    std::string input_filename =
        "data/images/raw/img" + std::to_string(i) + ".png";

    if (!original_image.loadFromFile(input_filename)) {
      std::cerr << "Error: unable to load the image! \n";
      return EXIT_FAILURE;
    }

    // interpolazione e bilinearizzazione
    Hopfield::HopfieldPattern ready_pattern =
    Hopfield::HopfieldPattern::interpolate(original_image, target_width,
                                           target_height);

    std::cout << "Pattern " << i << " acquired successfully("
              << ready_pattern.getSize() << " neurons)\n";

    // Salvataggio dell'immagine processata
    std::string output_filename =
        "data/images/processed/ready_img" + std::to_string(i) + ".png";
    if (ready_pattern.saveToFile(output_filename)) {
      std::cout << "Saved to:" << output_filename << " \n";
    }

    trainer.addPattern(ready_pattern);
    original_patterns.push_back(ready_pattern);
  }

  //--------------------------------------------------------------------
  //--- SECONDA FASE: ADDESTRAMENTO E CALCOLO DELLA MATRICE DEI PESI ---
  //--------------------------------------------------------------------
  std::cout << "\n=== HOPFIELD NETWORK TRAINING === \n";

  // Percorso del file dove salvare/leggere la matrice dei pesi
  std::string weights_filepath = "data/text/weights.txt";

  // Matrice 2D dei pesi della rete
  std::vector<std::vector<double>> weights;
  // Controlla se il file dei pesi esiste già su disco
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

  //----------------------------------------------------
  //--- CHOICE THROUGH INPUT OF THE IMAGE TO PROCESS ---
  //----------------------------------------------------
  int num_images = static_cast<int>(original_patterns.size());

  std::cout << "\n=== IMAGE SELECTION FOR RECALL ===\n";
  std::cout << "Enter image index (0 to " << (num_images - 1)
            << ") or -1 for ALL: ";

  // Utilizzo della funzione helper per la validazione dell'input
  int choice = Hopfield::getValidInput(-1, num_images - 1);
  // imposta gli indici di inizio e fine per i cicili di corruzione
  std::size_t start_idx = (choice == -1) ? 0 : static_cast<std::size_t>(choice);
  std::size_t end_idx   = (choice == -1) ? original_patterns.size()
                                         : static_cast<std::size_t>(choice + 1);

  //-------------------------------------------------------------------------
  //--- THIRD PHASE: CORRUPTED INPUT GENERATION ---
  //-------------------------------------------------------------------------
  std::cout << "\n=== CORRUPTED INPUT GENERATION ===\n";

  std::cout << "Select corruption method:\n";
  std::cout << " 1. Random Noise\n";
  std::cout << " 2. Systematic Cut\n";
  std::cout << "Choice (1 or 2): ";
  //  Utilizzo della funzione helper per la validazione dell'input
  int corruption_method = Hopfield::getValidInput(1, 2);

  // Vector to store all selected corrupted patterns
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
  //-------------------------------------------------------------------------
  //--- FOURTH PHASE: PATTERN RECONSTRUCTION AND DISPLAY ---
  //-------------------------------------------------------------------------
  std::cout << "\n=== PATTERN RECONSTRUCTION ===\n";

  for (std::size_t i = start_idx; i < end_idx; ++i) {
    // Percorsi dei file usati sia per la lettura/scrittura che per il display
    std::string clean_file =
        "data/images/processed/ready_img" + std::to_string(i) + ".png";
    std::string corrupted_file = "data/images/corrupted/corrupted_" + prefix
                               + std::to_string(i) + ".png";
    std::string recall_file    = "data/images/reconstructed/reconstructed_"
                               + prefix + std::to_string(i) + ".png";

    // Recupero del pattern corrotto
    Hopfield::HopfieldPattern pattern = corrupted_patterns[i];

    // ESECUZIONE DELLA RICOSTRUZIONE TRAMITE RETE DI HOPFIELD
    patternUpdate(pattern, weights);

    // Salvataggio dell'immagine ricostruita
    pattern.saveToFile(recall_file);

    std::cout << "Pattern " << i
              << " reconstructed successfully -> Saved to: " << recall_file
              << "\n";

    // Mostra le tre immagini affiancate (Pulita | Corrotta | Ricostruita)
    Hopfield::showResults(clean_file, corrupted_file, recall_file);
  }

  std::cout << "\n=== EXECUTION COMPLETED SUCCESSFULLY ===\n";

  return 0;
}
catch (const std::exception& e) {      // <-- aggiungi da qui
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  } catch (...) {
    std::cerr << "Unknown exception\n";
    return EXIT_FAILURE;
  }                                        // <-- fino a qui
}
