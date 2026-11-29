#pragma once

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
	 glm::vec4 	center;
	 glm::vec4 	color;	
	double    	radius;
	double    	fuzz;
	double    	refraction_index;
	int 	type;
};

struct alignas(16) Triangle
{
	glm::vec4 p[3];
	glm::vec4 	color;	
	double    	fuzz;
	double    	refraction_index;
	int 	type;
};
