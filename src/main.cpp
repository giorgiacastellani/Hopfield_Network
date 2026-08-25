#include "../include/acquisition.hpp"
#include "../include/recall.hpp"
#include "../include/training.hpp"
#include <SFML/Graphics.hpp>
#include <cstdlib> //librerie per la causalità
#include <ctime> //Contiene la funzione std::time(), che serve a leggere l'ora corrente del sistema
#include <iostream>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

// Funzione scolastica standard per mostrare due immagini affiancate
void showResults(const std::string& path_corrotto,
                 const std::string& path_ricostruito)
{
  sf::Texture tex1, tex2;

  // Caricamento texture da file
  if (!tex1.loadFromFile(path_corrotto)
      || !tex2.loadFromFile(path_ricostruito)) {
    return;
  }

  // Creazione finestra SFML (800x400 pixel)
  sf::RenderWindow window(sf::VideoMode(800, 400),
                          "Hopfield Network - Confronto Pattern");

  // Creazione degli sprite dalle texture
  sf::Sprite sprite1(tex1);
  sf::Sprite sprite2(tex2);

  // Ingrandimento 4x per visualizzare bene le immagini piccole
  sprite1.setScale(4.0f, 4.0f);
  sprite2.setScale(4.0f, 4.0f);

  // Posizionamento del secondo sprite a destra (offset di 400px)
  sprite2.setPosition(400.0f, 0.0f);

  // Loop principale di rendering SFML
  while (window.isOpen()) {
    sf::Event event;
    while (window.pollEvent(event)) {
      // Chiusura con X della finestra o premendo ESC
      if (event.type == sf::Event::Closed
          || (event.type == sf::Event::KeyPressed
              && event.key.code == sf::Keyboard::Escape)) {
        window.close();
      }
    }

    window.clear();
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
  std::cout << "\n=== HOPFIELD NETWORK TRAINING === \n";

  // Percorso del file dove salvare/leggere la matrice dei pesi
  std::string weights_filepath = "data/text/weights.txt";

  // Matrice 2D dei pesi della rete
  std::vector<std::vector<double>> weights;

  // FLAG DI CONTROLLO:
  // 'true' per ricalcolare la matrice tramite Hebb.
  // 'false' per saltare l'addestramento e caricare direttamente i pesi da file.
  bool recalculate_weights = false;

  // Controlla se il file "weights.txt" esiste già sul disco
  bool file_exists = std::filesystem::exists(weights_filepath);

  // Se richiesto esplicitamente OPPURE se il file non esiste ancora su disco...
  if (recalculate_weights || !file_exists) {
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
  //--- SECONDA FASE: ADDESTRAMENTO E CALCOLO DELLA MATRICE DEI PESI ---
  //--------------------------------------------------------------------
  // std::cout << "\n=== ADDESTRAMENTO RETE DI HOPFIELD === \n";

  // std::vector<std::vector<double>> weights = trainer.train();
  // std::string weights_filepath             = "data/text/weights.txt";

  // if (trainer.saveWeightsToFile(weights_filepath, weights)) {
  //   std::cout << "Matrice dei pesi salvata con successo in '"
  //             << weights_filepath << "'\n";
  // } else {
  //   std::cerr << "Errore nel salvataggio della matrice dei pesi!\n";
  //   return 1;
  // }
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
  //--- TERZA FASE: CREAZIONE DEI PATTERN CORROTTI (ENTRAMBE LE FUNZIONI) ---
  //-------------------------------------------------------------------------

  // caso due funzioni separate
  std::cout << "\n=== GENERAZIONE INPUT CORROTTI ===\n";

  // Vettori per conservare in memoria tutti e 5 i pattern corrotti
  std::vector<Hopfield::HopfieldPattern> noise_patterns(
      original_patterns.size());
  std::vector<Hopfield::HopfieldPattern> cut_patterns(original_patterns.size());

  for (std::size_t i = start_idx; i < end_idx; ++i) {
    const Hopfield::HopfieldPattern& pattern_pulito = original_patterns[i];

    // 1. Rumore casuale
    Hopfield::HopfieldPattern input_rumore =
        pattern_pulito.corruptNoise(noise_rate);

    std::string noise_file =
        "data/images/corrupted/corrupted_noise_" + std::to_string(i) + ".png";
    input_rumore.saveToFile(noise_file);
    noise_patterns[i] = input_rumore; // lo mette nella posizione i-ma

    // 2. Taglio sistematico
    Hopfield::HopfieldPattern input_taglio =
        pattern_pulito.corruptSystematic(cut_ratio);

    std::string cut_file =
        "data/images/corrupted/corrupted_cut_" + std::to_string(i) + ".png";
    input_taglio.saveToFile(cut_file);
    cut_patterns[i] = input_taglio; // posizione i.ma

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
    for (std::size_t i = start_idx; i < end_idx; ++i) {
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
    for (std::size_t i = start_idx; i < end_idx; ++i) {
      Hopfield::HopfieldPattern pattern = cut_patterns[i];
      patternUpdate(pattern, weights);

      std::string recall_from_cut_file =
          "data/images/reconstructed/reconstructed_cut_" + std::to_string(i)
          + ".png";
      pattern.saveToFile(recall_from_cut_file);
    }
  }
  for (std::size_t i = start_idx; i < end_idx; ++i) {
    std::string noise_file =
        "data/images/corrupted/corrupted_noise_" + std::to_string(i) + ".png";
    std::string rec_file = "data/images/reconstructed/reconstructed_noise_"
                         + std::to_string(i) + ".png";

    showResults(noise_file, rec_file);
  }
  std::cout << "\n=== ESECUZIONE COMPLETATA CON SUCCESSO ===\n";
  return 0;
}