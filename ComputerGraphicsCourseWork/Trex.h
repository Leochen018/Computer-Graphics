#pragma once

#include "AnimatedModel.h"
#include "AnimationController.h"
#include "Physics.h"

class TRex
{
public:
	AnimatedModel model;
	AnimationController controller;

	Vec3 position = Vec3(0.0f, 0.0f, 0.0f);
	float angle = 0.0f;               // which way the Trex faces 
	const float walkSpeed = 2.0f;
	const float runSpeed = 8.0f;
	const float turnSpeed = 2.5f;
	const float stopDistance = 4.0f;
	const float radius = 2.0f;   //cylinder collision box 
	const float height = 5.0f;
	const float scale = 0.02f;
	const float modelOffset = (float)M_PI; // the model faces in Z axis so turn it 180 degress
	const float health = 100.0f; // for death state

	void init(Core* core, TextureManager* textures, ShaderManager* shaders);
	void update(float dt, const Vec3& playerPos);
	void collidePlayer(PhysicsWorld& physics, PlayerBody& player);
	void draw(Core* core, Matrix& vp);


private:
	void turnTowards(const Vec3& toPlayer, float dt);
	void moveForward(float distanceToPlayer, float dt);
	Matrix worldMatrix();
};