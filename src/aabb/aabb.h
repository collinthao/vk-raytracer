#pragma once

struct Interval
{
	Interval() = default;

	Interval(const float& a, const float& b)
	{
		min = a;
		max = b;
//		std::cout << "min: " << min << '|' << "max:" << max << '\n';
	};

	Interval(const Interval& a, const Interval& b)
	{
		min = a.min <= b.min ? a.min : b.min;
//		std::cout << "Min: " << min << '\n';
		max = a.max >= b.max ? a.max : b.max;
//		std::cout << "Max: " << max << '\n';
	};
	double min, max;
};

inline std::ostream& operator << (std::ostream& os, const Interval& a)
{
	os << "[ " << a.min << ',' << a.max << "]";

	return os;
}


struct AABB
{
	AABB() = default;
	AABB(Interval x, Interval y, Interval z)
	: x(x), y(y), z(z) {};

	AABB(glm::vec3 a, glm::vec3 b)
	{
		x = (a[0] <= b[0]) ? Interval(a[0], b[0]) : Interval(b[0], a[0]);
		y = (a[1] <= b[1]) ? Interval(a[1], b[1]) : Interval(b[1], a[1]);
		z = (a[2] <= b[2]) ? Interval(a[2], b[2]) : Interval(b[2], a[2]);
	};

	AABB(const AABB& box0, const AABB& box1)
	{
		x = Interval(box0.x, box1.x);
		y = Interval(box0.y, box1.y);
		z = Interval(box0.z, box1.z);
		
		std::cout << "Creating invervals from these boxes: \n";

		std::cout << "Interval: " << x << '\n';
		std::cout << "Interval: " << y << '\n';
		std::cout << "Interval: " << z << '\n';
	};

	Interval axis_interval(int n)
	{
		if (n == 1) return y;
		if (n == 2) return z;

		return x;
	}

	Interval x,y,z;
};
