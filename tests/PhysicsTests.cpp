#include "physics/PhysicsSystem.h"
#include "scene/SceneSession.h"
#include "serialization/SceneSerializer.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace real;
#define CHECK(value) do { if (!(value)) throw std::runtime_error(#value); } while(false)

namespace
{
    constexpr double dt = 1.0/60;
    bool Near(float a,float b,float tolerance=0.002f) { return std::abs(a-b)<tolerance; }

    Entity& Box(Scene& scene,Vector2 pos,Vector2 size={10,10})
    {
        auto& e = scene.CreateEntity();
        e.GetComponent<TransformComponent>().position = pos;
        e.AddComponent<BoxColliderComponent>().size = size;
        return e;
    }

    Entity& Dynamic(Scene& scene, Vector2 pos)
    {
        auto& e=Box(scene,pos);
        e.AddComponent<RigidbodyComponent>();
        return e;
    }

    Vector2 Position(const Scene& scene,EntityId id)
    {
        auto m=scene.GetWorldTransform(id).value();
        return {m.m12,m.m13};
    }

    void Run(PhysicsSystem& physics,int steps)
    {
        for (int i=0;i<steps;++i) physics.Update(dt);
    }

    bool Has(const PhysicsSystem& physics, PhysicsEventType type, EntityId a, EntityId b)
    {
        for (auto& event : physics.GetEvents())
            if (event.type==type && event.first==std::min(a,b) && event.second==std::max(a,b)) return true;
        return false;
    }

    void FixedTime()
    {
        auto simulate=[](int fps){
            Scene scene;
            auto id=Dynamic(scene,{}).GetId();
            PhysicsSystem physics(scene);
            for (int i=0;i<fps;++i) physics.Update(1.0/fps);
            CHECK(Near(physics.GetVelocity(id)->y,980));
            CHECK(!physics.IsGrounded(id));
            return Position(scene,id).y;
        };
        CHECK(Near(simulate(30),simulate(144)));
        CHECK(Near(simulate(60),980.f*61/120));

        Scene scene;
        auto& e=Dynamic(scene,{});
        auto id=e.GetId();
        PhysicsSystem physics(scene);
        e.GetComponent<RigidbodyComponent>().mass=2;
        CHECK(physics.SetGravityScale(id,0));
        CHECK(physics.SetVelocity(id,{3,4}));
        CHECK(physics.AddImpulse(id,{6,8}));
        CHECK(physics.AddForce(id,{120,0}));
        physics.Update(dt/2);
        CHECK(Near(Position(scene,id).x,0));
        physics.Update(dt/2);
        CHECK(Near(physics.GetVelocity(id)->x,7) && Near(physics.GetVelocity(id)->y,8));
        physics.Update(dt);
        CHECK(Near(Position(scene,id).x,14.f/60) && Near(physics.GetVelocity(id)->x,7));
        CHECK(!physics.SetGravity({NAN,0}) && !physics.SetVelocity(id,{INFINITY,0}));
        e.GetComponent<RigidbodyComponent>().mass=0;
        CHECK(!physics.AddImpulse(id,{1,1}) && !physics.AddForce(id,{1,0}));
        e.GetComponent<RigidbodyComponent>().mass=1;
        physics.Update(10);
        CHECK(Near(Position(scene,id).x,70.f/60));
    }

    void Surfaces()
    {
        Scene scene;
        auto floor=Box(scene,{0,100},{100,10}).GetId();
        auto id=Dynamic(scene,{}).GetId();
        PhysicsSystem physics(scene);
        Run(physics,90);
        CHECK(Near(Position(scene,id).y,90) && Near(physics.GetVelocity(id)->y,0));
        CHECK(physics.IsGrounded(id));
        Run(physics,240);
        CHECK(Near(Position(scene,id).y,90) && physics.IsGrounded(id));
        CHECK(Has(physics,PhysicsEventType::CollisionStay,floor,id));
        scene.FindEntity(floor)->GetComponent<BoxColliderComponent>().enabled=false;
        physics.Update(dt);
        CHECK(!physics.IsGrounded(id) && Has(physics,PhysicsEventType::CollisionExit,id,floor));
        CHECK(physics.GetVelocity(id)->y>0);
        physics.SetGravity({});
        auto wall=Box(scene,{20,90},{1,100}).GetId();
        physics.SetVelocity(id,{3200,0});
        physics.Update(dt);
        CHECK(Near(Position(scene,id).x,14.5f) && Near(physics.GetVelocity(id)->x,0));
        CHECK(!physics.IsGrounded(id) && Has(physics,PhysicsEventType::CollisionEnter,id,wall));
        auto ceiling=Box(scene,{0,60},{100,2}).GetId();
        physics.SetVelocity(id,{0,-2400});
        physics.Update(dt);
        CHECK(Near(Position(scene,id).y,66) && !physics.IsGrounded(id));
        CHECK(Has(physics,PhysicsEventType::CollisionEnter,id,ceiling));
    }

