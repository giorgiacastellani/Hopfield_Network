#ifndef ACQUISITION_HPP
#define ACQUISITION_HPP
#include <SFML/Graphics.hpp>

#include <filesystem>

#include <vector>

namespace Hopfield {

class HopfieldPattern
{
 private:
  unsigned int width_{0}; 
  unsigned int height_{0};
  std::vector<int> data_;

 public:
  HopfieldPattern() = default;
  HopfieldPattern(unsigned int width, unsigned int height)
      : width_(width)
      , height_(height)
      , data_(width * height, -1)
  {}
  HopfieldPattern(unsigned int width, unsigned int height,
                  const std::vector<int>& data)
      : width_(width)
      , height_(height)
      , data_(data)
  {}

 explicit HopfieldPattern(const std::vector<int>& data)
    : width_(static_cast<unsigned int>(data.size()))
    , height_(1)
    , data_(data)
{}


  static HopfieldPattern interpolate(const sf::Image& original_image,
                              unsigned int target_width,
                              unsigned int target_height);

  void binarize(const sf::Image& image, float threshold = 127.0f);

  bool saveToFile(const std::filesystem::path& filepath) const;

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
  } 
  int operator[](std::size_t index) const
  {
    return data_[index];
  }

  bool operator==(const HopfieldPattern& other) const
  {
    return width_ == other.width_ && height_ == other.height_
    && data_ == other.data_;
  }

  int& operator[](std::size_t index)
  {
    return data_[index];
  }
  HopfieldPattern corruptNoise(float noise_rate) const;

  HopfieldPattern corruptSystematic(float cut_ratio = 0.5f) const;
};

} // namespace Hopfield

#endif //ACQUISITION_HPP