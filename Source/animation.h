#ifndef ANIMATION_H
#define ANIMATION_H

// Дрібні помічники для анімації меню. Оновлювати їх треба раз на кадр

// Число, яке не стрибає до цілі, а плавно до неї під'їжджає
class Smooth {
private:
    float m_value;

public:
    explicit Smooth(float value = 0.0f) : m_value(value) {}

    // speed - яку частку шляху, що лишився, проходимо за один кадр
    void approach(float target, float speed = 0.2f) { m_value += (target - m_value) * speed; }
    void set(float value) { m_value = value; }      // а це якраз стрибок
    float get() const { return m_value; }
};

// Наскільки сильно річ підсвічена мишею: від 0 до 1. Коли миша щойно наїхала, тихо клацає
class Hover {
private:
    Smooth m_light;
    bool m_isHovered = false;

public:
    void update(bool isHovered);
    bool isHovered() const { return m_isHovered; }
    float get() const { return m_light.get(); }
};

#endif // ANIMATION_H
