#pragma once

#include "../aabb/aabb.h"
#include "../primitive/primitive.h"
#include <memory>
#include <vector>
#include <algorithm>

std::vector<hittable> flat_tree{};

class bvh_node;

int append_node(const std::shared_ptr<hittable>& child);
void flatten_tree(bvh_node node);

class bvh_node : public hittable
{
	public:
		bvh_node(std::vector<std::shared_ptr<hittable>> list) : bvh_node(list, 0, list.size())
		{};

	bvh_node(std::vector<std::shared_ptr<hittable>>& objects, size_t start, size_t end)
	{
		bbox = aabb_empty;

		for (size_t object_index = start; object_index < end; object_index++)
		{
			bbox = AABB(bbox, objects[object_index]->bbox);
		};
	
		int axis = bbox.longest_axis();
		
		auto comparator = (axis == 0) ? box_x_compare 
				: (axis == 1) ? box_y_compare 
					      : box_z_compare;
		size_t object_span = end - start;
	
		if (object_span == 1)
		{
			left = right = objects[start];

		}
		else if (object_span == 2)
		{
			left 	= objects[start];
			right 	= objects[start + 1];

		}
		else
		{
			std::sort(std::begin(objects) + start, std::begin(objects) + end, comparator);
			
			auto mid = start + object_span/2;
			left  	 = std::make_shared<bvh_node>(objects, start, mid);
			right 	 = std::make_shared<bvh_node>(objects, mid, end);
		};	
	};

	private:
		friend void flatten_tree(bvh_node node);
		friend int append_node(const std::shared_ptr<hittable>& child);

		std::shared_ptr<hittable> left;
		std::shared_ptr<hittable> right;

		static bool box_compare(const std::shared_ptr<hittable> a, const std::shared_ptr<hittable> b, int axis_index)
		{
			auto a_axis_interval = a->bbox.axis_interval(axis_index);
			auto b_axis_interval = b->bbox.axis_interval(axis_index);
			
			return a_axis_interval.min < b_axis_interval.min;
		};

		static bool box_x_compare(const std::shared_ptr<hittable> a, const std::shared_ptr<hittable> b)
		{
			return box_compare(a, b, 0);
		};

		static bool box_y_compare(const std::shared_ptr<hittable> a, const std::shared_ptr<hittable> b)
		{
			return box_compare(a, b, 1);
		};

		static bool box_z_compare(const std::shared_ptr<hittable> a, const std::shared_ptr<hittable> b)
		{
			return box_compare(a, b, 2);
		};


};

int append_node(const std::shared_ptr<hittable>& child) 
{
	int index = static_cast<int>(flat_tree.size());

	flat_tree.push_back(*child);

	if (child->object_type == 0)
	{
		auto child_node = std::static_pointer_cast<bvh_node>(child);

		int left_index =  append_node(child_node->left);
		int right_index = append_node(child_node->right);

		flat_tree[index].left_index = left_index;
		flat_tree[index].right_index = right_index;
	}
	else
	{
		flat_tree[index].left_index = 0;
		flat_tree[index].right_index = 0;
	}

	return index;
 };


void flatten_tree(bvh_node node)
{
    flat_tree.clear();

    flat_tree.push_back(static_cast<hittable&>(node));

    int left_index = append_node(node.left);
    int right_index = append_node(node.right);

    flat_tree[0].left_index = left_index;
    flat_tree[0].right_index = right_index;
}
