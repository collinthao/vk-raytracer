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

	hittable(glm::vec4 c, glm::vec4 color, double radius, double fuzz, double ri, double mt, double ot)
	: bbox(c - glm::vec4(glm::vec3(radius), 0.), c + glm::vec4(glm::vec3(radius), 0.)), centerStart(c), centerEnd(c), color(color),
	radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt), object_type(ot) 
	{};

	hittable(glm::vec4 c1, glm::vec4 c2, glm::vec4 color, double radius, double fuzz, double ri, double mt, double ot)
	: centerStart(c1), centerEnd(c1), color(color), radius(radius), fuzz(fuzz), refraction_index(ri), mat_type(mt),
	object_type(ot)
	{
		glm::vec3 rvec3 = glm::vec3(radius);
		glm::vec3 t0vec = glm::vec3(centerStart);
		glm::vec3 t1vec = glm::vec3(centerStart) + (glm::vec3(centerEnd));
		
		AABB box1(t0vec - rvec3, t0vec + rvec3);
		AABB box2(t1vec - rvec3, t1vec + rvec3);
		bbox = AABB(box1, box2);
	};

	AABB 		bbox;
	glm::vec4 	centerStart = glm::vec4(0.f);
	glm::vec4 	centerEnd = glm::vec4(0.f);
	glm::vec4 	color = glm::vec4(0.f);	
	double    	radius = 1.;
	double    	fuzz = 0.;
	double    	refraction_index = 0.;
	int 		mat_type  = 0;
	int 		object_type = 0;
	int 		left_index  = 0;
	int 		right_index = 0;
};
