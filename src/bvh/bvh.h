#pragma once

#include "../aabb/aabb.h"
#include "../primitive/primitive.h"
#include <memory>
#include <vector>
#include <algorithm>

std::vector<hittable> flat_tree{};

class bvh_node;

<<<<<<< HEAD
hittable make_generic_hittable(hittable node);
void flatten_tree(bvh_node node);
int depth = 2;
=======
int append_node(const std::shared_ptr<hittable>& child);
void flatten_tree(bvh_node node);
>>>>>>> bugfix/bvh

class bvh_node : public hittable
{
	public:
		bvh_node(std::vector<std::shared_ptr<hittable>> list) : bvh_node(list, 0, list.size())
		{};

	bvh_node(std::vector<std::shared_ptr<hittable>>& objects, size_t start, size_t end)
	{
		std::random_device dev;
		std::mt19937 rng(dev());
		std::uniform_int_distribution<> random_int(0, 2);

		int axis = random_int(rng);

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

		bbox = AABB(left->bbox, right->bbox);
	};

	private:
<<<<<<< HEAD
		friend hittable make_generic_hittable(bvh_node node);
		friend void flatten_tree(bvh_node node);
=======
		friend void flatten_tree(bvh_node node);
		friend int append_node(const std::shared_ptr<hittable>& child);
>>>>>>> bugfix/bvh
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

<<<<<<< HEAD
hittable make_generic_hittable(hittable node)
{
	hittable h;
	h.bbox = node.bbox;
	h.left_index = node.left_index;
	h.right_index = node.right_index;
	return h;
};

void flatten_tree(bvh_node node)
{
	if (node.left->object_type == 0 && node.right->object_type == 0)
	{
		hittable node_left = *node.left;
		hittable node_right= *node.right;

		node_left.left_index = ++depth;
		node_left.right_index = ++depth;

		node_right.left_index = ++depth;
		node_right.right_index = ++depth;

		flat_tree.push_back(make_generic_hittable(node_left));
		flat_tree.push_back(make_generic_hittable(node_right));

		std::shared_ptr<bvh_node> left =  std::static_pointer_cast<bvh_node>(node.left);
		std::shared_ptr<bvh_node> right = std::static_pointer_cast<bvh_node>(node.right);

		flatten_tree(*left);
		flatten_tree(*right);
	}
	else
	{
		hittable node_left = *node.left;
		hittable node_right= *node.right;
		
		node_left.left_index = 0;
		node_left.right_index = 0;

		node_right.left_index = 0;
		node_right.right_index = 0;


		flat_tree.push_back(node_left);
		flat_tree.push_back(node_right);
	};	
};
=======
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
>>>>>>> bugfix/bvh
