#include "../include/display.hpp"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <stdexcept>

namespace Hopfield {
void showResults(const std::string& path_clean,
                 const std::string& path_corrupted,
                 const std::string& path_reconstructed)
{
  sf::Texture tex_clean, tex_corrupted, tex_reconstructed;

  // Caricamento delle 3 texture da file
  if (!tex_clean.loadFromFile(path_clean) || !tex_corrupted.loadFromFile(path_corrupted)
      || !tex_reconstructed.loadFromFile(path_reconstructed)) {
    std::cerr << "Error loading images for display!\n";
    return;
  }

  // Finestra allargata a 1200x400 (3 immagini da 400px affiancate)
  sf::RenderWindow window(
      sf::VideoMode(1200, 400),
      "Hopfield Network - Clean vs Corrupted vs Reconstructed");
      // --- AGGIUNGI QUESTA RIGA PER EVITARE IL BLOCCO SU WSL ---
  window.setFramerateLimit(60);

  sf::Sprite sprite_clean(tex_clean);
  sf::Sprite sprite_corrupted(tex_corrupted);
  sf::Sprite sprite_reconstructed(tex_reconstructed);

  // Zoom 4x per tutte le immagini
  sprite_clean.setScale(5.0f, 5.0f);
  sprite_corrupted.setScale(5.0f, 5.0f);
  sprite_reconstructed.setScale(5.0f, 5.0f);

  // Posizionamento orizzontale: 0px (Sinistra), 400px (Centro), 800px (Destra)
  sprite_clean.setPosition(0.0f, 0.0f);
  sprite_corrupted.setPosition(400.0f, 0.0f);
  sprite_reconstructed.setPosition(800.0f, 0.0f);

  // Loop principale di rendering
  while (window.isOpen()) {
    sf::Event event;
    while (window.pollEvent(event)) {
      if (event.type == sf::Event::Closed
          || (event.type == sf::Event::KeyPressed
              && event.key.code == sf::Keyboard::Escape)) {
        window.close();
      }
    }

    window.clear();
    window.draw(sprite_clean);
    window.draw(sprite_corrupted);
    window.draw(sprite_reconstructed);
    window.display();
  }
}
int getValidInput(int min, int max)
{
  int choice{0};
  std::cin >> choice;
  if (std::cin.fail() || choice < min || choice > max) {
    throw std::runtime_error("Invalid input: the value must be between "
                             + std::to_string(min) + " and "
                             + std::to_string(max));
  }
  return choice;
}
}