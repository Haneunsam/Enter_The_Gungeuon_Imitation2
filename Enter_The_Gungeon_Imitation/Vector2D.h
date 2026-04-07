#pragma once
#include <cmath>

class Vector2D {
public:
    float x, y;

    Vector2D(float x = 0.0f, float y = 0.0f) : x(x), y(y) {}

    float Length() const {
        return std::sqrt((x * x) + (y * y));
    }

    // +=, -=, *= 는 내 자신을 변화시키는 게 맞습니다.
    Vector2D& Add(const Vector2D& vec) { x += vec.x; y += vec.y; return *this; }
    Vector2D& Subtract(const Vector2D& vec) { x -= vec.x; y -= vec.y; return *this; }
    Vector2D& Multiply(const float& scalar) { x *= scalar; y *= scalar; return *this; }

    Vector2D& operator+=(const Vector2D& vec) { return this->Add(vec); }
    Vector2D& operator-=(const Vector2D& vec) { return this->Subtract(vec); }
    Vector2D& operator*=(const float& scalar) { return this->Multiply(scalar); }

    // ★ 수정된 부분: +, -, * 는 원본을 건드리지 않고 '새로운 벡터'를 만들어 반환해야 합니다!
    friend Vector2D operator+(const Vector2D& v1, const Vector2D& v2) {
        return Vector2D(v1.x + v2.x, v1.y + v2.y);
    }
    friend Vector2D operator-(const Vector2D& v1, const Vector2D& v2) {
        return Vector2D(v1.x - v2.x, v1.y - v2.y);
    }
    friend Vector2D operator*(const Vector2D& v1, const float& scalar) {
        return Vector2D(v1.x * scalar, v1.y * scalar);
    }

    void Normalize() {
        float l = Length();
        if (l > 0) {
            x /= l;
            y /= l;
        }
    }

    Vector2D Normalized() const {
        float l = Length();
        if (l > 0) {
            return Vector2D(x / l, y / l);
        }
        return Vector2D(0, 0);
    }
};