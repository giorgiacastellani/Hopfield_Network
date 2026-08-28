#include "../include/display.hpp"
#include <SFML/Graphics.hpp>
#include <iostream>

namespace Hopfield {
void showResults(const std::string& path_clean,
                 const std::string& path_corrupted,
                 const std::string& path_reconstructed)
{
  sf::Texture tex_clean, tex1, tex2;

  // Caricamento delle 3 texture da file
  if (!tex_clean.loadFromFile(path_clean) || !tex1.loadFromFile(path_corrupted)
      || !tex2.loadFromFile(path_reconstructed)) {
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
      if (event.type == sf::Event::Closed
          || (event.type == sf::Event::KeyPressed
              && event.key.code == sf::Keyboard::Escape)) {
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
int getValidInput(int min, int max) {
  int choice;
  std::cin >> choice;
  while (std::cin.fail() || choice < min || choice > max) {
    std::cout << "Input non valido! Digita un valore tra " << min << " e " << max << ": ";
    std::cin.clear();
    std::cin.ignore(10000, '\n');
    std::cin >> choice;
  }
  return choice;
}
}