    void MassAndKinematics()
    {
        Scene scene;
        auto& a=Dynamic(scene,{0,0});
        auto& b=Dynamic(scene,{8,0});
        b.GetComponent<RigidbodyComponent>().mass=3;
        PhysicsSystem physics(scene);
        physics.SetGravity({});
        physics.SetVelocity(a.GetId(),{120,0});
        physics.Update(dt);
        CHECK(Near(physics.GetVelocity(a.GetId())->x,30) && Near(physics.GetVelocity(b.GetId())->x,30));
        CHECK(Near(Position(scene,b.GetId()).x-Position(scene,a.GetId()).x,10));
        CHECK(Near(Position(scene,a.GetId()).x,-1));
        CHECK(Has(physics,PhysicsEventType::CollisionEnter,a.GetId(),b.GetId()));

        Scene liftScene;
        auto& lift=Box(liftScene,{0,10},{100,10});
        lift.AddComponent<RigidbodyComponent>().bodyType=BodyType::Kinematic;
        auto cargo=Dynamic(liftScene,{}).GetId();
        PhysicsSystem elevator(liftScene);
        elevator.SetVelocity(lift.GetId(),{0,-60});
        Run(elevator,60);
        CHECK(Near(Position(liftScene,lift.GetId()).y,-50));
        CHECK(Near(Position(liftScene,cargo).y,-60) && elevator.IsGrounded(cargo));
        CHECK(Near(elevator.GetVelocity(cargo)->y,-60));
    }

    void Triggers()
    {
        Scene scene;
        auto trigger=Box(scene,{0,0}).GetId();
        scene.FindEntity(trigger)->GetComponent<BoxColliderComponent>().isTrigger=true;
        auto id=Dynamic(scene,{-12,0}).GetId();
        PhysicsSystem physics(scene);
        physics.SetGravity({});
        physics.SetVelocity(id,{240,0});
        physics.Update(dt*2);
        CHECK(physics.GetEvents().size()==2);
        CHECK(physics.GetEvents()[0].type==PhysicsEventType::TriggerEnter);
        CHECK(physics.GetEvents()[1].type==PhysicsEventType::TriggerStay);
        CHECK(Near(physics.GetVelocity(id)->x,240) && !physics.IsGrounded(id));
        int exits=0;
        for (int i=0;i<6;++i)
        {
            physics.Update(dt);
            if (Has(physics,PhysicsEventType::TriggerExit,id,trigger)) ++exits;
        }
        CHECK(exits==1);
        CHECK(Position(scene,id).x>10);
        physics.SetVelocity(id,{});
        scene.FindEntity(id)->GetComponent<TransformComponent>().position={};
        physics.Update(dt);
        CHECK(Has(physics,PhysicsEventType::TriggerEnter,id,trigger));
        scene.FindEntity(trigger)->SetActive(false);
        physics.Update(dt);
        CHECK(Has(physics,PhysicsEventType::TriggerExit,id,trigger));
        scene.FindEntity(trigger)->SetActive(true);
        physics.Update(dt);
        scene.DestroyEntity(trigger);
        physics.Update(dt);
        CHECK(Has(physics,PhysicsEventType::TriggerExit,id,trigger));
        physics.Update(dt);
        CHECK(physics.GetEvents().empty());
    }

