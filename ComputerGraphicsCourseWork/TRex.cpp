#include "Trex.h"

void TRex::init(Core* core, TextureManager* textures, ShaderManager* shaders)
{
	model.init(core, "../Models/TRex/TRex.gem", textures, shaders);
	controller.init(&model.animation);
	controller.names = AnimationNames::TRex();
}
void TRex::update(float dt, const Vec3& playerPos)
{
	// distance from Trex to player for the trex animation
	Vec3 toPlayer = playerPos - position;
	toPlayer.y = 0.0f;
	float distanceToPlayer = toPlayer.Length();

	// statemachine picks the state based on distance and health
	controller.update(dt, distanceToPlayer, health);

	AnimState state = controller.state;
	if ((state == AnimState::Walk || state == AnimState::Run ||
		state == AnimState::Roar || state == AnimState::Attack) &&
		distanceToPlayer > 0.01f)
	{
		turnTowards(toPlayer, dt);
	}
	moveForward(distanceToPlayer, dt);
}

void TRex::turnTowards(const Vec3& toPlayer, float dt)
{
	float targetAngle = atan2f(toPlayer.x, toPlayer.z); // angle point to player
	float diff = targetAngle - angle;

	// shortest way to turn round
	while (diff > (float)M_PI)
	{
		diff -= 2.0f * (float)M_PI;
	}
	while (diff < -(float)M_PI)
	{
		diff += 2.0f * (float)M_PI;
	}
	float maxTurn = turnSpeed * dt;
	if (diff > maxTurn)
	{
		diff = maxTurn;
	}
	if (diff < -maxTurn)
	{
		diff = -maxTurn;
	}
	angle += diff;

}
void TRex::moveForward(float distanceToPlayer, float dt)
{
	float speed = 0.0f;
	if (controller.state == AnimState::Walk)
	{
		speed = walkSpeed;
	}
	if (controller.state == AnimState::Run)
	{
		speed = runSpeed;
	}
	if (distanceToPlayer > stopDistance)
	{
		Vec3 forward(sinf(angle), 0.0f, cosf(angle));
		position = position + forward * (speed * dt);
	}
}
void TRex::collidePlayer(PhysicsWorld& physics, PlayerBody& player)
{
	physics.collideCylinder(player, position, radius, height);
}

Matrix TRex::worldMatrix()
{
	return Matrix::Translate(position.x, position.y, position.z) *
		Matrix::RotateY(angle + modelOffset) *
		Matrix::Scale(scale, scale, scale);
}

void TRex::draw(Core* core, Matrix& vp)
{
	Matrix w = worldMatrix();
	model.draw(core, w, vp, &controller.instance);
}