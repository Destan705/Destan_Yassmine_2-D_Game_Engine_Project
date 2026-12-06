#pragma once

#include <map>
#include <string>
#include <stdexcept>

class Entity;
struct CollisionEvent;

class Behavior{
    public:
        void setOwner(Entity* entity) { owner = entity; }
        Entity* getOwner() const { return owner; }
        virtual ~Behavior()= default;

        virtual void start(){}
        virtual void update(float dt){}
        virtual void cleanup(){}
        virtual void onCollision(const CollisionEvent& event) {}  
        virtual void setParameters(const std::map<std::string, float>& params) {
            if (!params.empty()){
                throw std::invalid_argument("Parameters map should be initially empty");
            }
        }
        virtual std::map<std::string, float> getParameters() const {
            return {};
        }

    protected:
        Entity* owner = nullptr;

};