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
		b.max = Vec3(position.x + halfWidth, position.y + height, position.z + halfWidth);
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
		moveAxis(body, 0, body.velocity.x * dt);
		moveAxis(body, 1, body.velocity.y * dt);
		moveAxis(body, 2, body.velocity.z * dt);

		if (body.position.y < 0.0f)   // ground plane at y = 0
		{
			body.position.y = 0.0f;
			body.velocity.y = 0.0f;
			body.grounded = true;
		}
	}
	void collideCylinder(PlayerBody& body, const Vec3& centre, float radius, float height)
	{
		if (body.position.y >= (centre.y + height)) // check if players is above the trex or the object we are drawing a collision box for
		{
			return;
		}
		Vec3 away = body.position - centre;
		away.y = 0.0f; //only comparing from above
		float distance = away.Length(); //  distance between player and the trex
		float minDistance = radius + body.halfWidth; // min distance the centres are allowed 
		if (distance >= minDistance) // check if its not overlapping
		{
			return;
		}
		if (distance < 0.0001f)
		{
			return;
		}
		float overlap = minDistance - distance;
		body.position = body.position + away.Normalize() * overlap;

	}
private:
	void moveAxis(PlayerBody& body, int axis, float distance)
	{
		if (distance == 0.0f)
		{
			return;
		}
		body.position.v[axis] += distance; // v[0] = x axis v[1] = y axis. in math class 

		for (const AABB& box : colliders)
		{
			AABB playerBox = body.box(); // builds the player collision box
			if (!playerBox.overlaps(box)) // doesnt overlap, check next object's box
			{
				continue;
			}
			// if we  are overlapping
			if (distance > 0)
			{
				body.position.v[axis] -= (playerBox.max.v[axis] - box.min.v[axis] + 0.001f); // fixes issues with collision with apc
			}
			else
			{
				body.position.v[axis] += (box.max.v[axis] - playerBox.min.v[axis] + 0.001f);
			}
			body.velocity.v[axis] = 0.0f;
			if (axis == 1 && distance < 0)
			{
				body.grounded = true; // 
			}
		}
	}

};