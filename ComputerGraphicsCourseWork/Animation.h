#pragma once
#include "Math.h"
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <minmax.h>


struct Bone
{
	std::string name;
	Matrix offset;
	int parentIndex;
};
struct Skeleton
{
	std::vector <Bone> bones;
	Matrix globalInverse;
};
struct AnimationFrame
{
	std::vector <Vec3> positions;
	std::vector <Quaternion> rotations;
	std::vector <Vec3> scales;
};

class AnimationSequence
{
private:
	
public:
	std::vector <AnimationFrame> frames;
	float ticksPerSecond = 0;
	Vec3 interpolate(Vec3 p1, Vec3 p2, float t) {
		return ((p1 * (1.0f - t)) + (p2 * t));
	}
	Quaternion interpolate(Quaternion q1, Quaternion q2, float t) {
		return Quaternion::Slerp(q1, q2, t);
	}
	float duration() {
		return ((float)frames.size() / ticksPerSecond);
	}
	void calcFrame(float t, int& frame, float& interpolationFact)
	{
		interpolationFact = t * ticksPerSecond;
		frame = (int)floorf(interpolationFact);
		interpolationFact = interpolationFact - (float)frame;
		frame = min(frame, frames.size() - 1);
	}
	int nextFrame(int frame)
	{
		return min(frame + 1, frames.size() - 1);
	}
	Matrix interpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact,
		Skeleton* skeleton, int boneIndex)
	{
		Matrix scale = Matrix::Scale(interpolate(frames[baseFrame].scales[boneIndex],
			frames[nextFrame(baseFrame)].scales[boneIndex], interpolationFact));
		Matrix rotation = interpolate(frames[baseFrame].rotations[boneIndex],
			frames[nextFrame(baseFrame)].rotations[boneIndex], interpolationFact).ToMatrix();
		Matrix translation = Matrix::Translate(interpolate(frames[baseFrame].positions[boneIndex],
			frames[nextFrame(baseFrame)].positions[boneIndex], interpolationFact));
		Matrix local = translation * rotation * scale;
		if (skeleton->bones[boneIndex].parentIndex > -1)
		{
			Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
			return global;
		}
		return local;
	}
	
};

class Animation
{
private:
	
public:
	
	std::map<std::string, AnimationSequence > animations;
	Skeleton skeleton;
	int bonesSize() 
	{
		return skeleton.bones.size(); 
	}

	void calcFrame(std::string name, float t, int& frame, float& interpolationFact) 
	{
		animations[name].calcFrame(t, frame, interpolationFact);
	}
	Matrix interpolateBoneToGlobal(std::string name, Matrix* matrices, int baseFrame, float
		interpolationFact, int boneIndex) {
		return animations[name].interpolateBoneToGlobal(matrices, baseFrame,
			interpolationFact, &skeleton, boneIndex);
	}
	void calcFinalTransforms(Matrix* matrices)
	{
		for (int i = 0; i < bonesSize(); i++)
		{
			matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
		}
	}
	AnimationSequence& GetAnimationSequence(const std::string& animName)
	{
		return animations[animName] ;
	}
};
class AnimationInstance
{
private:
	
public:
	Animation* animation;
	std::string currentAnimation;
	float t;
	bool finishedAnimation = false;
	Matrix matrices[256];

	void resetAnimationTime()
	{
		finishedAnimation = false;
		t = 0;
	} 

	//checks the moment time runs past the end during each frame
	bool animationFinished()
	{
		if (t > animation->GetAnimationSequence(currentAnimation).duration())
		{
			return true;
		}
		return false;
	}
	void update(std::string name, float dt, bool loop = true) //loop = true is default value, set up from the controller
	{
		if (name == currentAnimation) { // check if the animationName is the smae
			t += dt;
		}
		else {
			currentAnimation = name;
			t = 0;
			finishedAnimation = false;
		}
		if (animationFinished() == true) 
		{
			if (loop)
			{
				resetAnimationTime();
			}
			else
			{
				finishedAnimation = true;
				t = animation->GetAnimationSequence(currentAnimation).duration();
			}
		}
		int frame = 0;
		float interpolationFact = 0;
		animation->calcFrame(name, t, frame, interpolationFact);
		for (int i = 0; i < animation->bonesSize(); i++) //bonesize is skeleton.bones.size()
		{
			matrices[i] = animation->interpolateBoneToGlobal(name, matrices, frame, interpolationFact, i);
		}
		animation->calcFinalTransforms(matrices);
	}
};