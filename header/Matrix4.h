#pragma once

#include "Vector3.h"
#include "Ray.h"
#include <array>
#include <cstddef>

class Matrix4 {
public:
    Matrix4();
    // Values are stored in row-major order.
    explicit Matrix4(std::array<float, 16> values);

    static Matrix4 translation(float x, float y, float z);
    static Matrix4 scale(float x, float y, float z);
    static Matrix4 rotationX(float degrees);
    static Matrix4 rotationY(float degrees);
    static Matrix4 rotationZ(float degrees);
    // Applies x += y*tan(angle), y += z*tan(angle), and z += x*tan(angle).
    static Matrix4 shearX(float degrees);
    static Matrix4 shearY(float degrees);
    static Matrix4 shearZ(float degrees);

    static Matrix4 mirrorRelativeToPlane(const Vector3& pointOnPlane, const Vector3& planeNormal);

    // Applies X, then Y, then Z to column vectors.
    static Matrix4 rotationXYZ(const Vector3& degrees);
    static Matrix4 rotationAroundAxis(const Ray& axis, float degrees);
    static Matrix4 rotationFromTo(const Vector3& from, const Vector3& to);

    float& operator()(std::size_t row, std::size_t column);
    const float& operator()(std::size_t row, std::size_t column) const;

    Matrix4 operator*(const Matrix4& other) const;

    // Applies T * R * H * S to a point.
    static Vector3 transformPoint(const Vector3& point,
                                  const Matrix4& translation,
                                  const Matrix4& rotation,
                                  const Matrix4& shear,
                                  const Matrix4& scale);
    // Applies T * R * S to a point without shear.
    static Vector3 transformPoint(const Vector3& point,
                                  const Matrix4& translation,
                                  const Matrix4& rotation,
                                  const Matrix4& scale);
    // Applies the matrix to (x, y, z, 1), including translation and perspective divide.
    Vector3 multiplyPoint(const Vector3& point) const;
    // Applies the matrix to (x, y, z, 0), excluding translation.
    Vector3 transformDirection(const Vector3& direction) const;

private:
    std::array<float, 16> values_;
};
