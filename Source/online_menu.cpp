#include "online_menu.h"
#include "config.h"
#include "steel.h"
#include <cmath>
#include <cstddef>

namespace {
    const float CENTER = 400.0f;
    const sf::FloatRect PANEL({ 210.0f, 128.0f }, { 380.0f, 426.0f });
    const sf::FloatRect ADDRESS_BOX({ 260.0f, 336.0f }, { 280.0f, 48.0f });
    const sf::Vector2f BUTTON_SIZE(280.0f, 58.0f);
    const std::size_t MAX_ADDRESS_LENGTH = 15;      // 255.255.255.255

    const sf::Color BLUE(120, 220, 255);
}

OnlineMenu::OnlineMenu(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.titleFont, "ONLINE", 46, { CENTER, 78.0f }, ACCENT)),
    m_backButton(resources.titleFont, "BACK", 16, sf::Vector2f(104.0f, 36.0f)),
    m_hostButton(resources.titleFont, "CREATE A GAME", 22, BUTTON_SIZE, sf::Vector2f(CENTER, 200.0f), ButtonStyle::MAIN),
    m_joinButton(resources.titleFont, "JOIN", 22, BUTTON_SIZE, sf::Vector2f(CENTER, 430.0f)),
    m_cancelButton(resources.titleFont, "CANCEL", 20, sf::Vector2f(220.0f, 50.0f), sf::Vector2f(CENTER, 480.0f))
{
    setTextOutline(m_title, 2.0f);
    centerOrigin(m_title);
}

void OnlineMenu::setField(const sf::FloatRect& field) {
    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

void OnlineMenu::open() {
    showChoice();
    m_entrance.set(0.0f);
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

std::optional<OnlineAction> OnlineMenu::handleClick(sf::Vector2f mousePos) {
    if (m_backButton.click(mousePos)) return OnlineAction::BACK;
    if (!isTyping()) {
        if (m_cancelButton.click(mousePos)) return OnlineAction::CANCEL;
        return std::nullopt;
    }
    if (m_hostButton.click(mousePos)) return OnlineAction::HOST;
    if (m_joinButton.click(mousePos)) return OnlineAction::JOIN;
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

// --- МАЛЮВАННЯ ---

void OnlineMenu::drawText(sf::RenderWindow& window, const std::string& label, unsigned int size, float y,
    sf::Color color) const
{
    sf::Text text = createText(m_resources.font, label, size, { CENTER, y }, color);
    centerOrigin(text);
    window.draw(text);
}

void OnlineMenu::drawAddressBox(sf::RenderWindow& window) const {
    drawGradient(window, ADDRESS_BOX, sf::Color(12, 13, 16), sf::Color(22, 24, 28));

    // Лінія під полем дихає: сюди можна писати
    float light = 0.65f + 0.35f * std::sin(m_time * 3.0f);
    sf::RectangleShape line({ ADDRESS_BOX.size.x, 2.0f });
    line.setPosition(ADDRESS_BOX.position + sf::Vector2f(0.0f, ADDRESS_BOX.size.y - 2.0f));
    line.setFillColor(withAlpha(ACCENT, light));
    window.draw(line);

    const float y = ADDRESS_BOX.getCenter().y;
    if (m_address.empty()) {
        drawText(window, "type or paste the IP", 18, y, sf::Color(110, 115, 123));
        return;
    }

    // За розміром шрифту, а не літер: інакше рядок стрибав би, коли з'являється крапка
    sf::Text text = createText(m_resources.font, m_address, 24, { CENTER, y });
    centerOriginX(text, 14.0f);
    window.draw(text);

    bool isCursorShown = std::fmod(m_time, 1.0f) < 0.55f;
    if (!isCursorShown) return;
    sf::RectangleShape cursor({ 2.0f, 24.0f });
    cursor.setPosition({ text.getGlobalBounds().position.x + text.getGlobalBounds().size.x + 4.0f, y - 12.0f });
    cursor.setFillColor(ACCENT);
    window.draw(cursor);
}

// Шестерня крутиться, поки чекаємо на друга або на відповідь
void OnlineMenu::drawWaiting(sf::RenderWindow& window) const {
    sf::Vector2f center(CENTER, 200.0f);
    drawGlow(window, m_resources, center, 95.0f, withAlpha(ACCENT, 0.45f + 0.2f * std::sin(m_time * 3.0f)));
    float scale = 88.0f / static_cast<float>(m_resources.gear.getSize().x);
    drawSprite(window, m_resources.gear, center, scale, sf::Color(255, 205, 150), sf::degrees(m_time * 80.0f));

    if (m_isConnecting) {
        drawText(window, "CONNECTING...", 26, 296.0f, LIGHT_TEXT);
        drawText(window, m_address, 22, 340.0f, BLUE);
        return;
    }

    drawText(window, "WAITING FOR YOUR FRIEND", 24, 278.0f, LIGHT_TEXT);
    drawText(window, "Your friend has to type this IP:", 17, 312.0f, GRAY_TEXT);
    float y = 350.0f;
    for (const auto& address : m_myAddresses) {
        bool isRadmin = address.rfind("26.", 0) == 0;
        drawText(window, address + (isRadmin ? "   (Radmin VPN)" : ""), 23, y, BLUE);
        y += 32.0f;
    }
    if (m_myAddresses.empty()) drawText(window, "copy it from Radmin VPN", 21, y, BLUE);
}

void OnlineMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    m_time += FRAME_TIME;
    m_entrance.approach(1.0f, 0.16f);
    window.draw(m_title);

    // Панель виїжджає знизу з усім, що на ній: для цього на мить зсуваємо камеру
    const sf::View normalView = window.getView();
    sf::View view = normalView;
    view.move({ 0.0f, -(1.0f - m_entrance.get()) * normalView.getSize().y });
    window.setView(view);
    drawPanel(window, PANEL, ACCENT);

    if (isTyping()) {
        m_hostButton.update(mousePos);
        m_hostButton.draw(window);
        drawText(window, "or join your friend's game", 18, 290.0f, GRAY_TEXT);
        drawAddressBox(window);
        m_joinButton.update(mousePos);
        m_joinButton.draw(window);
        drawText(window, m_message, 18, 510.0f, sf::Color(255, 110, 90));
    }
    else {
        drawWaiting(window);
        m_cancelButton.update(mousePos);
        m_cancelButton.draw(window);
    }

    window.setView(normalView);
    m_backButton.update(mousePos);
    m_backButton.draw(window);
}
