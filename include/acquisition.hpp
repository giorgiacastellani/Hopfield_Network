#ifndef ACQUISITION_HPP
#define ACQUISITION_HPP
#include <SFML/Graphics.hpp>

#include <filesystem>

#include <vector>

namespace Hopfield {

class HopfieldPattern
{
 private:
  unsigned int width_{0}; // capisci che cosa cambia con inizializzazione
  unsigned int height_{0};
  std::vector<int> data_;

 public:
  HopfieldPattern() = default;
   // utile o meno? costruttore default
  HopfieldPattern(unsigned int width, unsigned int height)
      : width_(width)
      , height_(height)
      , data_(width * height, -1)
  {}
  // COSTRUTTORE A 3 ARGOMENTI PER I TEST E INIT RAPIDA
  HopfieldPattern(unsigned int width, unsigned int height,
                  const std::vector<int>& data)
      : width_(width)
      , height_(height)
      , data_(data)
  {}

  // usato nei test di recall
 explicit HopfieldPattern(const std::vector<int>& data)
    : width_(static_cast<unsigned int>(data.size()))
    , height_(1)
    , data_(data)
{}

  // -- METODI DELLA CLASSE --

  static HopfieldPattern interpolate(const sf::Image& original_image,
                              unsigned int target_width,
                              unsigned int target_height);

  // per ciascun pixel - corrispondente a una componente di data_ - vogliamo
  // estrarre R G B e calcolare g in maniera da confrontarlo con il valore
  // soglia ... serve costruire un ciclo
  void binarize(const sf::Image& image, float threshold = 127.0f);

  bool saveToFile(const std::filesystem::path& filepath) const;

  // -- GETTER E UTILI --
  unsigned int getWidth() const
  {
    return width_;
  }
  unsigned int getHeight() const
  {
    return height_;
  }
  std::size_t getSize() const
  {
    return data_.size();
  }
  const std::vector<int>& getData() const
  {
    return data_;
  } //Perché: inner_product ha bisogno di begin(), ma il vettore data_ è privato e da recall.cpp non si vede. Questa funzione lo fa leggere. Con & non lo copia, e con il primo const da fuori si può leggere ma non modificare.
  // Accesso in sola lettura
  int operator[](std::size_t index) const
  {
    return data_[index];
  }

  bool operator==(const HopfieldPattern& other) const
  {
    return width_ == other.width_ && height_ == other.height_
    && data_ == other.data_;// Confronta i vettori dei dati interni
  }

  // Accesso in scrittura
  int& operator[](std::size_t index)
  {
    return data_[index];
  }
  // Inverte una percentuale casuale di pixel
  HopfieldPattern corruptNoise(float noise_rate) const;

  // Inverte una porzione sistematica finale dell'immagine (default 0.5f = 50%,
  // cioè la metà)
  HopfieldPattern corruptSystematic(float cut_ratio = 0.5f) const;
};

} // namespace Hopfield

#endif