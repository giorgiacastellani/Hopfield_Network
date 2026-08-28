#include "../include/acquisition.hpp"
#include <random>

namespace Hopfield {

void HopfieldPattern::binarize(const sf::Image& image, float threshold)
{
  width_  = image.getSize().x; // https://cppreference.com/cpp/types/size_t
  height_ = image.getSize().y;

  data_.resize(static_cast<std::size_t>(width_)
               * height_); // static_cast<std::size_t> converte in modo sicuro
                           // il tipo per evitare avvisi del compilatore.

  // ciclo che "ricopre" tutti i pixel, occupandosene riga per riga
  for (unsigned int y = 0; y < height_; ++y) {
    for (unsigned int x = 0; x < width_; ++x) {
      // estrazione del colore del pixel
      sf::Color color = image.getPixel(
          x,
          y); // https://www.sfml-dev.org/documentation/3.1.0/classsf_1_1Image.html#a166e09f1c57c5d186c77682ae898f852

      // calcolo del parametro g
      float g = (static_cast<float>(color.r) + static_cast<float>(color.g)
                 + static_cast<float>(color.b))
              / 3.0f; // Si convertono i singoli canali in float per eseguire
                      // una divisione decimale precisa per 3.0f.
      // calcolo dell'indice uno-dimensionale per scorrere data_
      std::size_t index = static_cast<std::size_t>(y) * width_ + x;

      // ciclo
      if (g >= threshold) {
        data_[index] = 1; // Pixel chiaro o sopra la soglia
      } else {
        data_[index] = -1; // Pixel scuro o sotto la soglia
      }
    }
  }
}
HopfieldPattern HopfieldPattern::interpolate(const sf::Image& originalImage,
                                             unsigned int targetWidth,
                                             unsigned int targetHeight) const
{
  // Controllo di sicurezza: se l'immagine sorgente o le dimensioni target sono
  // nulle,interrompe

  if (originalImage.getSize().x == 0 || originalImage.getSize().y == 0
      || targetWidth == 0 || targetHeight == 0) {
    return HopfieldPattern(0, 0, {});
  }

  // Memorizza la larghezza e l'altezza dell'immagine originale SFML tipo
  // unsigned int
  unsigned int og_width  = originalImage.getSize().x;
  unsigned int og_height = originalImage.getSize().y;

  // Fattori di scala (rapporto tra dimensioni vecchie e nuove) tipo float per
  // avere maggiore precisione
  float scale_x = static_cast<float>(og_width) / static_cast<float>(targetWidth);
float scale_y = static_cast<float>(og_height) / static_cast<float>(targetHeight);

  // Crea una tela grafica temporanea SFML ridimensionata
  sf::Image resized_image;
  resized_image.create(targetWidth, targetHeight);

  // Scorre ogni pixel della nuova griglia ridimensionata (targetWidth x
  // targetHeight)
  for (unsigned int y = 0; y < targetHeight; ++y) {
    for (unsigned int x = 0; x < targetWidth; ++x) {
      // MAPPA LA COORDINATA: calcola dove cade il pixel (x, y) nell'immagine
      // originale
      float og_x = static_cast<float>(x)
                 * scale_x; // se non uso gli static_cast per x e y durante la
                            // compilazione, i warning mi dicono che potrebbero
                            // cambiare valore nella conversione
      float og_y = static_cast<float>(y) * scale_y;

      // Trova le coordinate intere dei pixel vicini nell'immagine originale.
      unsigned int x1 = static_cast<unsigned int>(og_x);
      unsigned int y1 = static_cast<unsigned int>(og_y);

      // Calcola la coordinata adiacente (evitando di uscire dai bordi
      // dell'immagine).Per l'interpolazione bilineare mi servono (x1,y1)
      // (x2,y1) (x1,y2) (x2,y2) attorno al generico pixel (x,y)
      unsigned int x2;
      if (x1 + 1 < og_width) {
        x2 = x1 + 1;
      } else {
        x2 = x1;
      }

      unsigned int y2;
      if (y1 + 1 < og_height) {
        y2 = y1 + 1;
      } else {
        y2 = y1;
      }

      // Distanze frazionarie (la parte decimale delle coordinate). Infatti x1 è
      // stato ottenuto da og_x troncando la parte decimale, la conversione
      // avviene sistematicamente per difetto.
      float dx = og_x - static_cast<float>(x1);
      float dy = og_y - static_cast<float>(y1);

      // Estrae i colori dei 4 pixel vicini dall'immagine originale
      sf::Color c11 = originalImage.getPixel(x1, y1);
      sf::Color c21 = originalImage.getPixel(x2, y1);
      sf::Color c12 = originalImage.getPixel(x1, y2);
      sf::Color c22 = originalImage.getPixel(x2, y2);

      // funzione interna per fare la media pesata di un singolo canale di
      // colore (R, G o B)
      // ho usato gemini, la parentesi quadrata rappresenta la clausola di
      // cattura (capture clause).

      // Servono a indicare al compilatore quali variabili esterne (definite
      // fuori dalla lambda, nella funzione principale) la lambda ha il permesso
      // di "importare" e usare al suo interno. In questo caso conosce la
      // posizione esatta dei pixel all'interno del quadrato formato dai 4
      // vicini

      auto interpolate_channel = [dx, dy](uint8_t v11, uint8_t v21, uint8_t v12,
                                          uint8_t v22) -> uint8_t {
        float top       = static_cast<float>(v11) * (1.0f - dx)
                        + static_cast<float>(v21) * dx;
        float bottom    = static_cast<float>(v12) * (1.0f - dx)
                        + static_cast<float>(v22) * dx;
        float final_val = top * (1.0f - dy) + bottom * dy;
        return static_cast<uint8_t>(final_val);
      };

      // Applica la formula ai canali Rosso (r), Verde (g) e Blu (b)
      uint8_t r = interpolate_channel(c11.r, c21.r, c12.r, c22.r);
      uint8_t g = interpolate_channel(c11.g, c21.g, c12.g, c22.g);
      uint8_t b = interpolate_channel(c11.b, c21.b, c12.b, c22.b);

      // Imposta il colore risultante nell'immagine temporanea ridimensionata
      resized_image.setPixel(x, y, sf::Color(r, g, b));
    }
  }

  // Instanzia l'oggetto finale e binarizza l'immagine ridimensionata
  HopfieldPattern result_pattern;
  result_pattern.binarize(resized_image);

  return result_pattern;
}

// gemini: "Per salvare il pattern binarizzato su file occorre eseguire il
// processo inverso rispetto a binarize: si convertono i valori binari (+1 e
// -1) presenti in data_ nei colori corrispondenti di un'immagine sf::Image,
// per poi delegare il salvataggio su disco a SFML."
bool HopfieldPattern::saveToFile(const std::filesystem::path& filepath) const
{
  // controllo di validità del pattern...per il metodo empty
  // https://en.cppreference.com/cpp/container/vector/empty
  if (width_ == 0 || height_ == 0 || data_.empty()) {
    return false;
  }
  // creazione dell'immagine SFML con le dimensioni del pattern
  // NOTA questo metodo può essere usato solo con immagini che siano già state
  // ridimensionate esattamente a width_ e height_!!!
  sf::Image image;
  image.create(
      width_,
      height_); // membro della classe, ha accesso ai suoi membri privati
                //  sulla documentazione corrente non si trova
                //  create...versione datata di SFML
                //  https://www.sfml-dev.org/documentation/3.1.0/classsf_1_1Image.html

  // mappatura dei valori binari (+/-1) sui pixel dell'immagine
  for (unsigned int y = 0; y < height_; ++y) {
    for (unsigned int x = 0; x < width_;
         ++x) { // il doppio ciclo potrebbe diventare lento
      std::size_t index =
          static_cast<std::size_t>(y) * width_ + x; // calcolo indice 1D

      sf::Color color;

      if (data_[index] == 1) {
        color = sf::Color::White;
      } else if (data_[index] == -1) {
        color = sf::Color::Black;
      } else {
        // gestione del valore non binarizzato (+1 / -1)
        //return false;
        color = sf::Color::Red;
      }

      image.setPixel(x, y, color);
    }
  }

  // salvataggio dell'immagine su percorso specifico
  return image.saveToFile(filepath.string());
}
// -- METODI DI CORRUZIONE (RECALL) --
// corruzione tramite rumore casuale

