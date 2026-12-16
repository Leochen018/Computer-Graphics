#pragma once
#include "Math.h"
#include <vector>
#include <cfloat>

//collision by adding an invisible box/cyclinder and check if the player overlaps it
struct AABB
{
	Vec3 min;
	Vec3 max;

	//check if the boxes overlap on all three axis
	bool overlaps(const AABB& other) const
	{
		if (min.x < other.max.x && max.x > other.min.x &&
			min.y < other.max.y && max.y > other.min.y &&
			min.z < other.max.z && max.z > other.min.z)
		{
			return true;
		}
		return false;
	}
	static AABB transformed(const Vec3& localMin, const Vec3& localMax, const Matrix& world)
	{
		AABB result;
		result.min = Vec3(FLT_MAX, FLT_MAX, FLT_MAX);
		result.max = Vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		for (int i = 0; i < 8; i++)   // the 8 corners of the box
		{
			Vec3 corner((i & 1) ? localMax.x : localMin.x,
				(i & 2) ? localMax.y : localMin.y,
				(i & 4) ? localMax.z : localMin.z);
			Vec3 p = world.MulPoint(corner);
			result.min = Vec3(fminf(result.min.x, p.x), fminf(result.min.y, p.y), fminf(result.min.z, p.z));
			result.max = Vec3(fmaxf(result.max.x, p.x), fmaxf(result.max.y, p.y), fmaxf(result.max.z, p.z));
		}
		return result;
	}
	
};
struct PlayerBody
{
	Vec3 position; // bottom of the player 
	Vec3 velocity;
	//box size
	float halfWidth = 0.5f;
	float height = 2.2f;
	bool grounded = false;

	AABB box() const
	{
		AABB b;
		b.min = Vec3(position.x - halfWidth, position.y, position.z - halfWidth);
		b.max = Vec3(position.x + halfWidth, position.y, position.z + halfWidth);
		return b;
	}
};

class PhysicsWorld
{
public:
	std::vector<AABB> colliders; //holds the collision boxes of all the objects in the scene
	float gravity = -20.0f;
	float jumpSpeed = 7.0f;

	void addBox(const AABB& box)
	{
		colliders.push_back(box);
	}
	void move(PlayerBody& body, const Vec3& moveDirection, float speed, bool jump, float dt)
	{
		body.velocity.x = moveDirection.x * speed;
		body.velocity.y = body.velocity.y + (gravity * dt);
		body.velocity.z = moveDirection.z * speed;
		if (jump && body.grounded)
		{
			body.velocity.y = jumpSpeed;
		}
		body.grounded = false;
		moveAxis();
	}
private:
	void moveAxis(PlayerBody& body, int axis, float amount)
	{
		body.position.v[axis] += amount; // v[0] = x axis v[1] = y axis. in math class 

		for (const AABB& box : colliders)
		{
			AABB playerBox = body.box(); // builds the player collision box
		}
	}

};