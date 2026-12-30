#include "online_menu.h"
#include <cstddef>

namespace {
    const sf::Vector2f BUTTON_SIZE(260.0f, 56.0f);
    const std::size_t MAX_ADDRESS_LENGTH = 15;      // 255.255.255.255

    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);
    const sf::Color GRAY(80, 80, 80);
    const sf::Color GRAY_HOVERED(110, 110, 110);
    const sf::Color HINT(170, 175, 182);
}

OnlineMenu::OnlineMenu(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.font, "ONLINE", 48, { 400.0f, 90.0f }, sf::Color::Yellow)),
    m_backButton(createCenteredButton(resources.font, "BACK", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_hostButton(createCenteredButton(resources.font, "CREATE A GAME", 22, BUTTON_SIZE, { 400.0f, 200.0f }, 3.0f)),
    m_joinButton(createCenteredButton(resources.font, "JOIN", 22, BUTTON_SIZE, { 400.0f, 430.0f }, 3.0f)),
    m_cancelButton(createCenteredButton(resources.font, "CANCEL", 20, { 200.0f, 48.0f }, { 400.0f, 470.0f }, 2.0f)),
    m_addressBox({ 260.0f, 46.0f })
{
    m_title.setStyle(sf::Text::Bold);
    centerOrigin(m_title);
    m_addressBox.setOrigin(m_addressBox.getSize() / 2.0f);
    m_addressBox.setPosition({ 400.0f, 360.0f });
    m_addressBox.setFillColor(sf::Color(18, 18, 20));
    m_addressBox.setOutlineThickness(2.0f);
}

void OnlineMenu::setField(const sf::FloatRect& field) {
    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

void OnlineMenu::showChoice(const std::string& message) {
    m_isWaiting = false;
    m_isConnecting = false;
    m_message = message;
}

void OnlineMenu::showWaiting(const std::vector<std::string>& myAddresses) {
    m_isWaiting = true;
    m_isConnecting = false;
    m_myAddresses = myAddresses;
}

void OnlineMenu::showConnecting() {
    m_isWaiting = false;
    m_isConnecting = true;
}

std::optional<OnlineAction> OnlineMenu::handleClick(sf::Vector2f mousePos) const {
    if (m_backButton.contains(mousePos)) return OnlineAction::BACK;
    if (!isTyping()) {
        if (m_cancelButton.contains(mousePos)) return OnlineAction::CANCEL;
        return std::nullopt;
    }
    if (m_hostButton.contains(mousePos)) return OnlineAction::HOST;
    if (m_joinButton.contains(mousePos)) return OnlineAction::JOIN;
    return std::nullopt;
}

void OnlineMenu::typeCharacter(char32_t character) {
    if (!isTyping()) return;

    const char32_t backspace = 8;
    if (character == backspace) {
        if (!m_address.empty()) m_address.pop_back();
        return;
    }

    if (character == U',') character = U'.';        // на українській розкладці крапка в іншому місці
    bool isAllowed = (character >= U'0' && character <= U'9') || character == U'.';
    if (isAllowed && m_address.size() < MAX_ADDRESS_LENGTH) {
        m_address += static_cast<char>(character);
    }
}

void OnlineMenu::paste(const std::string& text) {
    m_address.clear();
    for (char character : text) {
        // Через unsigned, бо в char літера не з латинки - від'ємне число
        typeCharacter(static_cast<unsigned char>(character));
    }
}

void OnlineMenu::drawText(sf::RenderWindow& window, const std::string& label, unsigned int size, float y,
    sf::Color color) const
{
    sf::Text text = createText(m_resources.font, label, size, { 400.0f, y }, color);
    centerOrigin(text);
    window.draw(text);
}

void OnlineMenu::drawAddressBox(sf::RenderWindow& window) {
    m_addressBox.setOutlineColor(sf::Color(0, 170, 220));
    window.draw(m_addressBox);
    if (m_address.empty()) {
        drawText(window, "type or paste the IP", 18, 360.0f, sf::Color(95, 98, 104));
    }
    else {
        drawText(window, m_address, 24, 360.0f, sf::Color::White);
    }
}

void OnlineMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    window.draw(m_title);
    m_backButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_backButton.draw(window);

    if (m_isWaiting) {
        drawText(window, "WAITING FOR YOUR FRIEND...", 28, 190.0f, sf::Color::White);
        drawText(window, "Your friend has to type this IP:", 18, 240.0f, HINT);
        float y = 285.0f;
        for (const auto& address : m_myAddresses) {
            bool isRadmin = address.rfind("26.", 0) == 0;
            drawText(window, address + (isRadmin ? "   (Radmin VPN)" : ""), 24, y, sf::Color(120, 220, 255));
            y += 36.0f;
        }
        if (m_myAddresses.empty()) drawText(window, "copy it from Radmin VPN", 22, y, sf::Color(120, 220, 255));
    }
    else if (m_isConnecting) {
        drawText(window, "CONNECTING TO " + m_address + "...", 28, 270.0f, sf::Color::White);
    }
    else {
        m_hostButton.updateHover(mousePos, GREEN, GREEN_HOVERED);
        m_hostButton.draw(window);

        drawText(window, "or join your friend's game", 18, 300.0f, HINT);
        drawAddressBox(window);
        m_joinButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
        m_joinButton.draw(window);
        if (!m_message.empty()) drawText(window, m_message, 20, 515.0f, sf::Color(255, 110, 90));
        return;
    }

    m_cancelButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_cancelButton.draw(window);
}
