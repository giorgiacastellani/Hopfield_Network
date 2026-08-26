#include "../include/acquisition.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <SFML/Graphics.hpp>
#include <cstdlib> //librerie per la casualità
#include <ctime> //Contiene la funzione std::time(), che serve a leggere l'ora corrente del sistema
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

void showResults(const std::string& path_clean,
                 const std::string& path_corrotto,
                 const std::string& path_ricostruito)
{
    sf::Texture tex_clean, tex1, tex2;

    // Caricamento delle 3 texture da file
    if (!tex_clean.loadFromFile(path_clean) ||
        !tex1.loadFromFile(path_corrotto) ||
        !tex2.loadFromFile(path_ricostruito)) {
        std::cerr << "Error loading images for display!\n";
        return;
    }

    // Finestra allargata a 1200x400 (3 immagini da 400px affiancate)
    sf::RenderWindow window(sf::VideoMode(1200, 400),
                            "Hopfield Network - Clean vs Corrupted vs Reconstructed");

    sf::Sprite sprite_clean(tex_clean);
    sf::Sprite sprite1(tex1);
    sf::Sprite sprite2(tex2);

    // Zoom 4x per tutte le immagini
    sprite_clean.setScale(4.0f, 4.0f);
    sprite1.setScale(4.0f, 4.0f);
    sprite2.setScale(4.0f, 4.0f);

    // Posizionamento orizzontale: 0px (Sinistra), 400px (Centro), 800px (Destra)
    sprite_clean.setPosition(0.0f, 0.0f);
    sprite1.setPosition(400.0f, 0.0f);
    sprite2.setPosition(800.0f, 0.0f);

    // Loop principale di rendering
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed ||
                (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)) {
                window.close();
            }
        }

        window.clear();
        window.draw(sprite_clean);
        window.draw(sprite1);
        window.draw(sprite2);
        window.display();
    }
}

int main()
{
  // inizializzazione del seme casuale
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  // Configurazione Parametri
  unsigned int targetWidth  = 100;
  unsigned int targetHeight = 100;
  std::size_t N             = targetWidth * targetHeight; // numero di neuroni
  std::size_t P             = 3; // numero di immagini da caricare

  float noise_rate = 0.50f;
  float cut_ratio = 0.30f;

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
      std::cerr << "Errore: impossibile caricare l'immagine! \n";
      return 1;
    }

    // interpolazione e bilinearizzazione
    Hopfield::HopfieldPattern pattern;
    Hopfield::HopfieldPattern ready_pattern =
        pattern.interpolate(original_image, targetWidth, targetHeight);

    std::cout << "Pattern " << i << " acquired successfully("
              << ready_pattern.getSize() << " neuroni)\n";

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
  std::string weights_filepath = "data/weights.txt";

  // Matrice 2D dei pesi della rete
  std::vector<std::vector<double>> weights;

  // FLAG DI CONTROLLO:
  // 'true' per ricalcolare la matrice tramite Hebb.
  // 'false' per saltare l'addestramento e caricare direttamente i pesi da file.
  bool recalculate_weights = true;

  // Controlla se il file "weights.txt" esiste già sul disco
  bool file_exists = std::filesystem::exists(weights_filepath);

  // Se richiesto esplicitamente OPPURE se il file non esiste ancora su disco...
  if ( !file_exists) {
    std::cout << "Calculating new weight matrix (Hebb's Rule)...\n";

    // Calcola la matrice analizzando i pattern
    weights = trainer.train();

    // Salva la matrice appena calcolata su file
    if (trainer.saveWeightsToFile(weights_filepath, weights)) {
      std::cout << "Weight matrix successfully saved to '" << weights_filepath
                << "'\n";
    } else {
      std::cerr << "Error saving weight matrix!\n";
      return 1;
    }
  } else {
    // Se il file esiste e recalculate_weights è false, carica i pesi da file
    std::cout << "Loading weight matrix from existing file ('"
              << weights_filepath << "')...\n";
    weights = trainer.loadWeightsFromFile(weights_filepath);
  }
   


  
  //--------------------------------------------------------------------
  //--- SELEZIONE DELL'IMMAGINE DA PROCESSARE VIA TERMINALE ---
  //--------------------------------------------------------------------
  int num_images = static_cast<int>(original_patterns.size());
  int choice     = -1;
  bool valid_input =
      false; // Flag (semaforo): indica se l'input inserito è corretto

  // Ciclo classico: continua finché valid_input è false (!valid_input)
  while (!valid_input) {
    std::cout << "\n=== IMAGE SELECTION FOR RECALL ===\n";
    std::cout << "Enter image index (0 to " << (num_images - 1)
              << ") or -1 for ALL: ";
    std::cin >> choice;

    // Se l'input è errato (lettera OPPURE numero fuori dai limiti 0..N-1 e
    // diverso da -1)
    if (std::cin.fail() || choice < -1 || choice >= num_images) {
      std::cout << "Invalid input! Must be a number between -1 and "
                << (num_images - 1) << ".\n";

      // Sblocca std::cin ed elimina il carattere errato dalla memoria del
      // terminale
      std::cin.clear();
      std::cin.ignore(10000, '\n');
    } else {
      // Input valido: cambiamo il semaforo a true per far terminare
      // naturalmente il ciclo
      valid_input = true;
    }
  }

  // Imposta gli indici di inizio e fine per i cicli di corruzione e
  // ricostruzione
  std::size_t start_idx = (choice == -1) ? 0 : static_cast<std::size_t>(choice);
  std::size_t end_idx   = (choice == -1) ? original_patterns.size()
                                         : static_cast<std::size_t>(choice + 1);
