#pragma once

struct Cube
{
	alignas(32) glm::vec4 	bounds[2];	
	alignas(16) glm::vec4 	color;	
	alignas(8) double    	fuzz;
	alignas(8) double    	refraction_index;
	alignas(4) int 	type;
};

struct Sphere
{
	alignas(16) glm::vec4 	center;
	alignas(16) glm::vec4 	color;	
	alignas(8) double    	radius;
	alignas(8) double    	fuzz;
	alignas(8) double    	refraction_index;
	alignas(4) int 	type;
};