    void AttachedColliders()
    {
        Scene scene;
        auto& lift=scene.CreateEntity();
        lift.AddComponent<RigidbodyComponent>().bodyType=BodyType::Kinematic;
        auto platform=Box(scene,{0,10},{100,10}).GetId();
        CHECK(scene.SetParent(platform,lift.GetId()));
        auto cargo=Dynamic(scene,{}).GetId();
        PhysicsSystem physics(scene);
        CHECK(physics.SetVelocity(lift.GetId(),{0,-60}));
        Run(physics,30);
        CHECK(Near(Position(scene,cargo).y,-30) && physics.IsGrounded(cargo));
        CHECK(Near(physics.GetVelocity(cargo)->y,-60));

        Scene assembly;
        auto& owner=Dynamic(assembly,{});
        auto fixture=Box(assembly,{}).GetId();
        CHECK(assembly.SetParent(fixture,owner.GetId()));
        PhysicsSystem self(assembly);
        self.SetGravity({});
        Run(self,30);
        CHECK(Near(Position(assembly,owner.GetId()).x,0) && !self.IsGrounded(owner.GetId()));
        owner.SetActive(false);
        self.SetGravity({0,980});
        Run(self,30);
        CHECK(Near(Position(assembly,owner.GetId()).y,0));
    }

    void CheckLab(const std::filesystem::path& path)
    {
        SceneSession session;
        auto& edit=session.GetEditScene();
        CHECK(SceneSerializer::Load(edit,path).empty());
        auto moving=edit.FindByName("Moving Box").at(0);
        auto zone=edit.FindByName("Trigger Zone").at(0);
        auto start=Position(edit,moving);
        session.Start();
        bool entered=false, exited=false;
        // В сохранённой PhysicsLab Heavy Box падает с y=-2371 при gravityScale=0.1 около 7.1 с.
        for (int i=0;i<480;++i)
        {
            session.Update(static_cast<float>(dt));
            auto& physics=*session.GetPhysics();
            entered |= Has(physics,PhysicsEventType::TriggerEnter,moving,zone);
            exited |= Has(physics,PhysicsEventType::TriggerExit,moving,zone);
        }
        CHECK(entered && exited);
        CHECK(session.GetPhysics()->IsGrounded(moving));
        CHECK(session.GetPhysics()->IsGrounded(edit.FindByName("Heavy Box").at(0)));
        CHECK(session.GetPhysics()->IsGrounded(edit.FindByName("Drop Box").at(0)));
        session.Stop();
        CHECK(Position(edit,moving).x==start.x && Position(edit,moving).y==start.y);
    }

    void HierarchyAndSession()
    {
        SceneSession session;
        auto& edit=session.GetEditScene();
        auto& parent=edit.CreateEntity();
        parent.GetComponent<TransformComponent>()={{20,30},90,{2,3}};
        auto child=Dynamic(edit,{}).GetId();
        CHECK(edit.SetParent(child,parent.GetId()));
        edit.FindEntity(child)->GetComponent<RigidbodyComponent>().velocity={60,120};
        session.Update(1);
        CHECK(!session.GetPhysics());
        for (int cycle=0;cycle<2;++cycle)
        {
            session.Start();
            auto& runtime=session.GetActiveScene();
            auto& physics=*session.GetPhysics();
            physics.SetGravityScale(child,0);
            session.Update(static_cast<float>(dt));
            auto pos=Position(runtime,child);
            CHECK(Near(pos.x,21) && Near(pos.y,32));
            runtime.FindEntity(parent.GetId())->GetComponent<TransformComponent>().scale.x=0;
            auto before=runtime.FindEntity(child)->GetComponent<TransformComponent>().position;
            physics.Update(dt);
            auto after=runtime.FindEntity(child)->GetComponent<TransformComponent>().position;
            CHECK(after.x==before.x && after.y==before.y);
            session.Stop();
            CHECK(!session.GetPhysics() && Near(Position(edit,child).x,20) && Near(Position(edit,child).y,30));
        }
    }
}

int main(int argc, char** argv)
{
    try
    {
        FixedTime(); Surfaces(); MassAndKinematics(); Triggers(); AttachedColliders(); HierarchyAndSession();
        if (argc==2) CheckLab(argv[1]);
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
