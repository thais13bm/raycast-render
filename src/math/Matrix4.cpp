#include "Matrix4.h"
#include "Ray.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>


namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float degreesToRadians = pi / 180.0f;
}

// construtor padrão: matriz identidade
Matrix4::Matrix4()
    : values_{1.0f, 0.0f, 0.0f, 0.0f,
              0.0f, 1.0f, 0.0f, 0.0f,
              0.0f, 0.0f, 1.0f, 0.0f,
              0.0f, 0.0f, 0.0f, 1.0f} {}

// construtor com valores fornecidos
Matrix4::Matrix4(std::array<float, 16> values)
    : values_(values) {}

Matrix4 Matrix4::translation(float x, float y, float z) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        throw std::invalid_argument("Translation values must be finite.");
    }
    Matrix4 result;
    result(0, 3) = x;
    result(1, 3) = y;
    result(2, 3) = z;
    return result;
}

Matrix4 Matrix4::scale(float x, float y, float z) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        throw std::invalid_argument("Scale values must be finite.");
    }
    Matrix4 result;
    result(0, 0) = x;
    result(1, 1) = y;
    result(2, 2) = z;
    return result;
}

Matrix4 Matrix4::mirrorRelativeToPlane(const Vector3& pointOnPlane,
                                      const Vector3& planeNormal) {
    const float normalLength = std::hypot(
        planeNormal.x, planeNormal.y, planeNormal.z);
    if (!std::isfinite(normalLength) || normalLength < 1.0e-8f) {
        throw std::invalid_argument(
            "Plane normal must be finite and non-zero.");
    }

    const Vector3 normal = planeNormal / normalLength;
    Matrix4 householder;
    const float components[] = {normal.x, normal.y, normal.z};
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            householder(row, column) -=
                2.0f * components[row] * components[column];
        }
    }

    const Matrix4 toPlaneOrigin = translation(
        -pointOnPlane.x, -pointOnPlane.y, -pointOnPlane.z);
    const Matrix4 fromPlaneOrigin = translation(
        pointOnPlane.x, pointOnPlane.y, pointOnPlane.z);
    return fromPlaneOrigin * householder * toPlaneOrigin;
}

Matrix4 Matrix4::rotationX(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Rotation angle must be finite.");
    }
    const float angle = degrees * degreesToRadians;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    Matrix4 result;
    result(1, 1) = cosine;
    result(1, 2) = -sine;
    result(2, 1) = sine;
    result(2, 2) = cosine;
    return result;
}

Matrix4 Matrix4::rotationY(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Rotation angle must be finite.");
    }
    const float angle = degrees * degreesToRadians;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    Matrix4 result;
    result(0, 0) = cosine;
    result(0, 2) = sine;
    result(2, 0) = -sine;
    result(2, 2) = cosine;
    return result;
}

Matrix4 Matrix4::rotationZ(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Rotation angle must be finite.");
    }
    const float angle = degrees * degreesToRadians;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    Matrix4 result;
    result(0, 0) = cosine;
    result(0, 1) = -sine;
    result(1, 0) = sine;
    result(1, 1) = cosine;
    return result;
}

Matrix4 Matrix4::shearX(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Shear angle must be finite.");
    }
    Matrix4 result;
    result(0, 1) = std::tan(degrees * degreesToRadians);
    return result;
}

Matrix4 Matrix4::shearY(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Shear angle must be finite.");
    }
    Matrix4 result;
    result(1, 0) = std::tan(degrees * degreesToRadians);
    return result;
}

Matrix4 Matrix4::shearZ(float degrees) {
    if (!std::isfinite(degrees)) {
        throw std::invalid_argument("Shear angle must be finite.");
    }
    Matrix4 result;
    result(2, 1) = std::tan(degrees * degreesToRadians);
    return result;
}

Matrix4 Matrix4::rotationXYZ(const Vector3& degrees) {
    return rotationZ(degrees.z) * rotationY(degrees.y) *
           rotationX(degrees.x);
}

Matrix4 Matrix4::rotationAroundAxis(const Ray& axis, float degrees) {
    const float length = std::hypot(
        axis.direction.x, axis.direction.y, axis.direction.z);
    if (!std::isfinite(length) || length < 1.0e-8f) {
        throw std::invalid_argument("Axis direction must be finite and non-zero.");
    }

    const Vector3 k = axis.direction / length;

    Vector3 reference;
    if (std::abs(k.x) <= std::abs(k.y) &&
        std::abs(k.x) <= std::abs(k.z)) {
        reference = {1.0f, 0.0f, 0.0f};
    } else if (std::abs(k.y) <= std::abs(k.z)) {
        reference = {0.0f, 1.0f, 0.0f};
    } else {
        reference = {0.0f, 0.0f, 1.0f};
    }

    const Vector3 i = reference.cross(k).normalized();
    const Vector3 j = k.cross(i).normalized();

    const Matrix4 worldToCamera(std::array<float, 16>{
        i.x, i.y, i.z, 0.0f,
        j.x, j.y, j.z, 0.0f,
        k.x, k.y, k.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    });

    const Matrix4 cameraToWorld(std::array<float, 16>{
        i.x, j.x, k.x, 0.0f,
        i.y, j.y, k.y, 0.0f,
        i.z, j.z, k.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    });

    const Matrix4 toOrigin = translation(
        -axis.origin.x, -axis.origin.y, -axis.origin.z);
    const Matrix4 fromOrigin = translation(
        axis.origin.x, axis.origin.y, axis.origin.z);

    return fromOrigin * cameraToWorld * rotationZ(degrees) *
           worldToCamera * toOrigin;
}