 HopfieldPattern HopfieldPattern::corruptNoise(float noiseRate)
    const // parametro che rappresenta la porzione di //pixel da invertire
{
  // Creiamo una copia del pattern corrente
  HopfieldPattern corrupted = *this;

  // Se il vettore dei dati è vuoto, restituisce la copia intatta

  // Calcoliamo quanti pixel invertire
  // 2. Controlli di sicurezza separati ed espliciti
  if (data_.empty()) {
    return corrupted;
  }

  if (noiseRate <= 0.0f) {
    return corrupted;
  }

  if (noiseRate > 1.0f) {
    noiseRate = 1.0f; // Fissiamo il limite massimo al 100%
  }

  // calcolo del numero di pixel da invertire
  std::size_t total_pixels = corrupted.getSize();
  // float pixel_da_invertire_decimale = total_pixels * noiseRate;
  // std::size_t num_flips =
  // static_cast<std::size_t>(pixel_da_invertire_decimale);  //numero di pixel
  // da invertire
  std::size_t num_flips = static_cast<std::size_t>(
      static_cast<float>(total_pixels)
      * noiseRate); // calcolo il numero di pixel da //invertire e faccio una
                    // conversione esplicita perchè nel processo ho usato anche
                    // dei float ma voglio che siano di //tipo size_t
// Motore casuale e distribuzione uniforme (secondo la libreria <random> del corso)
  static std::default_random_engine eng{std::random_device{}()};
  std::uniform_int_distribution<std::size_t> dist(0, total_pixels - 1);

  // Generazione degli indici casuali ed inversione dei pixel
  for (std::size_t i = 0; i < num_flips; ++i) {
    std::size_t pixel_index = dist(eng);
    corrupted[pixel_index] *= -1;
  }

  return corrupted;
}

// std::rand() % total_pixels: genera un numero casuale e lo limita tra 0 e
// il n di pixel meno 1.Il valore
// ottenuto viene salvato nella variabile temporanea pixel_index (es.
// pixel_index //= 412).corrupted[pixel_index] *= -1: prende il pixel alla
// posizione 412 della copia e ne inverte il valore ($+1 // \to -1$).

// corruzione tramite taglio sistematico
HopfieldPattern HopfieldPattern::corruptSystematic(float cutRatio) const
{
  // 1. Creiamo la copia del pattern originale
  HopfieldPattern corrupted = *this;

  // 2. Controlli di sicurezza: se il vettore è vuoto o cutRatio è <= 0, non
  // facciamo nulla
  if (data_.empty() || cutRatio <= 0.0f) {
    return corrupted;
  }

  // Se cutRatio supera 1.0 (100%), lo blocchiamo a 1.0
  if (cutRatio > 1.0f) {
    cutRatio = 1.0f;
  }

  // 3. Calcolo di quanti pixel tagliare e da dove iniziare
  std::size_t total_pixels = corrupted.getSize();
  std::size_t pixels_to_cut =
      static_cast<std::size_t>(static_cast<float>(total_pixels) * cutRatio);
  std::size_t start_index = total_pixels - pixels_to_cut;

  // 4. Inversione sistematica di tutti i pixel da start_index fino alla fine
  for (std::size_t i = start_index; i < total_pixels; ++i) {
    corrupted[i] *= -1;
  }

  return corrupted;
}
} // namespace Hopfield