//-------------------------------------------------------------------------
    //--- THIRD PHASE: CORRUPTED INPUT GENERATION ---
    //-------------------------------------------------------------------------
    std::cout << "\n=== CORRUPTED INPUT GENERATION ===\n";

    int corruption_method = 1;
    std::cout << "Select corruption method:\n";
    std::cout << " 1. Random Noise\n";
    std::cout << " 2. Systematic Cut\n";
    std::cout << "Choice (1 or 2): ";
    std::cin >> corruption_method;

    // Vector to store all selected corrupted patterns
    std::vector<Hopfield::HopfieldPattern> corrupted_patterns(original_patterns.size());
    std::string prefix = (corruption_method == 1) ? "noise_" : "cut_";

    for (std::size_t i = start_idx; i < end_idx; ++i) {
        const Hopfield::HopfieldPattern& clean_pattern = original_patterns[i];
        Hopfield::HopfieldPattern corrupted_pattern;

        if (corruption_method == 1) {
            corrupted_pattern = clean_pattern.corruptNoise(noise_rate);
        } else {
            corrupted_pattern = clean_pattern.corruptSystematic(cut_ratio);
        }

        std::string corrupted_filename =
            "data/images/corrupted/corrupted_" + prefix + std::to_string(i) + ".png";
        corrupted_pattern.saveToFile(corrupted_filename);
        corrupted_patterns[i] = corrupted_pattern;

        std::cout << "Pattern " << i << " corrupted successfully -> Generated: "
                  << corrupted_filename << "\n";
    }
//-------------------------------------------------------------------------
    //--- FOURTH PHASE: PATTERN RECONSTRUCTION AND DISPLAY ---
    //-------------------------------------------------------------------------
    std::cout << "\n=== PATTERN RECONSTRUCTION ===\n";

    for (std::size_t i = start_idx; i < end_idx; ++i) {
        // Percorsi dei file usati sia per la lettura/scrittura che per il display
        std::string clean_file     = "data/images/processed/ready_img" + std::to_string(i) + ".png";
        std::string corrupted_file = "data/images/corrupted/corrupted_" + prefix + std::to_string(i) + ".png";
        std::string recall_file    = "data/images/reconstructed/reconstructed_" + prefix + std::to_string(i) + ".png";

        // Recupero del pattern corrotto
        Hopfield::HopfieldPattern pattern = corrupted_patterns[i];

        // ESECUZIONE DELLA RICOSTRUZIONE TRAMITE RETE DI HOPFIELD
        patternUpdate(pattern, weights);

        // Salvataggio dell'immagine ricostruita
        pattern.saveToFile(recall_file);

        std::cout << "Pattern " << i << " reconstructed successfully -> Saved to: "
                  << recall_file << "\n";

        // Mostra le tre immagini affiancate (Pulita | Corrotta | Ricostruita)
        showResults(clean_file, corrupted_file, recall_file);
    }
  
  std::cout << "\n=== ESECUZIONE COMPLETATA CON SUCCESSO ===\n";

  return 0;
}