float& Matrix4::operator()(std::size_t row, std::size_t column) {
    if (row >= 4 || column >= 4) {
        throw std::out_of_range("Matrix4 index out of range.");
    }
    return values_[row * 4 + column];
}

const float& Matrix4::operator()(std::size_t row,
                                 std::size_t column) const {
    if (row >= 4 || column >= 4) {
        throw std::out_of_range("Matrix4 index out of range.");
    }
    return values_[row * 4 + column];
}

Matrix4 Matrix4::operator*(const Matrix4& other) const {
    Matrix4 result(std::array<float, 16>{});
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            for (std::size_t inner = 0; inner < 4; ++inner) {
                result(row, column) +=
                    (*this)(row, inner) * other(inner, column);
            }
        }
    }
    return result;
}

Vector3 Matrix4::transformPoint(const Vector3& point,
                               const Matrix4& translation,
                               const Matrix4& rotation,
                               const Matrix4& shear,
                               const Matrix4& scale) {
    return (translation * rotation * shear * scale).multiplyPoint(point);
}

Vector3 Matrix4::transformPoint(const Vector3& point,
                               const Matrix4& translation,
                               const Matrix4& rotation,
                               const Matrix4& scale) {
    return transformPoint(point,translation,rotation,Matrix4(),scale);
}

Vector3 Matrix4::multiplyPoint(const Vector3& point) const {
    const float x = (*this)(0, 0) * point.x +
                    (*this)(0, 1) * point.y +
                    (*this)(0, 2) * point.z + (*this)(0, 3);
    const float y = (*this)(1, 0) * point.x +
                    (*this)(1, 1) * point.y +
                    (*this)(1, 2) * point.z + (*this)(1, 3);
    const float z = (*this)(2, 0) * point.x +
                    (*this)(2, 1) * point.y +
                    (*this)(2, 2) * point.z + (*this)(2, 3);
    const float w = (*this)(3, 0) * point.x +
                    (*this)(3, 1) * point.y +
                    (*this)(3, 2) * point.z + (*this)(3, 3);

    if (w == 0.0f) {
        throw std::domain_error(
            "Cannot transform a point with a homogeneous coordinate of zero.");
    }
    return {x / w, y / w, z / w};
}

Vector3 Matrix4::transformDirection(const Vector3& direction) const {
    return {
        (*this)(0, 0) * direction.x +
            (*this)(0, 1) * direction.y +
            (*this)(0, 2) * direction.z,
        (*this)(1, 0) * direction.x +
            (*this)(1, 1) * direction.y +
            (*this)(1, 2) * direction.z,
        (*this)(2, 0) * direction.x +
            (*this)(2, 1) * direction.y +
            (*this)(2, 2) * direction.z
    };
}



// Rotacao de um vetor "from" para um vetor "to" usando o metodo de quaternion.
Matrix4 Matrix4::rotationFromTo(const Vector3& from, const Vector3& to) {
    const float fromLength = std::hypot(from.x, from.y, from.z);
    const float toLength = std::hypot(to.x, to.y, to.z);
    if (!std::isfinite(fromLength) || !std::isfinite(toLength) ||
        fromLength < 1.0e-8f || toLength < 1.0e-8f) {
        throw std::invalid_argument(
            "Rotation vectors must be finite and non-zero.");
    }

    const Vector3 normalizedFrom = from / fromLength;
    const Vector3 normalizedTo = to / toLength;
    const float cosine = std::clamp(
        normalizedFrom.dot(normalizedTo), -1.0f, 1.0f);
    Vector3 quaternionVector;
    float quaternionW;
    if (cosine < -1.0f + 1.0e-6f) {
        Vector3 basis;
        if (std::abs(normalizedFrom.x) <= std::abs(normalizedFrom.y) &&
            std::abs(normalizedFrom.x) <= std::abs(normalizedFrom.z)) {
            basis = {1.0f, 0.0f, 0.0f};
        } else if (std::abs(normalizedFrom.y) <=
                   std::abs(normalizedFrom.z)) {
            basis = {0.0f, 1.0f, 0.0f};
        } else {
            basis = {0.0f, 0.0f, 1.0f};
        }
        quaternionVector = normalizedFrom.cross(basis).normalized();
        quaternionW = 0.0f;
    } else {
        quaternionW = 1.0f + cosine;
        quaternionVector = normalizedFrom.cross(normalizedTo);
        const float quaternionLength = std::sqrt(
            quaternionW * quaternionW +
            quaternionVector.x * quaternionVector.x +
            quaternionVector.y * quaternionVector.y +
            quaternionVector.z * quaternionVector.z);
        quaternionW /= quaternionLength;
        quaternionVector = quaternionVector / quaternionLength;
    }

    const float x = quaternionVector.x;
    const float y = quaternionVector.y;
    const float z = quaternionVector.z;
    const float w = quaternionW;
    Matrix4 result;
    result(0, 0) = 1.0f - 2.0f * (y * y + z * z);
    result(0, 1) = 2.0f * (x * y - z * w);
    result(0, 2) = 2.0f * (x * z + y * w);
    result(1, 0) = 2.0f * (x * y + z * w);
    result(1, 1) = 1.0f - 2.0f * (x * x + z * z);
    result(1, 2) = 2.0f * (y * z - x * w);
    result(2, 0) = 2.0f * (x * z - y * w);
    result(2, 1) = 2.0f * (y * z + x * w);
    result(2, 2) = 1.0f - 2.0f * (x * x + y * y);
    return result;
}
