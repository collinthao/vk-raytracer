#pragma once
#include "../aabb/aabb.h"

struct alignas(16) Cube
{
	glm::vec4 	bounds[2];	
	glm::vec4 	color;	
	double    	fuzz;
	double    	refraction_index;
	int 	type;
};

struct alignas(16) Sphere
{
	AABB 		bbox;
	glm::vec4 	centerStart;
	glm::vec4 	centerEnd = glm::vec4(0.);
	glm::vec4 	color;	
	double    	radius;
	double    	fuzz;
	double    	refraction_index;
	int 	type;
};

struct alignas(16) Triangle
{
	glm::vec4 p[3];
	glm::vec4 	normal[3];	
	glm::vec4 	color;	
	double    	fuzz;
	double    	refraction_index;
	int 	type;
	bool 	hasNormals;
};

struct alignas(16) hittable
{
	hittable() = default;	

	// QUAD CONSTRUCTOR
	hittable(const glm::vec4& q, const glm::vec4& u, const glm::vec4& v, const glm::vec4& color, double fuzz, double ri, double mt, double ot, bool hasTexture = false)
	: q(q), u(u), v(v), color(color),
	radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt), object_type(ot), hasTexture(hasTexture) 
	{
		auto n = glm::cross(glm::vec3(u), glm::vec3(v));
		
		normal[0] = glm::vec4(glm::normalize(n), 1.);		

		d = glm::dot(normal[0], q);		

		w = glm::vec4(n/glm::dot(n,n), 1.);

		auto bbox_diagonal1 = AABB(q, q+u+v);
		auto bbox_diagonal2 = AABB(q + u, q+v);
		bbox = AABB(bbox_diagonal1, bbox_diagonal2);
	};

	hittable(glm::vec4 c, glm::vec4 color, double radius, double fuzz, double ri, double mt, double ot, bool hasTexture = false)
	: bbox(c - glm::vec4(glm::vec3(radius), 0.), c + glm::vec4(glm::vec3(radius), 0.)), centerStart(c), centerEnd(c), color(color),
	radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt), object_type(ot), hasTexture(hasTexture) 
	{
		p[0] = glm::vec4(0.f);
		p[1] = glm::vec4(0.f);
		p[2] = glm::vec4(0.f);

		normal[0] = glm::vec4(0.f);
		normal[1] = glm::vec4(0.f);
		normal[2] = glm::vec4(0.f);
	};

	hittable(glm::vec4 pt[3], glm::vec4 nm[3], glm::vec4 color, double radius, double fuzz, double ri, double mt, double ot, bool hasNormals, bool hasTexture = false)
	: color(color), radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt), object_type(ot), hasTexture(hasTexture)
	{
		p[0] = pt[0];
		p[1] = pt[1];
		p[2] = pt[2];

		normal[0] = nm[0];
		normal[1] = nm[1];
		normal[2] = nm[2];
		
		float minx = INFINITY;
		float miny = INFINITY;
		float minz = INFINITY;

		minx = std::min(minx, p[0].x);
		minx = std::min(minx, p[1].x);
		minx = std::min(minx, p[2].x);

		miny = std::min(miny, p[0].y);
		miny = std::min(miny, p[1].y);
		miny = std::min(miny, p[2].y);

		minz = std::min(minz, p[0].z);
		minz = std::min(minz, p[1].z);
		minz = std::min(minz, p[2].z);

		float maxx = -INFINITY;
		float maxy = -INFINITY;
		float maxz = -INFINITY;

		maxx = std::max(maxx, p[0].x);
		maxx = std::max(maxx, p[1].x);
		maxx = std::max(maxx, p[2].x);
		
		maxy = std::max(maxy, p[0].y);
		maxy = std::max(maxy, p[1].y);
		maxy = std::max(maxy, p[2].y);

		maxz = std::max(maxz, p[0].z);
		maxz = std::max(maxz, p[1].z);
		maxz = std::max(maxz, p[2].z);

		Interval x{minx, maxx};
		Interval y{miny, maxy};
		Interval z{minz, maxz};

		bbox = AABB{x,y,z};
	};

	hittable(glm::vec4 c1, glm::vec4 c2, glm::vec4 color, double radius, double fuzz, double ri, double mt, double ot, bool hasTexture = false)
	: centerStart(c1), centerEnd(c2), color(color), radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt),
	object_type(ot), hasTexture(hasTexture)
	{
		glm::vec3 rvec3 = glm::vec3(radius);
		glm::vec3 t0vec = glm::vec3(centerStart);
		glm::vec3 t1vec = glm::vec3(centerStart) + (glm::vec3(centerEnd));
		
		AABB box1(t0vec - rvec3, t0vec + rvec3);
		AABB box2(t1vec - rvec3, t1vec + rvec3);
		bbox = AABB(box1, box2);
		
		p[0] = glm::vec4(0.f);
		p[1] = glm::vec4(0.f);
		p[2] = glm::vec4(0.f);

		normal[0] = glm::vec4(0.f);
		normal[1] = glm::vec4(0.f);
		normal[2] = glm::vec4(0.f);
	};

	AABB 		bbox;
	glm::vec4 	p[3];
	glm::vec4 	normal[3];	
	glm::vec4 	q 			= glm::vec4(0.f);
	glm::vec4 	u 			= glm::vec4(0.f);
	glm::vec4 	v 			= glm::vec4(0.f);
	glm::vec4 	w 			= glm::vec4(0.f);
	glm::vec4 	centerStart 		= glm::vec4(0.f);
	glm::vec4 	centerEnd 		= glm::vec4(0.f);
	glm::vec4 	color 			= glm::vec4(0.f);	
	double    	radius 			= 1.;
	double    	fuzz 			= 0.;
	double    	refraction_index 	= 0.;
	double    	d			= 0.;
	int 		mat_type  		= 0;
	int 		object_type 		= 0;
	int 		left_index  		= 0;
	int 		right_index 		= 0;
	uint 		hasNormals 		= false;
	uint 		hasTexture 		= false;
};
