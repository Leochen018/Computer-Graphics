#pragma once
#include "Animation.h"
#include <string>
#include <map>
enum class AnimState
{
    Idle,
    Idle2,
    Walk,
    Run,
    Roar,
    Death,
    Attack
    
};
struct AnimationNames
{
    static std::map<AnimState, std::string> TRex()
    {
        return
        {
            {AnimState::Idle, "Idle"},{AnimState::Idle2, "idle2"}, {AnimState::Walk, "walk"}, {AnimState::Roar, "roar"}, {AnimState::Run, "Run"},
            {AnimState::Death, "death"}, {AnimState::Attack, "attack"}
        };
     }
};
class AnimationController
{
public:
    AnimationInstance instance;

    AnimState state = AnimState::Idle;
    float stateTime = 0;
    std::map<AnimState, std::string> names;

    void init(Animation* animation)
    {
        instance.animation = animation;
        instance.currentAnimation = "";
        instance.resetAnimationTime();    // t = 0, finishedAnimation = false
        state = AnimState::Idle;
        stateTime = 0;
    }
    std::string animationName(AnimState s)
    {
        return names[s]; //WinMain fills in the AnimState for each model with different animation names
    }

    bool hasState(AnimState s) 
    {
        return names.count(s) > 0; // check if model hve this state
    }

    bool isLooping(AnimState s)
    {
        switch (s)
        {
        case AnimState::Roar:
        case AnimState::Attack:
        case AnimState::Death:
            return false;     // play once. finishedAnimation tells us when they're done
        default:
            return true;      // since these Idle, Idle2, Walk, Run are looping and will keep running
        }
    }
    void setState(AnimState newState)
    {
        if (newState == state|| !hasState(newState)) return;    // already in it, so do nothing
        state = newState;
        stateTime = 0;
        instance.resetAnimationTime();    // start the new animation from frame 0
    }

    void update(float dt, float distanceToTarget, float health)
    {
        if (health <= 0)
        {
            setState(AnimState::Death);
        }
        else
        {
            switch (state)
            {
            case AnimState::Idle:
                if (distanceToTarget < 30)
                {
                    setState(AnimState::Roar);
                }
                else if (stateTime > 5)
                {
                    setState(AnimState::Idle2);
                }
                break;

            case AnimState::Idle2:
                if (distanceToTarget < 30)
                {
                    setState(AnimState::Roar);
                }
                else if (stateTime > 5)
                {
                    setState(AnimState::Walk);
                }
                break;

            case AnimState::Walk:
                if (distanceToTarget < 30)
                {
                    setState(AnimState::Roar);
                }
                else if (stateTime > 8)
                {
                    setState(AnimState::Idle);
                }
                break;

            case AnimState::Roar:
                if (instance.finishedAnimation)
                {
                    setState(AnimState::Run);
                }
                break;

            case AnimState::Run:
                if (distanceToTarget < 5)
                {
                    setState(AnimState::Attack);
                }
                else if (distanceToTarget > 40)
                {
                    setState(AnimState::Walk);
                }
                break;

            case AnimState::Attack:
                if (instance.finishedAnimation)
                {
                    if (distanceToTarget < 5)
                    {
                        instance.resetAnimationTime();
                    }
                    else
                    {
                        setState(AnimState::Run);
                    }
                }
               
                break;

            case AnimState::Death:
                break;
            }
        }
        //play the animation in the state its in 
        stateTime += dt;
        instance.update(animationName(state), dt, isLooping(state));
    }
};