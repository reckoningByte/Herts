#ifndef ONLINE_MENU_H
#define ONLINE_MENU_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>
#include "resources.h"
#include "ui.h"

// Що гравець вибрав на екрані гри через мережу
enum class OnlineAction {
    HOST,           // створити гру
    JOIN,           // під'єднатися за адресою
    CANCEL,         // перестати чекати
    BACK
};

// Екран, на якому двоє гравців знаходять один одного: один створює гру, другий вводить його IP
class OnlineMenu {
private:
    const Resources& m_resources;
    sf::Text m_title;
    Button m_backButton;
    Button m_hostButton;
    Button m_joinButton;
    Button m_cancelButton;
    sf::RectangleShape m_addressBox;
    std::string m_address;              // що вже ввели в поле IP
    std::vector<std::string> m_myAddresses;
    std::string m_message;              // чому не вийшло з'єднатися
    bool m_isWaiting = false;           // чекаємо на друга
    bool m_isConnecting = false;        // стукаємо до господаря

    void drawText(sf::RenderWindow& window, const std::string& text, unsigned int size, float y, sf::Color color) const;
    void drawAddressBox(sf::RenderWindow& window);

public:
    explicit OnlineMenu(const Resources& resources);

    void setField(const sf::FloatRect& field);
    void showChoice(const std::string& message = "");
    void showWaiting(const std::vector<std::string>& myAddresses);
    void showConnecting();

    std::optional<OnlineAction> handleClick(sf::Vector2f mousePos) const;
    void typeCharacter(char32_t character);     // цифри, крапка і Backspace
    void paste(const std::string& text);        // Ctrl+V
    bool isTyping() const { return !m_isWaiting && !m_isConnecting; }
    const std::string& getAddress() const { return m_address; }

    void draw(sf::RenderWindow& window, sf::Vector2f mousePos);
};

#endif // ONLINE_MENU_H
