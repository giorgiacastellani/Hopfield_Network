#include "../include/acquisition.hpp"
#include <random>

namespace Hopfield {

void HopfieldPattern::binarize(const sf::Image& image, float threshold)
{
  width_  = image.getSize().x; 
  height_ = image.getSize().y;

  data_.resize(static_cast<std::size_t>(width_)
               * height_); 

  for (unsigned int y = 0; y < height_; ++y) {
    for (unsigned int x = 0; x < width_; ++x) {
      sf::Color color = image.getPixel(
          x,
          y); 

      float g = (static_cast<float>(color.r) + static_cast<float>(color.g)
                 + static_cast<float>(color.b))
              / 3.0f; 
      std::size_t index = static_cast<std::size_t>(y) * width_ + x;

     data_[index] = (g >= threshold) ? 1 : -1; 
    }
  }
}
HopfieldPattern HopfieldPattern::interpolate(const sf::Image& original_image,
                                             unsigned int target_width,
                                             unsigned int target_height) 
{

  if (original_image.getSize().x == 0 || original_image.getSize().y == 0
      || target_width == 0 || target_height == 0) {
    return HopfieldPattern(0, 0, {});
  }

  unsigned int og_width  = original_image.getSize().x;
  unsigned int og_height = original_image.getSize().y;

  float scale_x = static_cast<float>(og_width) / static_cast<float>(target_width);
float scale_y = static_cast<float>(og_height) / static_cast<float>(target_height);

  sf::Image resized_image;
  resized_image.create(target_width, target_height);

  for (unsigned int y = 0; y < target_height; ++y) {
    for (unsigned int x = 0; x < target_width; ++x) {
      float og_x = static_cast<float>(x)
                 * scale_x; 
      float og_y = static_cast<float>(y) * scale_y;

      unsigned int x1 = static_cast<unsigned int>(og_x);
      unsigned int y1 = static_cast<unsigned int>(og_y);

      unsigned int x2 = (x1 + 1 < og_width) ? x1 + 1 : x1;
unsigned int y2 = (y1 + 1 < og_height) ? y1 + 1 : y1;

      float dx = og_x - static_cast<float>(x1);
      float dy = og_y - static_cast<float>(y1);

      sf::Color c11 = original_image.getPixel(x1, y1);
      sf::Color c21 = original_image.getPixel(x2, y1);
      sf::Color c12 = original_image.getPixel(x1, y2);
      sf::Color c22 = original_image.getPixel(x2, y2);



      auto interpolate_channel = [dx, dy](uint8_t v11, uint8_t v21, uint8_t v12,
                                          uint8_t v22) -> uint8_t {
        float top       = static_cast<float>(v11) * (1.0f - dx)
                        + static_cast<float>(v21) * dx;
        float bottom    = static_cast<float>(v12) * (1.0f - dx)
                        + static_cast<float>(v22) * dx;
        float final_val = top * (1.0f - dy) + bottom * dy;
        return static_cast<uint8_t>(final_val);
      };

      uint8_t r = interpolate_channel(c11.r, c21.r, c12.r, c22.r);
      uint8_t g = interpolate_channel(c11.g, c21.g, c12.g, c22.g);
      uint8_t b = interpolate_channel(c11.b, c21.b, c12.b, c22.b);

      resized_image.setPixel(x, y, sf::Color(r, g, b));
    }
  }

  HopfieldPattern result_pattern;
  result_pattern.binarize(resized_image);

  return result_pattern;
}

bool HopfieldPattern::saveToFile(const std::filesystem::path& filepath) const
{
  if (width_ == 0 || height_ == 0 || data_.empty()) {
    return false;
  }
  sf::Image image;
  image.create(
      width_,
      height_); 
  for (unsigned int y = 0; y < height_; ++y) {
    for (unsigned int x = 0; x < width_;
         ++x) { 
      std::size_t index =
          static_cast<std::size_t>(y) * width_ + x; 

      sf::Color color;

      if (data_[index] == 1) {
        color = sf::Color::White;
      } else if (data_[index] == -1) {
        color = sf::Color::Black;
      } else {
        return false;
        
      }

      image.setPixel(x, y, color);
    }
  }

  return image.saveToFile(filepath.string());
}

 HopfieldPattern HopfieldPattern::corruptNoise(float noise_rate)
    const 
{
  HopfieldPattern corrupted = *this;


  if (data_.empty() || noise_rate <= 0.0f) {
  return corrupted;
}

  if (noise_rate > 1.0f) {
    noise_rate = 1.0f; 
  }

  std::size_t total_pixels = corrupted.getSize();
  std::size_t num_flips = static_cast<std::size_t>(
      static_cast<float>(total_pixels)
      * noise_rate);
  static std::default_random_engine eng{std::random_device{}()};
  std::uniform_int_distribution<std::size_t> dist(0, total_pixels - 1);

  for (std::size_t i = 0; i < num_flips; ++i) {
    std::size_t pixel_index = dist(eng);
    corrupted[pixel_index] *= -1;
  }

  return corrupted;
}


HopfieldPattern HopfieldPattern::corruptSystematic(float cut_ratio) const
{
  HopfieldPattern corrupted = *this;

  if (data_.empty() || cut_ratio <= 0.0f) {
    return corrupted;
  }

  if (cut_ratio > 1.0f) {
    cut_ratio = 1.0f;
  }

  std::size_t total_pixels = corrupted.getSize();
  std::size_t pixels_to_cut =
      static_cast<std::size_t>(static_cast<float>(total_pixels) * cut_ratio);
  std::size_t start_index = total_pixels - pixels_to_cut;

  for (std::size_t i = start_index; i < total_pixels; ++i) {
    corrupted[i] *= -1;
  }

  return corrupted;
}
} // namespace Hopfield
