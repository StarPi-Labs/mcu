#pragma once

#include <array>

namespace Eigen {

class Matrix2f;
class RowVector2f;

class Vector2f {
public:
	Vector2f() : values_{0.0f, 0.0f} {}
	Vector2f(float x, float y) : values_{x, y} {}

	float& operator()(int index) { return values_[index]; }
	float operator()(int index) const { return values_[index]; }
	RowVector2f transpose() const;

	class CommaInitializer {
	public:
		CommaInitializer(Vector2f& value, float first) : value_(value)
		{
			value_(0) = first;
		}
		CommaInitializer& operator,(float next)
		{
			value_(1) = next;
			return *this;
		}
	private:
		Vector2f& value_;
	};
	CommaInitializer operator<<(float first) { return CommaInitializer(*this, first); }

private:
	std::array<float, 2> values_;
};

class Vector3f {
public:
	Vector3f() : values_{0.0f, 0.0f, 0.0f} {}
	float& operator()(int index) { return values_[index]; }
	float operator()(int index) const { return values_[index]; }

	class CommaInitializer {
	public:
		CommaInitializer(Vector3f& value, float first) : value_(value), index_(1)
		{
			value_(0) = first;
		}
		CommaInitializer& operator,(float next)
		{
			value_(index_++) = next;
			return *this;
		}
	private:
		Vector3f& value_;
		int index_;
	};
	CommaInitializer operator<<(float first) { return CommaInitializer(*this, first); }

private:
	std::array<float, 3> values_;
};

class Matrix2f {
public:
	Matrix2f() : values_{0.0f, 0.0f, 0.0f, 0.0f} {}

	static Matrix2f Identity()
	{
		Matrix2f result;
		result(0, 0) = 1.0f;
		result(1, 1) = 1.0f;
		return result;
	}

	float& operator()(int row, int col) { return values_[row * 2 + col]; }
	float operator()(int row, int col) const { return values_[row * 2 + col]; }

	class CommaInitializer {
	public:
		CommaInitializer(Matrix2f& value, float first) : value_(value), index_(0)
		{
			value_(0, 0) = first;
		}
		CommaInitializer& operator,(float next)
		{
			index_++;
			value_(index_ / 2, index_ % 2) = next;
			return *this;
		}
	private:
		Matrix2f& value_;
		int index_;
	};
	CommaInitializer operator<<(float first) { return CommaInitializer(*this, first); }

	Matrix2f transpose() const
	{
		Matrix2f result;
		result(0, 0) = (*this)(0, 0);
		result(0, 1) = (*this)(1, 0);
		result(1, 0) = (*this)(0, 1);
		result(1, 1) = (*this)(1, 1);
		return result;
	}

private:
	std::array<float, 4> values_;
};

class RowVector2f {
public:
	RowVector2f() : values_{0.0f, 0.0f} {}
	float& operator()(int, int col) { return values_[col]; }
	float operator()(int, int col) const { return values_[col]; }

	class CommaInitializer {
	public:
		CommaInitializer(RowVector2f& value, float first) : value_(value), index_(0)
		{
			value_(0, 0) = first;
		}
		CommaInitializer& operator,(float next)
		{
			value_(0, ++index_) = next;
			return *this;
		}
	private:
		RowVector2f& value_;
		int index_;
	};
	CommaInitializer operator<<(float first) { return CommaInitializer(*this, first); }

	Vector2f transpose() const
	{
		return Vector2f(values_[0], values_[1]);
	}

private:
	std::array<float, 2> values_;
};

inline Matrix2f operator+(const Matrix2f& lhs, const Matrix2f& rhs)
{
	Matrix2f result;
	for (int row = 0; row < 2; row++) {
		for (int col = 0; col < 2; col++) {
			result(row, col) = lhs(row, col) + rhs(row, col);
		}
	}
	return result;
}

inline Matrix2f operator-(const Matrix2f& lhs, const Matrix2f& rhs)
{
	Matrix2f result;
	for (int row = 0; row < 2; row++) {
		for (int col = 0; col < 2; col++) {
			result(row, col) = lhs(row, col) - rhs(row, col);
		}
	}
	return result;
}

inline Matrix2f operator*(const Matrix2f& lhs, const Matrix2f& rhs)
{
	Matrix2f result;
	for (int row = 0; row < 2; row++) {
		for (int col = 0; col < 2; col++) {
			result(row, col) = lhs(row, 0) * rhs(0, col)
			                 + lhs(row, 1) * rhs(1, col);
		}
	}
	return result;
}

inline Matrix2f operator*(const Matrix2f& lhs, float rhs)
{
	Matrix2f result;
	for (int row = 0; row < 2; row++) {
		for (int col = 0; col < 2; col++) {
			result(row, col) = lhs(row, col) * rhs;
		}
	}
	return result;
}

inline Matrix2f operator*(float lhs, const Matrix2f& rhs)
{
	return rhs * lhs;
}

inline Vector2f operator*(const Matrix2f& lhs, const Vector2f& rhs)
{
	return Vector2f(lhs(0, 0) * rhs(0) + lhs(0, 1) * rhs(1),
	                lhs(1, 0) * rhs(0) + lhs(1, 1) * rhs(1));
}

inline Matrix2f operator*(const Vector2f& lhs, const RowVector2f& rhs)
{
	Matrix2f result;
	result(0, 0) = lhs(0) * rhs(0, 0);
	result(0, 1) = lhs(0) * rhs(0, 1);
	result(1, 0) = lhs(1) * rhs(0, 0);
	result(1, 1) = lhs(1) * rhs(0, 1);
	return result;
}

inline Vector2f operator+(const Vector2f& lhs, const Vector2f& rhs)
{
	return Vector2f(lhs(0) + rhs(0), lhs(1) + rhs(1));
}

inline Vector2f operator-(const Vector2f& lhs, const Vector2f& rhs)
{
	return Vector2f(lhs(0) - rhs(0), lhs(1) - rhs(1));
}

inline Vector2f operator*(const Vector2f& lhs, float rhs)
{
	return Vector2f(lhs(0) * rhs, lhs(1) * rhs);
}

inline Vector2f operator*(float lhs, const Vector2f& rhs)
{
	return rhs * lhs;
}

inline Vector2f operator/(const Vector2f& lhs, float rhs)
{
	return Vector2f(lhs(0) / rhs, lhs(1) / rhs);
}

inline RowVector2f operator*(const RowVector2f& lhs, const Matrix2f& rhs)
{
	RowVector2f result;
	result(0, 0) = lhs(0, 0) * rhs(0, 0) + lhs(0, 1) * rhs(1, 0);
	result(0, 1) = lhs(0, 0) * rhs(0, 1) + lhs(0, 1) * rhs(1, 1);
	return result;
}

inline float operator*(const RowVector2f& lhs, const Vector2f& rhs)
{
	return lhs(0, 0) * rhs(0) + lhs(0, 1) * rhs(1);
}

inline RowVector2f Vector2f::transpose() const
{
	RowVector2f result;
	result(0, 0) = (*this)(0);
	result(0, 1) = (*this)(1);
	return result;
}

}
