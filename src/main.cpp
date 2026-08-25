#include "../include/acquisition.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <cstdlib> //librerie per la causalità
#include <ctime> //Contiene la funzione std::time(), che serve a leggere l'ora corrente del sistema
#include <iostream>
#include <string>
#include <vector>

int main()
{
  // inizializzazione del seme casuale
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  // Configurazione Parametri
  unsigned int targetWidth  = 100;
  unsigned int targetHeight = 100;
  std::size_t N             = targetWidth * targetHeight; // numero di neuroni
  std::size_t P             = 3; // numero di immagini da caricare

  float noise_rate = 0.00f;
  float cut_ratio  = 0.30f;

  Hopfield::NetworkTrainer trainer(N);
  std::vector<Hopfield::HopfieldPattern> original_patterns;

  //--------------------------------
  //--- PRIMA FASE: ACQUISIZIONE ---
  //--------------------------------
  std::cout << "\n === ACQUISIZIONE DEI PATTERN === \n";

  for (std::size_t i = 0; i < P; ++i) {
    sf::Image original_image;
    std::string input_filename =
        "data/images/raw/img" + std::to_string(i) + ".png";

    if (!original_image.loadFromFile(input_filename)) {
      std::cerr << "Errore: impossibile caricare l'immagine! \n";
      return 1;
    }

    // interpolazione e bilinearizzazione
    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern ready_pattern =
        pattern.interpolate(original_image, targetWidth, targetHeight);

    std::cout << "Pattern " << i << " acquisito con successo ("
              << ready_pattern.getSize() << " neuroni)\n";

    // Salvataggio dell'immagine processata
    std::string output_filename =
        "data/images/processed/ready_img" + std::to_string(i) + ".png";
    if (ready_pattern.saveToFile(output_filename)) {
      std::cout << "Salvato in:" << output_filename << " \n";
    }

    trainer.addPattern(ready_pattern);
    original_patterns.push_back(ready_pattern);
  }

  //--------------------------------------------------------------------
  //--- SECONDA FASE: ADDESTRAMENTO E CALCOLO DELLA MATRICE DEI PESI ---
  //--------------------------------------------------------------------
  std::cout << "\n=== ADDESTRAMENTO RETE DI HOPFIELD === \n";

  std::vector<std::vector<double>> weights = trainer.train();
  std::string weights_filepath             = "data/text/weights.txt";

  if (trainer.saveWeightsToFile("weights.txt", weights)) {
    std::cout << "Matrice dei pesi salvata con successo in '"
              << weights_filepath << "'\n";
  } else {
    std::cerr << "Errore nel salvataggio della matrice dei pesi!\n";
    return 1;
  }

  //-------------------------------------------------------------------------
  //--- TERZA FASE: CREAZIONE DEI PATTERN CORROTTI (ENTRAMBE LE FUNZIONI) ---
  //-------------------------------------------------------------------------

  // caso due funzioni separate
  std::cout << "\n=== GENERAZIONE INPUT CORROTTI ===\n";

  // Vettori per conservare in memoria tutti e 5 i pattern corrotti
  std::vector<Hopfield::HopfieldPattern> noise_patterns;
  std::vector<Hopfield::HopfieldPattern> cut_patterns;

  for (std::size_t i = 0; i < original_patterns.size(); ++i) {
    const Hopfield::HopfieldPattern& pattern_pulito = original_patterns[i];

    // 1. Rumore casuale
    Hopfield::HopfieldPattern input_rumore =
        pattern_pulito.corruptNoise(noise_rate);

    std::string noise_file =
        "data/images/corrupted/corrupted_noise_" + std::to_string(i) + ".png";
    input_rumore.saveToFile(noise_file);
    noise_patterns.push_back(input_rumore);

    // 2. Taglio sistematico
    Hopfield::HopfieldPattern input_taglio =
        pattern_pulito.corruptSystematic(cut_ratio);

    std::string cut_file =
        "data/images/corrupted/corrupted_cut_" + std::to_string(i) + ".png";
    input_taglio.saveToFile(cut_file);
    cut_patterns.push_back(input_taglio);

    std::cout << "Pattern " << i
              << " corrotto con successo -> Generati: " << noise_file << " e "
              << cut_file << "\n";
  }
  // FASE C: CORRUZIONE SEQUENZIALE (A CATENA)
  // caso due funzioni insieme
  // std::cout << "\n=== GENERAZIONE INPUT CORROTTO IN CATENA ===\n";

  // if (!original_patterns.empty()) {
  //   const Hopfield::HopfieldPattern& pattern_pulito = original_patterns[0];

  //  // PASSAGGIO 1: Partiamo dall'immagine PULITA e aggiungiamo il 10% di
  //  rumore float noise_rate = 0.10f; Hopfield::HopfieldPattern
  //  pattern_con_rumore =
  //      pattern_pulito.corruptNoise(noise_rate);

  //  pattern_con_rumore.saveToFile("step1_solo_rumore.png");
  //  std::cout << "[1] Applicato 10% di rumore -> salvato in "
  //               "'step1_solo_rumore.png'\n";

  //  // PASSAGGIO 2: Partiamo dall'immagine GIA' RUMOROSA e le applichiamo il
  //  30%
  //  // di taglio
  //  float cut_ratio = 0.30f;
  //  Hopfield::HopfieldPattern pattern_doppio_danno =
  //      pattern_con_rumore.corruptSystematic(cut_ratio);

  //  pattern_doppio_danno.saveToFile("step2_rumore_e_taglio.png");
  //  std::cout << "[2] Applicato 30% di taglio sopra l'immagine rumorosa -> "
  //               "salvato in 'step2_rumore_e_taglio.png'\n";
  //}

  //----------------------------------------------
  //--- QUARTA FASE: RICOSTRUZIONE DEI PATTERN ---
  //----------------------------------------------
  std::cout << "\n=== RICOSTRUZIONE DEI PATTERN ===\n";

  // 1. Ricostruzione da rumore
  if (noise_rate == 0.0f) {
    std::cout << "I pattern sono stati corrotti mediante un'inversione "
                 "sistematica circoscritta a parte dell'immagine\n";
  } else {
    for (std::size_t i = 0; i < noise_patterns.size(); ++i) {
      Hopfield::HopfieldPattern pattern = noise_patterns[i];
      patternUpdate(pattern, weights);

      std::string recall_from_noise_file =
          "data/images/reconstructed/reconstructed_noise_" + std::to_string(i)
          + ".png";
      pattern.saveToFile(recall_from_noise_file);
    }
  }

  // 2. Ricostruzione da taglio
  if (cut_ratio == 0.0f) {
    std::cout << "I pattern sono stati corrotti mediante rumore casuale\n";
  } else {
    for (std::size_t i = 0; i < cut_patterns.size(); ++i) {
      Hopfield::HopfieldPattern pattern = cut_patterns[i];
      patternUpdate(pattern, weights);

      std::string recall_from_cut_file =
          "data/images/reconstructed/reconstructed_cut_" + std::to_string(i)
          + ".png";
      pattern.saveToFile(recall_from_cut_file);
    }
  }

  std::cout << "\n=== ESECUZIONE COMPLETATA CON SUCCESSO ===\n";
  return 0;
}